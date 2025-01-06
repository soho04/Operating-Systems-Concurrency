#include "blocking_queue.h"
#include "utilities.h"
#include <stdio.h>
#include <unistd.h>
#include "logger.h"


void blocking_queue_terminate(BlockingQueueT* queue) {

  assert(queue);

  // Set flag to 1
  pthread_mutex_lock(&queue->lock);
  queue->terminated = 1;
  pthread_mutex_unlock(&queue->lock);
}

void blocking_queue_create(BlockingQueueT* queue) {
  
  assert(queue);

  // Initialise mutex, create list and set struct variables
  pthread_mutex_init(&queue->lock, NULL);

  pthread_mutex_lock(&queue->lock);
  queue->list = list_create();
  queue->size = 0;
  queue->terminated = 0;
  pthread_mutex_unlock(&queue->lock);
}

void blocking_queue_destroy(BlockingQueueT* queue) {

  assert(queue);

  // Destroy list and mutex
  pthread_mutex_lock(&queue->lock);
  list_destroy(queue->list);
  queue->list = NULL;
  queue->size = 0;
  pthread_mutex_unlock(&queue->lock);

  pthread_mutex_destroy(&queue->lock);
}

void blocking_queue_push(BlockingQueueT* queue, unsigned int value) {
  
  assert(queue);

  pthread_mutex_lock(&queue->lock);
  
  // Exit if terminated flag is 1
  if (queue->terminated) {
    pthread_mutex_unlock(&queue->lock);
    return;
  }

  // Append item and increment size otherwise
  list_append(queue->list, value);
  queue->size++;

  pthread_mutex_unlock(&queue->lock);
}

int blocking_queue_pop(BlockingQueueT* queue, unsigned int* value) {
  assert(queue);

  // Pop if there's a value, exit if terminated, otherwise wait for value
  while (1) {
    pthread_mutex_lock(&queue->lock);

    if (queue->size > 0) {
      *value = list_pop_front(queue->list);
      queue->size--;

      pthread_mutex_unlock(&queue->lock);
      return 0;
    }

    if (queue->terminated) {
      pthread_mutex_unlock(&queue->lock);
      return 1;
    }

    pthread_mutex_unlock(&queue->lock);

  }
}

int blocking_queue_empty(BlockingQueueT* queue) {
  
  assert(queue);

  // Return Boolean (queue->size == 0)
  pthread_mutex_lock(&queue->lock);
  int empty = (queue->size == 0);
  pthread_mutex_unlock(&queue->lock);
  return empty;
}

int blocking_queue_length(BlockingQueueT* queue) {
  assert(queue);

  // Return queue->size;
  pthread_mutex_lock(&queue->lock);
  int length = queue->size;
  pthread_mutex_unlock(&queue->lock);
  return length;
}
