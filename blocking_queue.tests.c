#include <stdio.h>
#include <unistd.h>
#include "blocking_queue.h"
#include "utilities.h"
#include <assert.h>
#include <pthread.h>

// Producer: Pushes values 1-3 immediately, waits before 4, and does not push 5 
void* producer(void* testQueue) {
  BlockingQueueT* queue = (BlockingQueueT*)testQueue;

  // Push values 1, 2, 3
  for (unsigned int i = 1; i <= 3; i ++) {
    blocking_queue_push(queue, i);
    printf("Producer: Pushed %u\n", i);

    assert(blocking_queue_empty(queue) == 1);
  }

  // Wait before pushing 4
  sleep(2);
  blocking_queue_push(queue, 4);
  printf("Producer: Pushed 4\n");

  // Wait before pushing 5, but the queue will terminate
  sleep(2);
  blocking_queue_push(queue, 5);

  return NULL;
}

void* consumer(void* testQueue) {
  BlockingQueueT* queue = (BlockingQueueT*)testQueue;
  unsigned int value;

  while (1) {
    int result = blocking_queue_pop(queue, &value);

    // Result returns 1 when terminated
    if (result != 0) { 
      printf("Consumer: Queue terminated, exiting. \n");
      break;
    }

    printf("Consumer: Popped %u\n", value);
  }

  return NULL;
}

void test_producer_consumer_termination() {
  printf("Test: Producer pushes 1-3, waits before 4, and the Queue is terminated before 5.\n");
  
  BlockingQueueT queue;
  blocking_queue_create(&queue);

  pthread_t prod, cons;

  pthread_create(&prod, NULL, producer, &queue);
  pthread_create(&cons, NULL, consumer, &queue);

  // Ensures producer is done with 1-4 before producer can push 5
  sleep(3);

  printf("Queue: Terminating the queue before producer can push 5.\n");
  blocking_queue_terminate(&queue);
  assert(queue.terminated == 1);

  pthread_join(prod, NULL);
  pthread_join(cons, NULL);

  blocking_queue_destroy(&queue);

  assert(queue.list == NULL);

  printf("Test passed: Consumer exited gracefully upon termination. \n");
}

int main() {
  test_producer_consumer_termination();
  return 0;
}
