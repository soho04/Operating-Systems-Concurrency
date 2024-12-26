#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include "event_source.h"
#include "utilities.h"
#include "simulator.h"
#include "logger.h"

static pthread_t thread;
static int running_flag = 1;

void* event_helper(void* arg) {
//     useconds_t interval = *(useconds_t*)arg;

//     while (running_flag) {
//         simulator_event();
//         usleep(interval);
//     }
//     return NULL;
}

void event_source_start(useconds_t interval) {
    char formatted_message[100];
    useconds_t interval_arg;
    interval_arg = interval;

    if (pthread_create(&thread, NULL, event_helper, &interval_arg) != 0) {
        snprintf(formatted_message, sizeof(formatted_message), "Failed to create thread in event_source.c");
        logger_write(formatted_message);
    } else {
        snprintf(formatted_message, sizeof(formatted_message), "Successfully created thread in event_source.c");
        logger_write(formatted_message);
    }
}

void event_source_stop() {
    char formatted_message[100];
    
    if (running_flag) {
        running_flag = 0;
        pthread_join(thread, NULL);
        snprintf(formatted_message, sizeof(formatted_message), "Event source thread has been stopped and thread joined.");
        logger_write(formatted_message);
    } else {
        snprintf(formatted_message, sizeof(formatted_message), "No running instance of event source to stop.");
        logger_write(formatted_message);
    }
}

