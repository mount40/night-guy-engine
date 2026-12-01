#include <windows.h>
#include "file/file.h"
#include "types.h"
#include "logging.hpp"

ui64 os_read_file(const char* file_path, void* out) {
  if (out == nullptr) {
    LOG(L_ERR, "Attetmpting file read in an unallocated buffer, returning...");
    return 0;
  }

  // void* out = nullptr;
  HANDLE file_handle =  CreateFileA(file_path, GENERIC_READ, FILE_SHARE_READ,
                                    0, OPEN_EXISTING, 0,0);
  ui32 file_size = 0;

  if (file_handle != INVALID_HANDLE_VALUE) {
    LARGE_INTEGER li_file_size;
    if (GetFileSizeEx(file_handle, &li_file_size)) {        
      file_size = static_cast<ui32>(li_file_size.QuadPart);
      // out = VirtualAlloc(0, file_size, MEM_RESERVE | MEM_COMMIT,
      //                   PAGE_READWRITE);
      
      // if (out) {
        DWORD bytes_read = 0;
        if (ReadFile(file_handle, out, file_size,
                     &bytes_read, 0)) {
        } else {
          LOG(L_ERR,
              "Opening file %s failed on reading from the file", file_path);
        }
      // } else {
      //   LOG(L_ERR,
      //       "Opening file %s failed on allocating out buffer", file_path);
      // }
    } else {
        LOG(L_ERR,
            "Opening file %s failed on reading file size", file_path);
    }
 
    CloseHandle(file_handle);
  } else {
    LOG(L_ERR,
        "Opening file %s failed on creating file handle", file_path);
  }

  return file_size;
}
