#include "simulator.h"
#include "list.h"
#include "non_blocking_queue.h"
#include "blocking_queue.h"
#include "utilities.h"
#include "logger.h"
#include "evaluator.h"
#include <unistd.h>

static pthread_t threads[100];
static unsigned int thread_counter = 0;

pthread_mutex_t sim_mutex = PTHREAD_MUTEX_INITIALIZER;
int sim_running;

BlockingQueueT pid_queue;
BlockingQueueT event_queue;
NonBlockingQueueT ready_queue;

Process *process_table;

void* simulator_routine(void* arg) {
  ThreadArg* thread_data = (ThreadArg*)arg;

  while (1) {
    
    ProcessIdT pid;

    // Determine if the simulator has been terminated or not
    pthread_mutex_lock(&sim_mutex);
    int local_running = sim_running;
    pthread_mutex_unlock(&sim_mutex);

    // Terminate if simulator has been terminated
    if (local_running == 0) {
      break;
    }

    // Thread yields CPU if there are no ready tasks
    if (non_blocking_queue_pop(&ready_queue, &pid) != 0) {
      sched_yield();
      continue;
    }

    // Break loop if termination signal has been sent to thread
    if (pid == (ProcessIdT)-1) {
      break;
    }

    pthread_mutex_lock(&process_table[pid].mutex);

    // Skip if task is not ready
    if (process_table[pid].status != ready) {
      pthread_mutex_unlock(&process_table[pid].mutex);
      continue;
    }

    // Set terminated process to terminated to prevent CPU scheduling
    if (process_table[pid].terminated) {
      process_table[pid].status = terminated;
    }
    
    // Retrieve process details and conclusion
    EvaluatorCodeT code = process_table[pid].code;
    unsigned int PC = process_table[pid].PC;

    EvaluatorResultT result = evaluator_evaluate(code, PC);
    process_table[pid].status = running;
    process_table[pid].PC = result.PC;

     switch (result.reason) {

      // Status is set to terminated
      case (reason_terminated):
        process_table[pid].status = terminated;
        break;

      // Status is set to ready, repush to ready task queue
      case (reason_timeslice_ended):
        process_table[pid].status = ready;
        non_blocking_queue_push(&ready_queue, pid);
        break;

      // Status is set to blocked, process is pushed to blocked task queue
      case (reason_blocked):
        process_table[pid].status = blocked;
        blocking_queue_push(&event_queue, pid);
        break;
      }
    pthread_mutex_unlock(&process_table[pid].mutex);
  }

  free(thread_data);
  return NULL;
}

void simulator_start(int thread_count, int max_processes) {
  char formatted_message[100];

  // Initialise mutex and set sim_running to 1
  pthread_mutex_init(&sim_mutex, NULL);
  pthread_mutex_lock(&sim_mutex);
  sim_running = 1;
  pthread_mutex_unlock(&sim_mutex);

  // Create thread_count threads running simulator_routne
  for (int i = 0; i < thread_count; i++) {
    ThreadArg* thread_data = malloc(sizeof(ThreadArg));
    thread_data->thread_id = thread_counter;
    pthread_create(&threads[i], NULL, simulator_routine, thread_data);
    snprintf(formatted_message, sizeof(formatted_message), "Thread: Created Thread %d", thread_counter);
    logger_write(formatted_message);
    thread_counter++;
  }

  // Create and populate pid queue
  blocking_queue_create(&pid_queue);
  for (unsigned int i = 0; i < max_processes; i++) {
    blocking_queue_push(&pid_queue, i);
  }

  // Create process_table, ready queue and event queue
  process_table = (Process*)malloc(max_processes * sizeof(Process));
  non_blocking_queue_create(&ready_queue);
  blocking_queue_create(&event_queue);
}

void simulator_stop() {
  // Terminate sim_running
  pthread_mutex_lock(&sim_mutex);
  sim_running = 0;
  pthread_mutex_unlock(&sim_mutex);

  // Push termination signals to each thread
  for (unsigned int i = 0; i < thread_counter; i++) {
    non_blocking_queue_push(&ready_queue, (ProcessIdT)-1);
    pthread_join(threads[i], NULL);
  }

  // Destroy and free all space 
  free(process_table);
  blocking_queue_destroy(&pid_queue);
  non_blocking_queue_destroy(&ready_queue);
  blocking_queue_destroy(&event_queue);

  pthread_mutex_destroy(&sim_mutex);
}

// Request ID from PID queue
ProcessIdT simulator_request_id() {
  ProcessIdT pid;

  if (blocking_queue_pop(&pid_queue, &pid) != 0) {
    logger_write("Error: Failed to retrieve a Process ID from the PID queue.");
    exit(EXIT_FAILURE);
  }

  return pid;
}

// Return ID to PID queue
void simulator_return_id(ProcessIdT pid) {
  blocking_queue_push(&pid_queue, pid);
}

ProcessIdT simulator_create_process(EvaluatorCodeT const code) {
  
  // Receive pid from helper function
  ProcessIdT pid = simulator_request_id();

  // Set process details and push to ready queue
  process_table[pid].code = code;
  pthread_mutex_init(&process_table[pid].mutex, NULL);
  process_table[pid].PC = 0;
  process_table[pid].status = ready;
  process_table[pid].terminated = 0;

  non_blocking_queue_push(&ready_queue, pid);

  return pid;
}

void simulator_wait(ProcessIdT pid) {
  char formatted_message[100];

  snprintf(formatted_message, sizeof(formatted_message), "Process: Waiting for process with ID %d", pid);
  logger_write(formatted_message);
  
  while (1) {
    
    pthread_mutex_lock(&sim_mutex);
    int local_running = sim_running;
    pthread_mutex_unlock(&sim_mutex);

    if (local_running == 0) {
      break;
    }

    // If process has been terminated, clear process data and return ID to PID queue
    pthread_mutex_lock(&process_table[pid].mutex);
    if (process_table[pid].status == terminated) {
      process_table[pid].status = unallocated;
      process_table[pid].PC = 0;
      pthread_mutex_unlock(&process_table[pid].mutex);
      simulator_return_id(pid);
      return;
    }

    pthread_mutex_unlock(&process_table[pid].mutex);
    usleep(1000);
  }
}

void simulator_kill(ProcessIdT pid) {
  char formatted_message[100];
  pthread_mutex_lock(&process_table[pid].mutex);

  // Set terminated flag and status to terminated
  process_table[pid].terminated = 1;
  process_table[pid].status = terminated;

  snprintf(formatted_message, sizeof(formatted_message), "Process: Killed process with PID %d", pid);
  logger_write(formatted_message);

  pthread_mutex_unlock(&process_table[pid].mutex);
}

void simulator_event() {
  ProcessIdT pid;
  char formatted_message[100];
  
  // Push process to ready queue from event queue
  if (blocking_queue_pop(&event_queue, &pid) == 0) {
    pthread_mutex_lock(&process_table[pid].mutex);
    if (process_table[pid].status == blocked) {
      process_table[pid].status = ready;
      non_blocking_queue_push(&ready_queue, pid);
      snprintf(formatted_message, sizeof(formatted_message), "Ready Queue: Pushed process with PID %d to Ready Queue from Event Queue", pid);
  		logger_write(formatted_message);
    }
    pthread_mutex_unlock(&process_table[pid].mutex);
  }
}
