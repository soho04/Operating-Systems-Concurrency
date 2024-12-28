#include "simulator.h"
#include "list.h"
#include "non_blocking_queue.h"
#include "blocking_queue.h"
#include "utilities.h"
#include "logger.h"
#include <pthread.h>
#include "evaluator.h"

static pthread_t threads[100];
static int thread_counter = 0;

typedef unsigned int ProcessIdT;

ProcessIdT *process_ids;
int pid_index = 0;
int max_processes_at_once;
int thread_number;

pthread_mutex_t table_mutex = PTHREAD_MUTEX_INITIALIZER;

pthread_mutex_t pid_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t pid_cond = PTHREAD_COND_INITIALIZER;

BlockingQueueT pid_queue;
BlockingQueueT event_queue;
BlockingQueueT ready_queue;

Process *process_table;
int process_table_size = 0;
int process_table_capacity = 10;

void* simulator_routine(void* arg) {
  char formatted_message[100];
  int process_index = -1;
  ThreadArg* thread_data = (ThreadArg*)arg;
  
  while (1) {
    ProcessIdT pid;

    blocking_queue_pop(&ready_queue, &pid);

    if (pid == (ProcessIdT)-1) {
    snprintf(formatted_message, sizeof(formatted_message), "Thread received termination signal. Exiting...");
    logger_write(formatted_message);
    break; 
    }

    if (!&ready_queue) {
      break;
    }
    
    snprintf(formatted_message, sizeof(formatted_message), "Thread picked up Process %d from the event queue.", pid);
    logger_write(formatted_message);

    pthread_mutex_lock(&table_mutex);
    snprintf(formatted_message, sizeof(formatted_message), "Locking table mutex in simulator_routine.");
    logger_write(formatted_message);

    for (int i = 0; i < process_table_size; i++) {
      if (process_table[i].pid == pid) {
        process_index = i;
        break;
      }
    }

    snprintf(formatted_message, sizeof(formatted_message), "Looking at process %d", process_index);
    logger_write(formatted_message);
  
    if (process_index == -1) {
      logger_write("Error: Process is not in process table.");
      pthread_mutex_unlock(&table_mutex);
      continue;
    }

    EvaluatorCodeT code = process_table[process_index].code;
    unsigned int PC = process_table[process_index].status;

    pthread_mutex_unlock(&table_mutex);

    EvaluatorResultT result = evaluator_evaluate(code, PC);

    pthread_mutex_lock(&table_mutex);
    snprintf(formatted_message, sizeof(formatted_message), "Locking table mutex in simulator_routine. - 2");
    logger_write(formatted_message);
    
    if (result.reason == reason_terminated) {
      snprintf(formatted_message, sizeof(formatted_message), "Process %d has terminated with result code: %d.", pid, result.reason);
      logger_write(formatted_message);

      process_table[process_index].status = 2;
      pthread_cond_broadcast(&process_table[process_index].cond);
    } 

    else if (result.reason == reason_timeslice_ended) {
      snprintf(formatted_message, sizeof(formatted_message), "Process %d timeslice ended. Returning to ready queue.", pid);
      logger_write(formatted_message);

      process_table[process_index].status = result.PC;
      blocking_queue_push(&ready_queue, pid);
      snprintf(formatted_message, sizeof(formatted_message), "Pushed in time slice end");
      logger_write(formatted_message);
    }

    else if (result.reason == reason_blocked) {
      snprintf(formatted_message, sizeof(formatted_message), "Process %d has been blocked.", pid);
      logger_write(formatted_message);

      blocking_queue_push(&event_queue, pid);

      process_table[process_index].status = reason_blocked;
    }
    pthread_mutex_unlock(&table_mutex);
  }

  free(thread_data);
  return NULL;
}

