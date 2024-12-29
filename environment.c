#include "environment.h"
#include "simulator.h"
#include "utilities.h"
#include "evaluator.h"
#include "list.h"
#include "logger.h"
#include <pthread.h>
#include <stdio.h>


static pthread_t* threads;
static pthread_t* blocking_threads;
static unsigned int thread_counter;
static unsigned int blocking_thread_counter;

void* terminating_routine(void* arg) {
    // ThreadArg* thread_data = (ThreadArg*)arg;
    // int thread_id = thread_data->thread_id;
    // unsigned int iterations = thread_data->iterations;
    // unsigned int batch_size = thread_data->batch_size;

	// char formatted_message[100];

	// free(arg);
	// snprintf(formatted_message, sizeof(formatted_message), "Thread %d is running.\n", thread_id);
	// logger_write(formatted_message);

	// for (unsigned int i = 0; i < iterations; i++) {
	// 	snprintf(formatted_message, sizeof(formatted_message), "Thread %d has started iteration %d.\n", thread_id, i+1);
	// 	logger_write(formatted_message);

	// 	ProcessIdT pids[batch_size];
		
	// 	for (unsigned int j = 0; j < batch_size; j++) {
	// 		EvaluatorCodeT code = evaluator_terminates_after(5);

	// 		pids[j] = simulator_create_process(code);

	// 		if (pids[j] == (ProcessIdT)-1) {
    //             snprintf(formatted_message, sizeof(formatted_message), "Thread %d received termination signal. Exiting loop.\n", thread_id);
    //             logger_write(formatted_message);
    //             return NULL; 
    //         }
			
	// 		if (pids[j] != (ProcessIdT)-1) {
	// 			snprintf(formatted_message, sizeof(formatted_message), "Thread %d created process with PID %d.\n", thread_id, pids[j]);
	// 			logger_write(formatted_message);
	// 		} else {
	// 			snprintf(formatted_message, sizeof(formatted_message), "Thread %d failed to create process.\n", thread_id);
	// 			logger_write(formatted_message);
	// 			pids[j] = (ProcessIdT)-1;
	// 		}
	// 	}

	// 	for (unsigned int k = 0; k < batch_size; k++) {
	// 		snprintf(formatted_message, sizeof(formatted_message), "Thread %d: Checking if PID %d is finished.", thread_id, pids[k]);
    // 		logger_write(formatted_message);
			
	// 		if (pids[k] != (ProcessIdT)-1) {
	// 			snprintf(formatted_message, sizeof(formatted_message), "Thread %d: Waiting for process PID %d to finish.", thread_id, pids[k]);
	// 			logger_write(formatted_message);

	// 			simulator_wait(pids[k]);

	// 			snprintf(formatted_message, sizeof(formatted_message), "Thread %d: Process PID %d has finished.", thread_id, pids[k]);
	// 			logger_write(formatted_message);
	// 		}
	// 	}

	// }

	// snprintf(formatted_message, sizeof(formatted_message), "Thread %d is terminating.\n", thread_id);
	// logger_write(formatted_message);

	// return NULL;

}

