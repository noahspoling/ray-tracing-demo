#include "rt_log.h"

static RT_LogLevel log_min_level = RT_LOG_INFO;
static FILE       *log_file      = NULL; // NULL means stderr

void               RT_SetTraceLogLevel(RT_LogLevel min_level) {
    log_min_level = min_level;
}
void RT_SetTraceLogFile(FILE *file) {
    log_file = file;
}

void RT_TraceLog(RT_LogLevel level, const char *fmt, ...) {
    if (level < log_min_level)
        return;

    static const char *names[] = {"DEBUG", "INFO", "WARNING", "ERROR"};
    char               message[1024];

    va_list            args;
    va_start(args, fmt);
    vsnprintf(message, sizeof message, fmt, args);
    va_end(args);

    FILE *out = log_file ? log_file : stderr;
    fprintf(out, "%s: %s\n", names[level], message);
    fflush(out);
}