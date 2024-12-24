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
    int thread_id = *(int*)arg;
	char formatted_message[100];

	free(arg);
	snprintf(formatted_message, sizeof(formatted_message), "Thread %d is running.\n", thread_id);
	logger_write(formatted_message);

	unsigned int iterations = 3;
	unsigned int batch_size = 3;

	for (unsigned int i = 0; i < iterations; i++) {
		snprintf(formatted_message, sizeof(formatted_message), "Thread %d has started iteration %d.\n", thread_id, i+1);
		logger_write(formatted_message);

		ProcessIdT pids[batch_size];
		
		for (unsigned int j = 0; j < batch_size; j++) {
			EvaluatorCodeT code = evaluator_terminates_after(5);

			pids[j] = simulator_create_process(code);

			if (pids[j] == (ProcessIdT)-1) {
                snprintf(formatted_message, sizeof(formatted_message), "Thread %d received termination signal. Exiting loop.\n", thread_id);
                logger_write(formatted_message);
                return NULL; // Exit the routine
            }
			
			if (pids[j] != (ProcessIdT)-1) {
				snprintf(formatted_message, sizeof(formatted_message), "Thread %d created process with PID %d.\n", thread_id, pids[j]);
				logger_write(formatted_message);
			} else {
				snprintf(formatted_message, sizeof(formatted_message), "Thread %d failed to create process.\n", thread_id);
				logger_write(formatted_message);
				pids[j] = (ProcessIdT)-1;
			}
		}

		for (unsigned int k = 0; k < batch_size; k++) {
			snprintf(formatted_message, sizeof(formatted_message), "Thread %d: Checking if PID %d is finished.", thread_id, pids[k]);
    		logger_write(formatted_message);
			
			if (pids[k] != (ProcessIdT)-1) {
				snprintf(formatted_message, sizeof(formatted_message), "Thread %d: Waiting for process PID %d to finish.", thread_id, pids[k]);
				logger_write(formatted_message);

				simulator_wait(pids[k]);

				snprintf(formatted_message, sizeof(formatted_message), "Thread %d: Process PID %d has finished.", thread_id, pids[k]);
				logger_write(formatted_message);
			}
		}

		snprintf(formatted_message, sizeof(formatted_message), "Thread %d completed iteration %d.\n", thread_id, i+1);
		logger_write(formatted_message);
	}

	snprintf(formatted_message, sizeof(formatted_message), "Thread %d is terminating.\n", thread_id);
	logger_write(formatted_message);

	return NULL;

}

void environment_start(unsigned int thread_count, unsigned int iterations, unsigned int batch_size) {
	char formatted_message[100];

	if (thread_count <= 0) {
		snprintf(formatted_message, sizeof(formatted_message), "Invalid number of threads %d", thread_count);
		logger_write(formatted_message);
		return;
	}

	threads = (pthread_t*)malloc(thread_count * sizeof(pthread_t));

	if (!threads) {
		snprintf(formatted_message, sizeof(formatted_message), "Error allocating memory for threads");
		logger_write(formatted_message);
		return;
	}

	for (int i = 0; i < thread_count; i++) {
		int* thread_id = (int*)malloc(sizeof(int));
		if (!thread_id) {
			snprintf(formatted_message, sizeof(formatted_message), "Error allocating memory for thread ID");
			logger_write(formatted_message);
			break;
		}
		*thread_id = i;

		if (pthread_create(&threads[i], NULL, terminating_routine, thread_id) != 0) {
			snprintf(formatted_message, sizeof(formatted_message), "Error creating thread");
			logger_write(formatted_message);
			free(thread_id);
			break;
		}

		snprintf(formatted_message, sizeof(formatted_message), "Thread %d created successfully.", i);
		logger_write(formatted_message);
	}

	thread_counter = thread_count;
	snprintf(formatted_message, sizeof(formatted_message), "Environment started with %d threads.", thread_count);
	logger_write(formatted_message);
}

void environment_stop() {
	char formatted_message[100];

	if (!threads) {
		snprintf(formatted_message, sizeof(formatted_message), "No threads to clean up.");
		logger_write(formatted_message);
		return;
	}
	
	for (unsigned int i = 0; i < thread_counter; i++) {
		snprintf(formatted_message, sizeof(formatted_message), "Joining thread %d.", i);
		logger_write(formatted_message);
		
		if (pthread_join(threads[i], NULL) != 0) {
			snprintf(formatted_message, sizeof(formatted_message), "Error joining thread %d", i);
			logger_write(formatted_message);
		} else {
			snprintf(formatted_message, sizeof(formatted_message), "Thread %d has finished.", i);
			logger_write(formatted_message);
		}
	}

	free(threads);
	threads = NULL;

	snprintf(formatted_message, sizeof(formatted_message), "Environment stopped. All threads have finished.");
	logger_write(formatted_message);
}