void* blocking_routine(void* arg) {
	// ThreadArg* thread_data2 = (ThreadArg*)arg;
    // int thread_id = thread_data2->thread_id;
    // unsigned int iterations = thread_data2->iterations;
    // unsigned int batch_size = thread_data2->batch_size;

	// char formatted_message[100];

	// for (unsigned int i = 0; i < iterations; i++) {
	// 	snprintf(formatted_message, sizeof(formatted_message), "Thread %d has started blocking routine iteration %d.\n", thread_id, i+1);
	// 	logger_write(formatted_message);

	// 	ProcessIdT pids[batch_size];

	// 	for (unsigned int j = 0; j < batch_size; j++) {
	// 		EvaluatorCodeT code = evaluator_blocking_terminates_after(5);

	// 		pids[j] = simulator_create_process(code);

	// 		if (pids[j] == (ProcessIdT)-1) {
    //             snprintf(formatted_message, sizeof(formatted_message), "Thread %d received termination signal. Exiting loop.\n", thread_id);
    //             logger_write(formatted_message);
    //             return NULL; 
    //         }
			
	// 		if (pids[j] != (ProcessIdT)-1) {
	// 			snprintf(formatted_message, sizeof(formatted_message), "Thread %d created process with PID %d.\n", thread_id, pids[j]);
	// 			logger_write(formatted_message);
	// 		} else {
	// 			snprintf(formatted_message, sizeof(formatted_message), "Thread %d failed to create process.\n", thread_id);
	// 			logger_write(formatted_message);
	// 			pids[j] = (ProcessIdT)-1;
	// 		}
	// 	}

	// 	for (unsigned int k = 0; k < batch_size; k++) {
	// 		snprintf(formatted_message, sizeof(formatted_message), "Thread %d: Checking if PID %d is finished.", thread_id, pids[k]);
    // 		logger_write(formatted_message);
			
	// 		if (pids[k] != (ProcessIdT)-1) {
	// 			snprintf(formatted_message, sizeof(formatted_message), "Thread %d: Waiting for process PID %d to finish.", thread_id, pids[k]);
	// 			logger_write(formatted_message);

	// 			// simulator_wait(pids[k]);

	// 			snprintf(formatted_message, sizeof(formatted_message), "Thread %d: Process PID %d has finished.", thread_id, pids[k]);
	// 			logger_write(formatted_message);
	// 		}
	// 	}
	// }

	// snprintf(formatted_message, sizeof(formatted_message), "Blocking thread %d is terminating.\n", thread_id);
	// logger_write(formatted_message);
	// return NULL;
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
		ThreadArg* thread_data = (ThreadArg*)malloc(sizeof(ThreadArg));
		if (!thread_data) {
			snprintf(formatted_message, sizeof(formatted_message), "Error allocating memory for thread data");
			logger_write(formatted_message);
			break;
		}
        thread_counter++;

		thread_data->thread_id = thread_counter;
        thread_data->iterations = iterations;
        thread_data->batch_size = batch_size;

		if (pthread_create(&threads[i], NULL, terminating_routine, thread_data) != 0) {
			snprintf(formatted_message, sizeof(formatted_message), "Error creating thread");
			logger_write(formatted_message);
			free(thread_data);
			break;
		}

		snprintf(formatted_message, sizeof(formatted_message), "Thread %d created successfully.", i);
		logger_write(formatted_message);
	}

	blocking_threads = (pthread_t*)malloc(thread_count * sizeof(pthread_t));

	for (unsigned int i = 0; i < thread_count; i++) {
		ThreadArg* thread_data2 = (ThreadArg*)malloc(sizeof(ThreadArg));
		if (!thread_data2) {
			snprintf(formatted_message, sizeof(formatted_message), "Error allocating memory for blocking_routine thread data");
            logger_write(formatted_message);
            break;
		}

		blocking_thread_counter++;
        thread_data2->thread_id = blocking_thread_counter;
        thread_data2->iterations = iterations;
        thread_data2->batch_size = batch_size;

		if (pthread_create(&blocking_threads[i], NULL, blocking_routine, thread_data2) != 0) {
            snprintf(formatted_message, sizeof(formatted_message), "Error creating thread for blocking_routine");
            logger_write(formatted_message);
            free(thread_data2);
            break;
        }

		snprintf(formatted_message, sizeof(formatted_message), "Blocking routine thread %d created successfully.", i);
        logger_write(formatted_message);
	}

	
	snprintf(formatted_message, sizeof(formatted_message), "Environment started with %d threads.", thread_count);
	logger_write(formatted_message);

}



void environment_stop() {
	char formatted_message[200];

	snprintf(formatted_message, sizeof(formatted_message), 
         "thread_counter: %u, blocking_thread_counter: %u--------------------------------------------------------------------------------", thread_counter, blocking_thread_counter);
	logger_write(formatted_message);

	if (!threads) {
		snprintf(formatted_message, sizeof(formatted_message), "No threads to clean up.");
		logger_write(formatted_message);
	}
	if (!blocking_threads) {
    	snprintf(formatted_message, sizeof(formatted_message), "Error: blocking_threads array is NULL.");
    	logger_write(formatted_message);
	}

	snprintf(formatted_message, sizeof(formatted_message), "Threads in thread array = %u Threads in blocking threads array = %u", thread_counter, blocking_thread_counter);
	logger_write(formatted_message);

	for (unsigned int i = 0; i < thread_counter; i++) {
		snprintf(formatted_message, sizeof(formatted_message), "Threads in Thread array %d------------------------", i);
		logger_write(formatted_message);
	}

	for (unsigned int i = 0; i < blocking_thread_counter; i++) {
		snprintf(formatted_message, sizeof(formatted_message), "Threads in Blocking Thread array %d--------------------------", i);
		logger_write(formatted_message);
	}


	for (unsigned int i = 0; i < thread_counter; i++) {
		snprintf(formatted_message, sizeof(formatted_message), "Joining thread %d.", i);
		logger_write(formatted_message);
		
		if (pthread_join(threads[i], NULL) != 0) {
			snprintf(formatted_message, sizeof(formatted_message), "Error joining thread %d", i);
			logger_write(formatted_message);
		} else {
			snprintf(formatted_message, sizeof(formatted_message), "Thread %d has finished has finished in environment stop - non-blocking thread.", i);
			logger_write(formatted_message);
		}
	}

	for (unsigned int i = 0; i < blocking_thread_counter; i++) {
		snprintf(formatted_message, sizeof(formatted_message), "Joining blocking thread %d. ", i);
		logger_write(formatted_message);
		
		if (pthread_join(blocking_threads[i], NULL) != 0) {
			snprintf(formatted_message, sizeof(formatted_message), "Error joining thread %d", i);
			logger_write(formatted_message);
		} else {
			snprintf(formatted_message, sizeof(formatted_message), "Thread %d has finished in environment stop - blocking", i);
			logger_write(formatted_message);
		}
	}


	free(threads);
	threads = NULL;

	free(blocking_threads);
	blocking_threads = NULL;

	snprintf(formatted_message, sizeof(formatted_message), "Environment stopped. All threads have finished.");
	logger_write(formatted_message);

}
