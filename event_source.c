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
    
}


void event_source_start(useconds_t interval) {
    
}

void event_source_stop() {
    char formatted_message[100];

    snprintf(formatted_message, sizeof(formatted_message), "In event source stop");
    logger_write(formatted_message);
}