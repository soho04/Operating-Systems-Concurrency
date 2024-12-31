#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include "event_source.h"
#include "utilities.h"
#include "simulator.h"
#include "logger.h"

static pthread_t event_thread;
static int running_flag;
pthread_mutex_t flag_mutex = PTHREAD_MUTEX_INITIALIZER;


void* event_helper(void* arg) {
    useconds_t interval = *(useconds_t*)arg;
    free(arg);

    while (1) {
        pthread_mutex_lock(&flag_mutex);
        int local_flag = running_flag;
        pthread_mutex_unlock(&flag_mutex);

        if (local_flag == 0) {
            break;
        }

        simulator_event();
        usleep(interval);
    }
    return NULL;
}


void event_source_start(useconds_t interval) {
   
    pthread_mutex_lock(&flag_mutex);
    running_flag = 1;
    pthread_mutex_unlock(&flag_mutex);

    useconds_t* interval_arg = malloc(sizeof(useconds_t));
    *interval_arg = interval;

    pthread_create(&event_thread, NULL, event_helper, interval_arg);

}

void event_source_stop() {
    char formatted_message[100];

    snprintf(formatted_message, sizeof(formatted_message), "Stopping event source");
    logger_write(formatted_message);

    blocking_queue_terminate(&event_queue);
   
    pthread_mutex_lock(&flag_mutex);
    running_flag = 0;
    pthread_mutex_unlock(&flag_mutex);

    pthread_join(event_thread, NULL);
    pthread_mutex_destroy(&flag_mutex);

    snprintf(formatted_message, sizeof(formatted_message), "The thread in event source has been terminated.");
    logger_write(formatted_message);
}
