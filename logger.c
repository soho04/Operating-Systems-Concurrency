#include "logger.h"
#include "utilities.h"
#include <sys/time.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>

// Student: Ashim Shreesh Rana ID: 20585789

int message_number = 0;
static pthread_mutex_t logger_mutex = PTHREAD_MUTEX_INITIALIZER;    

void logger_start() {
    pthread_mutex_init(&logger_mutex, NULL);
}

void logger_stop() {
    pthread_mutex_destroy(&logger_mutex);
}

void logger_write(char const* message) {

    pthread_mutex_lock(&logger_mutex);

    struct timeval currentTime;
    gettimeofday(&currentTime, NULL);

    struct tm *localTime = localtime(&currentTime.tv_sec);

    printf("%d : %02d:%02d:%02d : %s\n", 
        message_number,
        localTime->tm_hour,
        localTime->tm_min,
        localTime->tm_sec,
        message
    );

    message_number += 1;
    pthread_mutex_unlock(&logger_mutex);
    
}
