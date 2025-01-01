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

typedef unsigned int ProcessIdT;

int max_processes_at_once;

BlockingQueueT pid_queue;
BlockingQueueT event_queue;
NonBlockingQueueT ready_queue;

Process *process_table;

void* simulator_routine(void* arg) {
  ThreadArg* thread_data = (ThreadArg*)arg;
  char formatted_message[100];

  snprintf(formatted_message, sizeof(formatted_message), "Thread %d has started\n", thread_data->thread_id);
  // logger_write(formatted_message);

  while (1) {
    
    unsigned int pid;

    pthread_mutex_lock(&sim_mutex);
    int local_running = sim_running;
    pthread_mutex_unlock(&sim_mutex);

    if (local_running == 0) {
      snprintf(formatted_message, sizeof(formatted_message), "Simulator is stopping. Exiting");
      // logger_write(formatted_message);
      break;
    }

    if (non_blocking_queue_pop(&ready_queue, &pid) != 0) {
      sched_yield();
      continue;
    }

    if (pid == (unsigned int)-1) {
      snprintf(formatted_message, sizeof(formatted_message), "Thread %d termination\n", thread_data->thread_id);
      // logger_write(formatted_message);
      break;
    }

    pthread_mutex_lock(&process_table[pid].mutex);

    if (process_table[pid].status != ready) {
      pthread_mutex_unlock(&process_table[pid].mutex);
      continue;
    }

    if (process_table[pid].terminated) {
      process_table[pid].status = terminated;
    }
    
    EvaluatorCodeT code = process_table[pid].code;
    unsigned int PC = process_table[pid].PC;
    EvaluatorResultT result = evaluator_evaluate(code, PC);

    process_table[pid].status = running;
    process_table[pid].PC = result.PC;

    if (result.reason == reason_terminated) {
      snprintf(formatted_message, sizeof(formatted_message), "Thread %d: Process %u terminated", thread_data->thread_id, pid);
      // logger_write(formatted_message);
      process_table[pid].status = terminated;

    }

    else if (result.reason == reason_timeslice_ended) {
      snprintf(formatted_message, sizeof(formatted_message), "Thread %d: Process %u timeslice ended", thread_data->thread_id, pid);
      // logger_write(formatted_message);
      process_table[pid].status = ready;

      non_blocking_queue_push(&ready_queue, pid);
    }

    else if (result.reason == reason_blocked) {
      process_table[pid].status = blocked;
      blocking_queue_push(&event_queue, pid);
      snprintf(formatted_message, sizeof(formatted_message), "Thread %d: Process %u pushed to event queue because it was blocked", thread_data->thread_id, pid);
      // logger_write(formatted_message);
    }

    pthread_mutex_unlock(&process_table[pid].mutex);

  }

  free(thread_data);
  return NULL;
}

void simulator_start(int thread_count, int max_processes) {
  char formatted_message[100];

  max_processes_at_once = max_processes;
  pthread_mutex_init(&sim_mutex, NULL);

  pthread_mutex_lock(&sim_mutex);
  sim_running = 1;
  pthread_mutex_unlock(&sim_mutex);

  for (int i = 0; i < thread_count; i++) {
    ThreadArg* thread_data = malloc(sizeof(ThreadArg));

    thread_data->thread_id = thread_counter;

    pthread_create(&threads[i], NULL, simulator_routine, thread_data);
    snprintf(formatted_message, sizeof(formatted_message), "Thread %d created.", thread_counter);
    // logger_write(formatted_message);
    thread_counter++;
  }

  blocking_queue_create(&pid_queue);
  for (unsigned int i = 0; i < max_processes; i++) {
    blocking_queue_push(&pid_queue, i);
  }

  process_table = (Process*)malloc(max_processes * sizeof(Process));
  non_blocking_queue_create(&ready_queue);
  blocking_queue_create(&event_queue);

}

