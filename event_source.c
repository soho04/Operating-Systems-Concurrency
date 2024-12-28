#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include "event_source.h"
#include "utilities.h"
#include "simulator.h"
#include "logger.h"

static pthread_t thread;
static int running_flag = 1;
static pthread_mutex_t running_flag_mutex = PTHREAD_MUTEX_INITIALIZER;

void* event_helper(void* arg) {
    char formatted_message[100];
    
    useconds_t interval = *(useconds_t*)arg;
    free(arg); // Free the dynamically allocated interval

    while (1) {
        pthread_mutex_lock(&running_flag_mutex);
        snprintf(formatted_message, sizeof(formatted_message), "Running interval.");
        logger_write(formatted_message);
        if (!running_flag) {
            pthread_mutex_unlock(&running_flag_mutex);
            break;
        }
        pthread_mutex_unlock(&running_flag_mutex);

        simulator_event(); // Trigger the simulator event
        usleep(interval);  // Wait for the specified interval
    }

    return NULL;
}


void event_source_start(useconds_t interval) {
    char formatted_message[100];
    useconds_t* interval_arg = (useconds_t*)malloc(sizeof(useconds_t));

    if (!interval_arg) {
        snprintf(formatted_message, sizeof(formatted_message), "Memory allocation failed for interval in event_source_start.");
        logger_write(formatted_message);
        return;
    }

    *interval_arg = interval;

    if (pthread_create(&thread, NULL, event_helper, interval_arg) != 0) {
        snprintf(formatted_message, sizeof(formatted_message), "Failed to create thread in event_source.c");
        logger_write(formatted_message);
        free(interval_arg);
    } else {
        snprintf(formatted_message, sizeof(formatted_message), "Successfully created thread in event_source.c");
        logger_write(formatted_message);
    }
}

void event_source_stop() {
    char formatted_message[100];

    pthread_mutex_lock(&running_flag_mutex);
    if (running_flag) {
        running_flag = 0;
        pthread_mutex_unlock(&running_flag_mutex);
        pthread_join(thread, NULL);
        snprintf(formatted_message, sizeof(formatted_message), "Event source thread has been stopped and thread joined.");
        logger_write(formatted_message);
    } else {
        pthread_mutex_unlock(&running_flag_mutex);
        snprintf(formatted_message, sizeof(formatted_message), "No running instance of event source to stop.");
        logger_write(formatted_message);
    }
}