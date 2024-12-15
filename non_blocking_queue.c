#include "non_blocking_queue.h"
#include "utilities.h"

#include <assert.h>

void non_blocking_queue_create(NonBlockingQueueT* queue) {
  
  assert(queue);
  
  queue->list = list_create();
  queue->size = 0;
}

void non_blocking_queue_destroy(NonBlockingQueueT* queue) {

  assert(queue);

  list_destroy(queue->list);
  queue->list = NULL;
  queue->size = 0;
}

void non_blocking_queue_push(NonBlockingQueueT* queue, unsigned int value) {

  assert(queue);

  list_append(queue->list, value);
  queue->size++;
}

int non_blocking_queue_pop(NonBlockingQueueT* queue, unsigned int* value) {
  
  assert(queue);

  if (queue->size == 0) {
    return 1;
  }

  *value = list_pop_front(queue->list);
  queue->size--;
  return 0;
}

int non_blocking_queue_empty(NonBlockingQueueT* queue) {
  
  assert(queue);

  return (queue->size == 0);
}

int non_blocking_queue_length(NonBlockingQueueT* queue) {
  
  assert(queue);

  return queue->size;
}
