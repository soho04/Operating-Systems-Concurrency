#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include "event_source.h"
#include "utilities.h"
#include "simulator.h"
#include "logger.h"

static pthread_t event_thread;
pthread_mutex_t flag_mutex;

typedef struct Flag {
  volatile int running;
  pthread_mutex_t lock;
} Flag;

static Flag running_flag;

void* event_helper(void* arg) {
    useconds_t interval = *(useconds_t*)arg;
    free(arg);

    char formatted_message[100];

    while (1) {
        int local_flag;

        pthread_mutex_lock(&running_flag.lock);
        local_flag = running_flag.running;
        pthread_mutex_unlock(&running_flag.lock);

        // snprintf(formatted_message, sizeof(formatted_message), "value of flag is %d", local_flag);
        // logger_write(formatted_message);

        if (local_flag == 0) {
            snprintf(formatted_message, sizeof(formatted_message), "Local flag is breaking loop.----------------------------------------");
            logger_write(formatted_message);
            break;
        }
        
        simulator_event();
        usleep(interval);
    }

}


void event_source_start(useconds_t interval) {
    char log_message[100];
    useconds_t* interval_arg = (useconds_t*)malloc(sizeof(useconds_t));

    *interval_arg = interval;

    pthread_mutex_init(&running_flag.lock, NULL);

    pthread_mutex_lock(&running_flag.lock);
    running_flag.running = 1;
    pthread_mutex_unlock(&running_flag.lock);

    pthread_create(&event_thread, NULL, event_helper, interval_arg);

    pthread_t thread_id = pthread_self();

    snprintf(log_message, sizeof(log_message), "Thread ID %lu started in event_source.------------------------------", thread_id);
    logger_write(log_message);
}

void event_source_stop() {
    char log_message[100];

    snprintf(log_message, sizeof(log_message), "Event source stopping.----------------------------------------");
    logger_write(log_message);

    pthread_mutex_lock(&running_flag.lock);
    running_flag.running = 0;
    pthread_mutex_unlock(&running_flag.lock);

    pthread_join(event_thread, NULL);

    pthread_mutex_destroy(&running_flag.lock);

}
