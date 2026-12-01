#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
#include <cstring>
#include <cstdio>
#include "file/file.h"
#include "types.h"
#include "logging.hpp"

ui64 os_read_file(const char* file_path, void* out) {
    if (out == nullptr) {
        LOG(L_ERR, "Attempting file read in an unallocated buffer, returning...");
        return 0;
    }

    // Open the file
    int file_handle = open(file_path, O_RDONLY);
    if (file_handle == -1) {
        LOG(L_ERR, "Opening file %s failed: %s", file_path, strerror(errno));
        return 0;
    }

    // Get file size
    struct stat file_stat;
    if (fstat(file_handle, &file_stat) == -1) {
        LOG(L_ERR, "Reading file size for %s failed: %s", file_path, strerror(errno));
        close(file_handle);
        return 0;
    }

    ui64 file_size = static_cast<ui64>(file_stat.st_size);

    // Read file contents
    ssize_t bytes_read = read(file_handle, out, file_size);
    if (bytes_read == -1) {
        LOG(L_ERR, "Reading file %s failed: %s", file_path, strerror(errno));
        file_size = 0;
    } else if (bytes_read != file_size) {
        LOG(L_WARN, "Partial read for file %s: expected %llu bytes, read %zd bytes", file_path, file_size, bytes_read);
        file_size = static_cast<ui64>(bytes_read);
    }

    // Close the file
    close(file_handle);
    return file_size;
}
