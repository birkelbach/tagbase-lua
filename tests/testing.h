/* Header file for our tests */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <tagbase.h>

#define __FILENAME__ (strrchr(__FILE__, '/') ? strrchr(__FILE__, '/') + 1 : __FILE__)

/* This replaces the normal assert but does what we want and doesn't go away in production code */
#define xassert(expr)  do {  \
        if(!(expr)) { \
            fprintf(stderr, "Test Fail (%s) - %s:%d\n",#expr, __FILENAME__, __LINE__); \
            abort(); \
        } \
    } while(0)

/* This is a debug print statement that will not be compiled away when DEBUG is defined */
#define TP(...)  do {   \
    fprintf(stderr, __VA_ARGS__); \
    fprintf(stderr, " : %s:%d --> %s()\n", __FILENAME__, __LINE__, __func__); \
} while(0)

