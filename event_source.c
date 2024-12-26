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

}

void event_source_start(useconds_t interval) {
    
}

void event_source_stop() {
}

