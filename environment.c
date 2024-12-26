#include "environment.h"
#include "simulator.h"
#include "utilities.h"
#include "evaluator.h"
#include "list.h"
#include "logger.h"
#include <pthread.h>
#include <stdio.h>


static pthread_t* threads;
static unsigned int thread_counter;

void* terminating_routine(void* arg) {

}

void environment_start(unsigned int thread_count, unsigned int iterations, unsigned int batch_size) {
	
}

void environment_stop() {
	
}
