#ifndef _SIMULATOR_H_
#define _SIMULATOR_H_
#include <pthread.h>
#include <semaphore.h>
#include "evaluator.h"
#include "blocking_queue.h"

typedef unsigned int ProcessIdT;

extern ProcessIdT *process_ids;
extern int pid_index;
extern int max_processes_at_once;

extern BlockingQueueT event_queue;

typedef struct {
  int thread_id;
  unsigned int iterations;
  unsigned int batch_size;
} ThreadArg;

typedef enum ProcessState {
  unallocated,
  ready,
  running,
  blocked,
  terminated
} ProcessStateT;

typedef struct {
  ProcessStateT status;
  int PC;
  EvaluatorCodeT code;
  pthread_mutex_t mutex; 
  int terminated;
} Process;

void simulator_start(int threads, int max_processes);
void simulator_stop();

ProcessIdT simulator_create_process(EvaluatorCodeT const code);
void simulator_wait(ProcessIdT pid);
void simulator_kill(ProcessIdT pid);
void simulator_event();

#endif
