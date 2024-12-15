#include "non_blocking_queue.h"
#include "utilities.h"

#include <assert.h>

void testing_non_blocking_queue() {
  NonBlockingQueueT queue;
  unsigned int value;

  // Testing upon creation, Queue is empty on creation, Queue length is 0
  non_blocking_queue_create(&queue);
  assert(non_blocking_queue_empty(&queue));
  assert(non_blocking_queue_length(&queue) == 0);

  // Testing upon enqueue, Queue is not empty, Queue length is 1
  non_blocking_queue_push(&queue, 26);
  assert(!non_blocking_queue_empty(&queue));
  assert(non_blocking_queue_length(&queue) == 1);

  non_blocking_queue_push(&queue, 63);
  assert(non_blocking_queue_length(&queue) == 2);

  // Testing upon dequeue, Dequeue returns 0 for success, Value is 26, Queue length is 1
  assert(non_blocking_queue_pop(&queue, &value) == 0);
  assert(value == 26);
  assert(non_blocking_queue_length(&queue) == 1);

  assert(non_blocking_queue_pop(&queue, &value) == 0);
  assert(value == 63);
  assert(non_blocking_queue_empty(&queue));

  // Testing popping from empty queue
  assert(non_blocking_queue_pop(&queue, &value) == 1);

  non_blocking_queue_destroy(&queue);
  printf("All tests passed!\n");
}

int main() {
  testing_non_blocking_queue();
  return 0;
}
