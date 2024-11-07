#include "logger.h"
#include "utilities.h"
#include <sys/time.h>
#include <time.h>
#include <stdio.h>
#include <string.h>

// Student: Ashim Shreesh Rana ID: 20585789

int message_number = 0;

void logger_start() {
}

void logger_stop() {
}

void logger_write(char const* message) {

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
    
}
