#ifndef _NON_BLOCKING_QUEUE_H_
#define _NON_BLOCKING_QUEUE_H_

#include <stdio.h>
#include <assert.h>
#include "list.h"
#include <pthread.h>

// Student: Ashim Shreesh Rana ID: 20585789

#define max_size 100 

typedef struct NonBlockingQueue {
  ListT* list;
  size_t size;
  int terminated;
  pthread_mutex_t lock;
  pthread_cond_t condition;
} NonBlockingQueueT;

void non_blocking_queue_create(NonBlockingQueueT* queue);
void non_blocking_queue_destroy(NonBlockingQueueT* queue);

void non_blocking_queue_push(NonBlockingQueueT* queue, unsigned int value);
int non_blocking_queue_pop(NonBlockingQueueT* queue, unsigned int* value);

int non_blocking_queue_empty(NonBlockingQueueT* queue);
int non_blocking_queue_length(NonBlockingQueueT* queue);

#endif
