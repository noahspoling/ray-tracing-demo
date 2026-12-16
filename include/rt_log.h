#ifndef RT_LOG_H
#define RT_LOG_H

#include <stdarg.h>
#include <stdio.h>

typedef enum RT_LogLevel {
    RT_LOG_DEBUG,
    RT_LOG_INFO,
    RT_LOG_WARNING,
    RT_LOG_ERROR,
    RT_LOG_NONE, // set as the minimum level to silence everything
} RT_LogLevel;

void RT_TraceLog(RT_LogLevel level, const char *fmt, ...)
#if defined(__GNUC__)
    __attribute__((format(printf, 2, 3)))
#endif
    ;

void RT_SetTraceLogLevel(RT_LogLevel min_level);
void RT_SetTraceLogFile (FILE *file); // NULL restores stderr

#endif // RT_LOG_H