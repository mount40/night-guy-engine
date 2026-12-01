#pragma once
#include <Windows.h>
#include <float.h>
#include <stdio.h>
#include <cstdio>
#include <cstdarg>
#include <ctime>
#include <gl/gl.h>

#include "night_guy.h"
#include "renderer/renderer.h"

struct Win32WindowDimension {
    i32 width;
    i32 height;
};

static bool g_running;
static OffscreenBuffer g_backbuffer;

void win32_init_console() {
  // Attach to the parent process's console
  if (AttachConsole(ATTACH_PARENT_PROCESS)) {
    // Redirect STDOUT, STDIN, STDERR to the attached console
    freopen("CONOUT$", "w", stdout);
    freopen("CONIN$", "r", stdin);
    freopen("CONOUT$", "w", stderr);

    std_out = GetStdHandle(STD_OUTPUT_HANDLE);
  } else {
    // If no parent console, log an error
    MessageBoxA(NULL, "Failed to attach to a console.", "Error", MB_OK | MB_ICONERROR);
  }
}

Win32WindowDimension
win32_get_window_dimension(HWND win)
{
    Win32WindowDimension result;
    
    RECT client_rect;
    GetClientRect(win, &client_rect);
    result.width = client_rect.right - client_rect.left;
    result.height = client_rect.bottom - client_rect.top;
    
    return(result);
}

static void
win32_resize_dib_section(OffscreenBuffer* buffer, i32 width, i32 height) {
  if (buffer->mem != nullptr) {
    VirtualFree(buffer->mem, 0 , MEM_RELEASE);
  }

  buffer->width = width;
  buffer->height = height;
  
  i16 bytes_per_pixel = 4;
  i32 bitmap_mem_size = (buffer->width * buffer->height) * bytes_per_pixel;
  // Allocates memory for the bitmap buffer
  buffer->mem = VirtualAlloc(0, bitmap_mem_size, MEM_COMMIT, PAGE_READWRITE);
  buffer->pitch = width * bytes_per_pixel;
}

static void
win32_display_buffer_in_window(HDC device_context,
                               i32 window_width, i32 window_height,
                               const OffscreenBuffer& buffer) {
    BITMAPINFO info;
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = buffer.width;
    info.bmiHeader.biHeight = -buffer.height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    StretchDIBits(device_context,
                  0, 0, window_width, window_height,
                  0, 0, buffer.width, buffer.height,
                  buffer.mem, &info,
                  DIB_RGB_COLORS, SRCCOPY);
}

LRESULT CALLBACK
win32_main_window_callback(HWND window_handle,
                           UINT message,
                           WPARAM w_param,
                           LPARAM l_param)
{
  LRESULT result = 0;
  switch (message) {
  case WM_CREATE: {
    LOG(L_DBG, "WM_CREATE");

    // Define a temporary PFD for the initial context
    PIXELFORMATDESCRIPTOR pfd = {
      sizeof(PIXELFORMATDESCRIPTOR),
      1,
      PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
      PFD_TYPE_RGBA,
      32,
      0, 0, 0, 0, 0, 0,
      0,
      0,
      0,
      0, 0, 0, 0,
      24,
      8,
      0,
      PFD_MAIN_PLANE,
      0,
      0, 0, 0
    };

    HDC device_context = GetDC(window_handle);

    // Choose and set pixel format
    int pixel_format = ChoosePixelFormat(device_context, &pfd);
    if (!SetPixelFormat(device_context, pixel_format, &pfd)) {
      LOG(L_ERR, "Failed to set pixel format.");
      PostQuitMessage(0);
      return -1;
    }

    LOG(L_DBG, "Modern OpenGL context successfully created.");
    ReleaseDC(window_handle, device_context);
  } break;
  case WM_DESTROY: {
    LOG(L_DBG, "WM_DESTROY");
    g_running = false;
  } break;
  case WM_CLOSE: {
    LOG(L_DBG, "WM_CLOSE");
    PostQuitMessage(0);	
    g_running = false;
  } break;

  case WM_ACTIVATEAPP: {
  } break;
  case WM_SYSKEYDOWN:
  case WM_SYSKEYUP:
  case WM_KEYDOWN:
  case WM_KEYUP: {
    LOG(L_DBG, "Key with code %d used", w_param);
    ui32 vk_code = w_param;
    bool was_down = ((l_param & (1 << 30)) != 0);
    bool is_down = ((l_param & (1 << 31)) == 0);

    if (was_down != is_down) {
      if (vk_code == VK_ESCAPE) {
        LOG(L_DBG, "ESCAPE pressed");
        if (is_down) {
          g_running = false;
        }
        if (was_down) {
          LOG(L_DBG, "WAS DOWN\n");
        }
      }
    }
  } break;
  case WM_PAINT: {
    LOG(L_DBG, "WM_PAINT");
    PAINTSTRUCT paint;
    HDC device_context = BeginPaint(window_handle, &paint);
    Win32WindowDimension dimension = win32_get_window_dimension(window_handle);
    win32_display_buffer_in_window(device_context, dimension.width, 
                                   dimension.height,
                                   g_backbuffer);
    EndPaint(window_handle, &paint);
  } break;

  default: {
    result = DefWindowProc(window_handle, message, w_param, l_param);	
  } break;
  }
    
  return result;
}

