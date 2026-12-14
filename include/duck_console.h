#ifndef DUCK_CONSOLE
#define DUCK_CONSOLE

#include <stdlib.h>
#include <stdio.h>

static inline void printError(const char *msg, int shouldExit){
    fprintf(stderr, "%s\n", msg);
    if (shouldExit)
        exit(EXIT_FAILURE);
}

static inline void printLog(const char *msg){
    fprintf(stdout, "[LOG] %s\n", msg);
}

static inline void printWarning(const char *msg){
    fprintf(stderr, "[WARNING] %s\n", msg);
}

#endif /* DUCK_CONSOLE */