void simulator_stop() {
  char formatted_message[100];
  
  blocking_queue_terminate(&event_queue);
  
  pthread_mutex_lock(&sim_mutex);
  sim_running = 0;
  pthread_mutex_unlock(&sim_mutex);


  for (unsigned int i = 0; i < thread_counter; i++) {
    non_blocking_queue_push(&ready_queue, (unsigned int)-1);
  }

  snprintf(formatted_message, sizeof(formatted_message), "Number of threads in simulator %d.", thread_counter);
  // logger_write(formatted_message);
  
  for (unsigned int i = 0; i < thread_counter; i++) {
    pthread_join(threads[i], NULL);
    snprintf(formatted_message, sizeof(formatted_message), "Joined thread in stop %d.", i);
    // logger_write(formatted_message);
  }

  free(process_table);
  blocking_queue_destroy(&pid_queue);
  non_blocking_queue_destroy(&ready_queue);
  blocking_queue_destroy(&event_queue);

  pthread_mutex_destroy(&sim_mutex);

  snprintf(formatted_message, sizeof(formatted_message), "Simulator cleanup complete. All threads have finished and all resources have been released.");
  // logger_write(formatted_message);

}

ProcessIdT simulator_request_id() {
  unsigned int pid;

  blocking_queue_pop(&pid_queue, &pid);

  return pid;
}

void simulator_return_id(ProcessIdT pid) {
  
  blocking_queue_push(&pid_queue, pid);

}

ProcessIdT simulator_create_process(EvaluatorCodeT const code) {
  char formatted_message[100];


  unsigned int pid = simulator_request_id();

  process_table[pid].code = code;
  pthread_mutex_init(&process_table[pid].mutex, NULL);
  process_table[pid].PC = 0;
  process_table[pid].status = ready;
  process_table[pid].terminated = 0;

  non_blocking_queue_push(&ready_queue, pid);
  
  snprintf(formatted_message, sizeof(formatted_message), "Pushed %u to ready queue", pid);
  // logger_write(formatted_message);

  return pid;

}

void simulator_wait(ProcessIdT pid) {
  char formatted_message[100];

  snprintf(formatted_message, sizeof(formatted_message), "Waiting for Process ID %u\n", pid);
  // logger_write(formatted_message);

  while (1) {
   
    pthread_mutex_lock(&sim_mutex);
    int local_running = sim_running;
    pthread_mutex_unlock(&sim_mutex);

    if (local_running == 0) {
      snprintf(formatted_message, sizeof(formatted_message), "simulator_wait: Exiting due to simulation stop for Process ID %u\n", pid);
      logger_write(formatted_message);
      break;
    }

    pthread_mutex_lock(&process_table[pid].mutex);

    if (process_table[pid].status == terminated) {

      process_table[pid].status = unallocated;
      process_table[pid].PC = 0;
      pthread_mutex_unlock(&process_table[pid].mutex);

      simulator_return_id(pid);

      if (process_table[pid].terminated == 1){
        snprintf(formatted_message, sizeof(formatted_message), "Process %u has been killed", pid);
        logger_write(formatted_message);
      }

      snprintf(formatted_message, sizeof(formatted_message), "Process ID %u cleanup complete\n", pid);
      // logger_write(formatted_message);
      return;
    }

    pthread_mutex_unlock(&process_table[pid].mutex);

    usleep(1000);

  }

}

void simulator_kill(ProcessIdT pid) {
  char formatted_message[100];
  unsigned int pid_placeholder;

  pthread_mutex_lock(&process_table[pid].mutex);

  process_table[pid].terminated = 1;
  process_table[pid].status = terminated;

  pthread_mutex_unlock(&process_table[pid].mutex);

}

void simulator_event() {
  char formatted_message[100];

  unsigned int pid;

  if (blocking_queue_pop(&event_queue, &pid) == 0) {

    pthread_mutex_lock(&process_table[pid].mutex);

    if (process_table[pid].status == blocked) {
      process_table[pid].status = ready;
      non_blocking_queue_push(&ready_queue, pid);

      snprintf(formatted_message, sizeof(formatted_message), "Process %u moved from event queue to ready queue.", pid);
      // logger_write(formatted_message);
    }

    pthread_mutex_unlock(&process_table[pid].mutex);

  } 



}