int CALLBACK
WinMain(HINSTANCE instance,
        HINSTANCE prev_instance,
        LPSTR cmd_line,
        int show_code)
{
  win32_init_console();
  LARGE_INTEGER cpu_frequency;
  QueryPerformanceFrequency(&cpu_frequency);

  WNDCLASS window_class = {};
  win32_resize_dib_section(&g_backbuffer, WIN_WIDTH, WIN_HEIGHT);

  window_class.style         = CS_HREDRAW | CS_VREDRAW;
  window_class.lpfnWndProc   = win32_main_window_callback;
  window_class.hInstance     = instance;
  window_class.hbrBackground = (HBRUSH)(COLOR_BACKGROUND);
  window_class.lpszClassName = "STATIC";
  window_class.style         = CS_OWNDC;

  if (RegisterClass(&window_class)) {
    HWND window = CreateWindowExA(0, window_class.lpszClassName,
                                  "Parkme", 
                                  WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_SYSMENU,
                                  CW_USEDEFAULT,
                                  CW_USEDEFAULT,
                                  WIN_WIDTH,
                                  WIN_HEIGHT,
                                  0,
                                  0,
                                  instance,
                                  0);
        
    if (window) {
      GameMemory memory;
      memory.persist_mem_size = MB(64);
      // TODO(Vassilen): ensure these pointers are the same when they get freed
      memory.persist_mem = VirtualAlloc(0, memory.persist_mem_size,
                                        MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
      memory.trans_mem_size = MB(64); // GB((ui64)1);
      memory.trans_mem = VirtualAlloc(0, memory.trans_mem_size,
                                      MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
      memory.is_init = true;

      if (memory.persist_mem && memory.trans_mem) {
        //  Initialize D3D12
        if (!renderer_init(window, WIN_WIDTH, WIN_HEIGHT)) {
          LOG(L_ERR, "Renderer_Initialize failed.");
          return -1;
        }
                
        g_running = true;

        LARGE_INTEGER start_counter;
        QueryPerformanceCounter(&start_counter);
        r64 delta_time = 0.0f;

        while (g_running) {
          // Process Windows messages
          MSG message;
          while (PeekMessage(&message, 0, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) {
              g_running = false;
            }

            TranslateMessage(&message);
            DispatchMessage(&message);
          }

          // Game logic and rendering
          game_update_render(&memory, &g_backbuffer, delta_time);

          // Swap OpenGL buffers (present the frame)
          HDC device_context = GetDC(window);
          SwapBuffers(device_context);
          ReleaseDC(window, device_context);

          // Frame timing
          LARGE_INTEGER end_counter;
          QueryPerformanceCounter(&end_counter);
          i64 elapsed_counter = (end_counter.QuadPart - start_counter.QuadPart);
          delta_time = static_cast<r64>(elapsed_counter) / static_cast<r64>(cpu_frequency.QuadPart);
          start_counter = end_counter;

          // Clear transient memory at the end of each frame
          ZeroMemory(memory.trans_mem, memory.trans_mem_size);
        }
        renderer_shutdown();

        LOG(L_DBG, "Freeing all memory...");
        VirtualFree(g_backbuffer.mem, 0, MEM_RELEASE);
        VirtualFree(memory.persist_mem, 0, MEM_RELEASE);
        VirtualFree(memory.trans_mem, 0, MEM_RELEASE);
        PostQuitMessage(0);
        LOG(L_DBG, "Success, exiting...");
      }
    } else {
      LOG(L_ERR, "Window not created properly, exiting...");
    }
  } else {
    LOG(L_ERR, "Couldn't register window, exiting...");
  }
}