void simulator_start(int thread_count, int max_processes) {
  char formatted_message[100];
  
  if (thread_count <= 0 || max_processes <= 0) {
    snprintf(formatted_message, sizeof(formatted_message), "Error: Invalid number of threads (%d) or maximum processes (%d).", thread_count, max_processes);
    logger_write(formatted_message);
    return;
  }

  max_processes_at_once = max_processes;

  process_ids = (ProcessIdT*)malloc(max_processes * sizeof(ProcessIdT));
  if (!process_ids) {
    snprintf(formatted_message, sizeof(formatted_message), "Error: Memory allocation error for process IDs.");
    logger_write(formatted_message);
    return;
  }

  for (int i = 0; i < max_processes; i++) {
    process_ids[i] = i;
  }

  process_table = (Process*)malloc(process_table_capacity * sizeof(Process));
  if (!process_table) {
    free(process_ids);
    logger_write("Error: Memory allocation failed for process table.");
    return;
  }

  blocking_queue_create(&pid_queue);  

  for (int i = 0; i < max_processes; i++) {
    blocking_queue_push(&pid_queue, i);
  }

  snprintf(formatted_message, sizeof(formatted_message), "Process ID queue initialized.");
  logger_write(formatted_message);

  blocking_queue_create(&ready_queue);  
  snprintf(formatted_message, sizeof(formatted_message), "Ready queue initialized.");
  logger_write(formatted_message);
  
  blocking_queue_create(&event_queue);  
  snprintf(formatted_message, sizeof(formatted_message), "Event queue initialized.");
  logger_write(formatted_message);

  snprintf(formatted_message, sizeof(formatted_message), "Starting simulator with %d threads and %d available process IDs.", thread_count, max_processes);
  logger_write(formatted_message);
  
  for (int i = 0; i < thread_count; i++) {
    ThreadArg* thread_data = malloc(sizeof(ThreadArg));
    if (!thread_data) {
      snprintf(formatted_message, sizeof(formatted_message), "Error: Memory allocation error for thread.\n");
      logger_write(formatted_message);
      return;
    }
  
    thread_data->thread_id = thread_number;
    thread_number++;

    if (pthread_create(&threads[i], NULL, simulator_routine, thread_data) != 0) {
      snprintf(formatted_message, sizeof(formatted_message), "Error: Unable to create thread ID %d.", i);
      logger_write(formatted_message);
      free(thread_data);

      for (int j = 0; j < i; j++) {
        pthread_join(threads[j], NULL);
      }
      blocking_queue_destroy(&pid_queue); 
      free(process_ids);
      free(process_table);
      return;
    }

    snprintf(formatted_message, sizeof(formatted_message), "Thread %d created.", i);
    logger_write(formatted_message);
  }
  thread_counter = thread_count;

}

void simulator_stop() {
  char formatted_message[100];
  
  if (thread_counter == 0) {
    logger_write("No threads to wait for. Simulator cleanup complete.");
    return;
  }

  for (int i = 0; i < thread_counter; i++) {
    blocking_queue_push(&ready_queue, (ProcessIdT)-1);
    snprintf(formatted_message, sizeof(formatted_message), "Termination signal sent to thread %d.", i);
    logger_write(formatted_message);
  }

  for (int i = 0; i < thread_counter; i++) {
    if ((pthread_join(threads[i], NULL)) != 0) {
      snprintf(formatted_message, sizeof(formatted_message), "Error: Unable to join thread %d.", i);
      logger_write(formatted_message);
    } else {
      snprintf(formatted_message, sizeof(formatted_message), "Thread %d has finished.", i);
      logger_write(formatted_message);
    }
  }

  free(process_ids);
  free(process_table);
  blocking_queue_destroy(&pid_queue);
  blocking_queue_destroy(&event_queue);
  blocking_queue_destroy(&ready_queue);

  thread_counter = 0;
  
  snprintf(formatted_message, sizeof(formatted_message), "Simulator cleanup complete. All threads have finished and all resources have been released.");
  logger_write(formatted_message);

}

ProcessIdT simulator_request_id() {
  char formatted_message[100];
  unsigned int pid;

  if (blocking_queue_pop(&pid_queue, &pid) != 0) {
    snprintf(formatted_message, sizeof(formatted_message), "Error: Failed to retrieve process ID from PID queue.");
    logger_write(formatted_message);
    return -1;
  }

  snprintf(formatted_message, sizeof(formatted_message), "Process ID %d retrieved from PID queue.", pid);
  logger_write(formatted_message);

  return pid;
}

void simulator_return_id(ProcessIdT pid) {
  char formatted_message[100];
  
  blocking_queue_push(&pid_queue, pid);

  snprintf(formatted_message, sizeof(formatted_message), "Process ID %d returned to PID queue.", pid);
  logger_write(formatted_message);
}

ProcessIdT simulator_create() {
  ProcessIdT pid = -1;
  char formatted_message[100];

  pthread_mutex_lock(&pid_mutex);

  snprintf(formatted_message, sizeof(formatted_message), "Locking pid mutex in simulator_create.");
  logger_write(formatted_message);

  // while (pid_index >= max_processes_at_once) {
  //   snprintf(formatted_message, sizeof(formatted_message), "PID Pool exhausted. Waiting for PIDs.");
  //   logger_write(formatted_message);
  //   pthread_cond_wait(&pid_cond, &pid_mutex);
  //   snprintf(formatted_message, sizeof(formatted_message), "PID pool has an available PID.");
  //   logger_write(formatted_message);
  // }

  // if (pid_index < max_processes_at_once) {
  //   pid = process_ids[pid_index];
  //   snprintf(formatted_message, sizeof(formatted_message), "Allocated PID: %d at index %d", pid, pid_index);
  //   logger_write(formatted_message);
  //   pid_index++;
  // }

  blocking_queue_pop(&pid_queue, &pid);

  pthread_mutex_unlock(&pid_mutex);

  return pid;
}

