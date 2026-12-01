#include <windows.h>
#include <cstdio>
#include <cstdarg>
#include <ctime>
#include <cstring>

static HANDLE std_out = GetStdHandle(STD_OUTPUT_HANDLE);

enum LogLevel { L_DBG = 0, L_INFO, L_WARN, L_ERR };

// NOTE: The log level for the current application
#define APP_LOG_LEVEL L_DBG

void get_timestamp(char* buffer, size_t buffer_size) {
    if (!buffer || buffer_size == 0) {
        return;
    }

    // Get the current system time
    SYSTEMTIME system_time;
    GetLocalTime(&system_time);

    // Format the timestamp as "YYYY-MM-DD HH:MM:SS"
    snprintf(buffer, buffer_size, "%04d-%02d-%02d %02d:%02d:%02d",
             system_time.wYear,
             system_time.wMonth,
             system_time.wDay,
             system_time.wHour,
             system_time.wMinute,
             system_time.wSecond);
}

const char* extract_file_name(const char* file_path) {
    const char* last_slash = strrchr(file_path, '\\');
    if (!last_slash) {
        last_slash = strrchr(file_path, '/'); // Handle forward slashes for Unix-style paths
    }
    return (last_slash) ? (last_slash + 1) : file_path;
}

const char* get_log_level_str(LogLevel level) {
  switch (level) {      
    case L_DBG: return "DEBUG";
    case L_INFO: return "INFO";
    case L_WARN: return "WARN";
    case L_ERR:  return "ERR";
    default:   return "UNKNOWN";
  }
}

// Variadic log function with log level, timestamp, file name, and line number
void log_message(LogLevel level, const char* file, int line, const char* format, ...) {
    if (std_out == NULL || std_out == INVALID_HANDLE_VALUE) {
        return;
    }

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

    DWORD written = 0;
    WriteConsoleA(std_out, final_message, strlen(final_message), &written, NULL);
}

// Convenience macro to simplify logging
#define LOG(level, format, ...) log_message(level, __FILE__, __LINE__, format, __VA_ARGS__)
