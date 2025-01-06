#include "non_blocking_queue.h"
#include "utilities.h"
#include "logger.h"
#include <assert.h>

void non_blocking_queue_create(NonBlockingQueueT* queue) {
  
  assert(queue);

  // Initialise mutex and create list
  pthread_mutex_init(&queue->lock, NULL); 
  pthread_mutex_lock(&queue->lock);
  queue->list = list_create();
  queue->size = 0;
  pthread_mutex_unlock(&queue->lock);
}

void non_blocking_queue_destroy(NonBlockingQueueT* queue) {

  assert(queue);

  pthread_mutex_lock(&queue->lock);
  list_destroy(queue->list);
  queue->list = NULL;
  queue->size = 0;
  pthread_mutex_unlock(&queue->lock);
  pthread_mutex_destroy(&queue->lock);
}

void non_blocking_queue_push(NonBlockingQueueT* queue, unsigned int value) {

  assert(queue);

  pthread_mutex_lock(&queue->lock);

  // If not terminated, append value and increment size
  if (queue->terminated) {
    pthread_mutex_unlock(&queue->lock);
    printf("Queue terminated: prevented pushing %u\n", value);
    return;
  }

  list_append(queue->list, value);
  queue->size++;
  pthread_mutex_unlock(&queue->lock);
}

int non_blocking_queue_pop(NonBlockingQueueT* queue, unsigned int* value) {
  
  assert(queue);

  pthread_mutex_lock(&queue->lock);
  
  // Pop fails if no elements, else pop first value in the queue
  if (queue->size == 0) {
    pthread_mutex_unlock(&queue->lock);
    return 1;
  }

  *value = list_pop_front(queue->list);
  queue->size--;

  pthread_mutex_unlock(&queue->lock);
  return 0;
}

int non_blocking_queue_empty(NonBlockingQueueT* queue) {
  
  assert(queue);
  
  // Return Boolean (queue->size == 0)
  pthread_mutex_lock(&queue->lock);
  int empty = (queue->size == 0);
  pthread_mutex_unlock(&queue->lock);
  return empty;
}

int non_blocking_queue_length(NonBlockingQueueT* queue) {
  
  assert(queue);

  // Return queue->size
  pthread_mutex_lock(&queue->lock);
  int length = queue->size;
  pthread_mutex_unlock(&queue->lock);
  return length;
}