ProcessIdT simulator_create_process(EvaluatorCodeT const code) {
  char formatted_message[100];
  ProcessIdT pid = simulator_create();

  pthread_mutex_lock(&table_mutex);
  snprintf(formatted_message, sizeof(formatted_message), "Locking table mutex in simulator_create_process.");
  logger_write(formatted_message);

  if (process_table_size >= process_table_capacity) {
    process_table_capacity *= 2;
    process_table = realloc(process_table, process_table_capacity * sizeof(Process));
  }

  process_table[process_table_size].pid = pid;
  process_table[process_table_size].status = 0;
  process_table[process_table_size].code = code;
  pthread_cond_init(&process_table[process_table_size].cond, NULL);
  process_table_size++;

  snprintf(formatted_message, sizeof(formatted_message), "Process %d created and added to table.", pid);
  logger_write(formatted_message);

  pthread_mutex_unlock(&table_mutex);

  blocking_queue_push(&ready_queue, pid);
  snprintf(formatted_message, sizeof(formatted_message), "Pushed in sim create process");
  logger_write(formatted_message);
  
  snprintf(formatted_message, sizeof(formatted_message), "Process %d entered into the ready queue.", pid);
  logger_write(formatted_message);

  return pid;
}

void simulator_wait(ProcessIdT pid) {
  char formatted_message[100];
  int process_index = -1;

  // snprintf(formatted_message, sizeof(formatted_message), "Waiting for Process %d to finish...", pid);
  // logger_write(formatted_message);

  pthread_mutex_lock(&table_mutex);
  snprintf(formatted_message, sizeof(formatted_message), "Locking table mutex in simulator_wait.");
  logger_write(formatted_message);
  
  for (int i = 0; i < process_table_size; i++) {
    if (process_table[i].pid == pid) {
      process_index = i;
      break;
    }
  }

  // if (process_index == -1) {
    // snprintf(formatted_message, sizeof(formatted_message), "Error: Process %d not found in process table.", pid);
    // logger_write(formatted_message);
  //   pthread_mutex_unlock(&table_mutex);
  //   return;
  // }
  
  while (process_table[process_index].status != 2) {
    snprintf(formatted_message, sizeof(formatted_message), "Stuck at index %d received signal", process_index);
    logger_write(formatted_message);
    pthread_cond_wait(&process_table[process_index].cond, &table_mutex);
    snprintf(formatted_message, sizeof(formatted_message), "Process at index %d received signal.", process_index);
    logger_write(formatted_message);
  }

  pthread_cond_signal(&process_table[process_index].cond);

  // snprintf(formatted_message, sizeof(formatted_message), "Process %d has finished. Cleaning up...", pid);
  // logger_write(formatted_message);

  // simulator_return_id(process_table[process_index].pid);
  // process_table[process_index].pid = -1;
  // process_table[process_index].status = 0;

  pthread_mutex_unlock(&table_mutex);
}

void simulator_kill(ProcessIdT pid) {
}

void simulator_event() {
  char formatted_message[100];
  ProcessIdT pid;

  if (!blocking_queue_pop(&event_queue, &pid)) {
        snprintf(formatted_message, sizeof(formatted_message), "Event queue is empty, no processes to handle.");
        logger_write(formatted_message);
        return;
  }

  pthread_mutex_lock(&table_mutex);
  int process_index = -1;

  for (int i = 0; i < process_table_size; i++) {
        if (process_table[i].pid == pid) {
            process_index = i;
            break;
        }
  }

  if (process_index == -1) {
        snprintf(formatted_message, sizeof(formatted_message), "Error: Process %d not found in process table during event handling.", pid);
        logger_write(formatted_message);
        pthread_mutex_unlock(&table_mutex);
        return;
  }

  process_table[process_index].status = 0;

  blocking_queue_push(&ready_queue, pid);  // Corrected: No return value check
  snprintf(formatted_message, sizeof(formatted_message), "Process %d moved from event queue to ready queue.", pid);
  logger_write(formatted_message);

  pthread_mutex_unlock(&table_mutex);
}
