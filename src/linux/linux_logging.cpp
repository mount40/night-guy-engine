#include <iostream>
#include <cstdio>
#include <cstdarg>
#include <ctime>
#include <cstring>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

enum LogLevel { L_DBG = 0, L_INFO, L_WARN, L_ERR };

// NOTE: The log level for the current application
#define APP_LOG_LEVEL L_DBG

void get_timestamp(char* buffer, size_t buffer_size) {
    if (!buffer || buffer_size == 0) {
        return;
    }

    // Get the current system time
    time_t raw_time;
    struct tm* time_info;

    time(&raw_time);
    time_info = localtime(&raw_time);

    // Format the timestamp as "YYYY-MM-DD HH:MM:SS"
    strftime(buffer, buffer_size, "%Y-%m-%d %H:%M:%S", time_info);
}

const char* extract_file_name(const char* file_path) {
    const char* last_slash = strrchr(file_path, '/'); // Handle Unix-style paths
    return (last_slash) ? (last_slash + 1) : file_path;
}

const char* get_log_level_str(LogLevel level) {
    switch (level) {
        case L_DBG: return "DEBUG";
        case L_INFO: return "INFO";
        case L_WARN: return "WARN";
        case L_ERR:  return "ERR";
        default:     return "UNKNOWN";
    }
}

// Variadic log function with log level, timestamp, file name, and line number
void log_message(LogLevel level, const char* file, int line, const char* format, ...) {
    if (level < APP_LOG_LEVEL) {
        return;
    }

    char timestamp[64];
    get_timestamp(timestamp, sizeof(timestamp));

    const char* file_name = extract_file_name(file);

    char prefix[256];
    snprintf(prefix, sizeof(prefix), "[%s] [%s] %s:%d ", timestamp, get_log_level_str(level), file_name, line);

    char message[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);

    char final_message[1300];
    snprintf(final_message, sizeof(final_message), "%s%s\n", prefix, message);

    // Write to standard output
    write(STDOUT_FILENO, final_message, strlen(final_message));
}

// Convenience macro to simplify logging
#define LOG(level, format, ...) log_message(level, __FILE__, __LINE__, format, ##__VA_ARGS__)
