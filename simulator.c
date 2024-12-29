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

typedef unsigned int ProcessIdT;

int max_processes_at_once;

BlockingQueueT pid_queue;
BlockingQueueT event_queue;
BlockingQueueT ready_queue;

Process *process_table;

void* simulator_routine(void* arg) {
  ThreadArg* thread_data = (ThreadArg*)arg;
  char formatted_message[100];

  while (1) {
    ProcessIdT pid;
    
    blocking_queue_pop(&ready_queue, &pid);

    snprintf(formatted_message, sizeof(formatted_message), "Thread %d evaluating Process ID %u----------------", thread_data->thread_id, pid);
    logger_write(formatted_message);

    if (pid == (ProcessIdT)-1) {
      snprintf(formatted_message, sizeof(formatted_message), "Thread %d exiting.", thread_data->thread_id);
      logger_write(formatted_message);
      break;
    }

    pthread_mutex_lock(&process_table[pid].mutex);
    EvaluatorCodeT code = process_table[pid].code;
    unsigned int PC = process_table[pid].PC;
    pthread_mutex_unlock(&process_table[pid].mutex);

    EvaluatorResultT result = evaluator_evaluate(code, PC);

    if (result.reason == reason_terminated) {
      
      process_table[pid].status = terminated;
      pthread_cond_signal(&process_table[pid].cond);
      snprintf(formatted_message, sizeof(formatted_message), "Process %u terminated.----------------------", pid);
      logger_write(formatted_message);

    }

    else if (result.reason == reason_timeslice_ended) {
      snprintf(formatted_message, sizeof(formatted_message), "Process %u time slice ended----------------------", pid);
      logger_write(formatted_message);
      
      process_table[pid].PC = result.PC;
      blocking_queue_push(&ready_queue, pid);
  
    }

    // else if (result.reason == reason_blocked) {
    //   process_table[pid].status = blocked;
    // }
  }
}

void simulator_start(int thread_count, int max_processes) {
  char formatted_message[100];

  max_processes_at_once = max_processes;

  for (int i = 0; i < thread_count; i++) {
    ThreadArg* thread_data = malloc(sizeof(ThreadArg));

    thread_data->thread_id = thread_counter;

    pthread_create(&threads[i], NULL, simulator_routine, thread_data);
    snprintf(formatted_message, sizeof(formatted_message), "Thread %d created.", thread_counter);
    logger_write(formatted_message);
    thread_counter++;
  }

  blocking_queue_create(&pid_queue);
  for (unsigned int i = 0; i < max_processes; i++) {
    blocking_queue_push(&pid_queue, i);
  }

  process_table = (Process*)malloc(max_processes * sizeof(Process));
  blocking_queue_create(&ready_queue);

}

void simulator_stop() {
  char formatted_message[100];

  snprintf(formatted_message, sizeof(formatted_message), "Number of threads in simulator %d.", thread_counter);
  logger_write(formatted_message);
  
  for (unsigned int i = 0; i < thread_counter; i++) {
    pthread_join(threads[i], NULL);
    snprintf(formatted_message, sizeof(formatted_message), "Joined thread in stop %d.", i);
    logger_write(formatted_message);
  }

  free(process_table);
  blocking_queue_destroy(&pid_queue);
  blocking_queue_destroy(&ready_queue);

  snprintf(formatted_message, sizeof(formatted_message), "Simulator cleanup complete. All threads have finished and all resources have been released.");
  logger_write(formatted_message);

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


  ProcessIdT pid = simulator_request_id();

  process_table[pid].code = code;
  pthread_mutex_init(&process_table[pid].mutex, NULL);
  process_table[pid].PC = 0;
  process_table[pid].status = ready;

  blocking_queue_push(&ready_queue, pid);
  snprintf(formatted_message, sizeof(formatted_message), "Pushed pid %u to ready queue.", pid);
  logger_write(formatted_message);
  return pid;

}

void simulator_wait(ProcessIdT pid) {
  // char formatted_message[100];

  // snprintf(formatted_message, sizeof(formatted_message), "Waiting for Process ID %u", pid);
  // logger_write(formatted_message);
  
  // while (process_table[pid].status != terminated) {
  //   snprintf(formatted_message, sizeof(formatted_message), "Waiting for process %u.", pid);
  //   logger_write(formatted_message);
  //   pthread_cond_wait(&process_table[pid].cond, &process_table[pid].mutex);
  // }
  
  // process_table[pid].status = unallocated;
  // process_table[pid].PC = 0;
  // process_table[pid].code = (EvaluatorCodeT){0};

  // pthread_mutex_destroy(&process_table[pid].mutex);

  // simulator_return_id(pid);

  // snprintf(formatted_message, sizeof(formatted_message), "Process ID %u cleanup complete and recycled", pid);
  // logger_write(formatted_message);

}

void simulator_kill(ProcessIdT pid) {
}

void simulator_event() {
  
}
