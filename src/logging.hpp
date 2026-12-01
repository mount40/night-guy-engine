#pragma once
#include <cstdio>
#include <cstdarg>
#include <ctime>
#include <cstring>

// Platform detection
#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>
static HANDLE std_out = GetStdHandle(STD_OUTPUT_HANDLE);
#else
#include <unistd.h>
#include <sys/time.h>
#endif

enum LogLevel { L_DBG = 0, L_INFO, L_WARN, L_ERR };

// NOTE: The log level for the current application
#define APP_LOG_LEVEL L_DBG

// Get the current timestamp in "YYYY-MM-DD HH:MM:SS" format
static void get_timestamp(char* buffer, size_t buffer_size) {
    if (!buffer || buffer_size == 0) {
        return;
    }

#if defined(_WIN32) || defined(_WIN64)
    SYSTEMTIME system_time;
    GetLocalTime(&system_time);
    snprintf(buffer, buffer_size, "%04d-%02d-%02d %02d:%02d:%02d",
             system_time.wYear,
             system_time.wMonth,
             system_time.wDay,
             system_time.wHour,
             system_time.wMinute,
             system_time.wSecond);
#else
    struct timeval tv;
    gettimeofday(&tv, nullptr);

    struct tm* tm_info = localtime(&tv.tv_sec);
    strftime(buffer, buffer_size, "%Y-%m-%d %H:%M:%S", tm_info);
#endif
}

// Extract the file name from a path
static const char* extract_file_name(const char* file_path) {
    const char* last_slash = strrchr(file_path, '/');
#if defined(_WIN32) || defined(_WIN64)
    if (!last_slash) {
        last_slash = strrchr(file_path, '\\');
    }
#endif
    return (last_slash) ? (last_slash + 1) : file_path;
}

// Map LogLevel to string representations
static const char* get_log_level_str(LogLevel level) {
    switch (level) {
    case L_DBG: return "DEBUG";
    case L_INFO: return "INFO";
    case L_WARN: return "WARN";
    case L_ERR:  return "ERR";
    default:     return "UNKNOWN";
    }
}

// Variadic log function with log level, timestamp, file name, and line number
inline void log_message(LogLevel level, const char* file, int line, const char* format, ...) {
    char timestamp[64];
    get_timestamp(timestamp, sizeof(timestamp));

    const char* file_name = extract_file_name(file);

    if (level < APP_LOG_LEVEL) {
        return;
    }

    char prefix[256];
    snprintf(prefix, sizeof(prefix), "[%s] [%s] %s:%d ", timestamp, get_log_level_str(level), file_name, line);

    char message[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);

    char final_message[1300];
    snprintf(final_message, sizeof(final_message), "%s%s\n", prefix, message);

#if defined(_WIN32) || defined(_WIN64)
    // Windows implementation
    DWORD written = 0;
    if (std_out != INVALID_HANDLE_VALUE) {
        WriteConsoleA(std_out, final_message, (DWORD)strlen(final_message), &written, NULL);
    }
#else
    // Linux/Unix implementation
    ssize_t result = write(STDOUT_FILENO, final_message, strlen(final_message));
    (void)result; // Explicitly ignore the return value
#endif
}

// Convenience macro to simplify logging
#define LOG(level, format, ...) log_message(level, __FILE__, __LINE__, format, ##__VA_ARGS__)
