#include "environment.h"
#include "simulator.h"
#include "utilities.h"
#include "evaluator.h"
#include "list.h"
#include "logger.h"
#include <pthread.h>
#include <stdio.h>



static pthread_t environment_threads[10];
static unsigned int thread_counter = 0;

void* terminating_routine(void* arg) {
    ThreadArg* thread_data = (ThreadArg*)arg;
    int thread_id = thread_data->thread_id;
    unsigned int iterations = thread_data->iterations;
    unsigned int batch_size = thread_data->batch_size;

	char formatted_message[100];

	for (unsigned int i = 0; i < iterations; i++) {

		for (unsigned int j = 0; j < batch_size; j++) {
	
			EvaluatorCodeT code = evaluator_terminates_after(5);

			unsigned int pid = simulator_create_process(code);

			snprintf(formatted_message, sizeof(formatted_message), "Process: Created terminating process with ID %d", pid);
  			logger_write(formatted_message);

			simulator_wait(pid);
		}

	}

	return NULL;
}

void* blocking_routine(void* arg) {
	ThreadArg* thread_data = (ThreadArg*)arg;
    int thread_id = thread_data->thread_id;
    unsigned int iterations = thread_data->iterations;
    unsigned int batch_size = thread_data->batch_size;
	char formatted_message[100];

	for (int i = 0; i < iterations; i++) {
		for (int j = 0; j < batch_size; j++) {

			EvaluatorCodeT code = evaluator_blocking_terminates_after(5);

			unsigned int pid = simulator_create_process(code);

			snprintf(formatted_message, sizeof(formatted_message), "Process: Created blocking process with ID %d", pid);
  			logger_write(formatted_message);

			simulator_wait(pid);
		}
	}

}

void* infinite_routine(void* arg) {
	ThreadArg* thread_data = (ThreadArg*)arg;
    int thread_id = thread_data->thread_id;
    unsigned int iterations = thread_data->iterations;
    unsigned int batch_size = thread_data->batch_size;
	char formatted_message[100];

	for (int i = 0; i < iterations; i++) {
		for (int j = 0; j < batch_size; j++) {

			ProcessIdT pid = simulator_create_process(evaluator_infinite_loop);

			snprintf(formatted_message, sizeof(formatted_message), "Process: Created infinite process with ID %d", pid);
  			logger_write(formatted_message);

			simulator_kill(pid);

			simulator_wait(pid);
		}
	}

}

void environment_start(unsigned int thread_count, unsigned int iterations, unsigned int batch_size) {

	for (int i = 0; i < thread_count; i++) {
		ThreadArg* thread_data = (ThreadArg*)malloc(sizeof(ThreadArg));

		thread_data->thread_id = thread_counter;
		thread_data->iterations = iterations;
		thread_data->batch_size = batch_size;

		pthread_create(&environment_threads[thread_counter], NULL, terminating_routine, thread_data);
		thread_counter++;
	}

	for (int i = 0; i < thread_count; i++) {
		ThreadArg* thread_data = (ThreadArg*)malloc(sizeof(ThreadArg));

		thread_data->thread_id = thread_counter;
		thread_data->iterations = iterations;
		thread_data->batch_size = batch_size;

		pthread_create(&environment_threads[thread_counter], NULL, blocking_routine, thread_data);
		thread_counter++;
	}

	for (int i = 0; i < thread_count; i++) {
		ThreadArg* thread_data = (ThreadArg*)malloc(sizeof(ThreadArg));

		thread_data->thread_id = thread_counter;
		thread_data->iterations = iterations;
		thread_data->batch_size = batch_size;

		pthread_create(&environment_threads[thread_counter], NULL, infinite_routine, thread_data);
		thread_counter++;
	}

}



void environment_stop() {
	char formatted_message[100];

	for (unsigned int i = 0; i < thread_counter; i++) {
		pthread_join(environment_threads[i], NULL);
	}

}
