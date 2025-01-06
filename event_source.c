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

    // Execute simulator_event() every interval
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

    // Set space for interval and create event soucr thread executing event_helper
    useconds_t* interval_arg = malloc(sizeof(useconds_t));
    *interval_arg = interval;

    if (pthread_create(&event_thread, NULL, event_helper, interval_arg) != 0) {
        logger_write("Error: Failed to create event thread.");
        free(interval_arg);
        exit(EXIT_FAILURE);
    }
}

void event_source_stop() {

    // Terminate event queue in event source to stop infinite loop
    blocking_queue_terminate(&event_queue);
   
    pthread_mutex_lock(&flag_mutex);
    running_flag = 0;
    pthread_mutex_unlock(&flag_mutex);

    // Wait and join thread
    pthread_join(event_thread, NULL);
    pthread_mutex_destroy(&flag_mutex);

}
