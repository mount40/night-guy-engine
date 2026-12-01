#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <GL/gl.h>
#include <GL/glx.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include "defines.h"
#include "stitcher.h"
#include "logging.hpp"

struct X11WindowDimension {
  int width;
  int height;
};

static bool g_running;
static OffscreenBuffer g_backbuffer;

Display* display = nullptr;
Window window;
GLXContext gl_context;

// Function pointer for glXCreateContextAttribsARB
typedef GLXContext (*GLXCREATECONTEXTATTRIBSARBPROC)(Display*, GLXFBConfig, GLXContext, Bool, const int*);

static void initialize_x11(const char* title, int width, int height) {
  display = XOpenDisplay(nullptr);
  if (!display) {
    LOG(L_ERR, "Failed to open X display");
    exit(EXIT_FAILURE);
  }

  int screen = DefaultScreen(display);
  Window root = RootWindow(display, screen);

  static int visual_attribs[] = {
    GLX_RENDER_TYPE, GLX_RGBA_BIT,
    GLX_DRAWABLE_TYPE, GLX_WINDOW_BIT,
    GLX_DOUBLEBUFFER, True,
    GLX_RED_SIZE, 8,
    GLX_GREEN_SIZE, 8,
    GLX_BLUE_SIZE, 8,
    GLX_DEPTH_SIZE, 24,
    None
  };

  int fb_count;
  GLXFBConfig* fb_configs = glXChooseFBConfig(display, screen, visual_attribs, &fb_count);
  if (!fb_configs || fb_count == 0) {
    LOG(L_ERR, "Failed to retrieve framebuffer configs");
    exit(EXIT_FAILURE);
  }

  XVisualInfo* vi = glXGetVisualFromFBConfig(display, fb_configs[0]);
  if (!vi) {
    LOG(L_ERR, "No appropriate visual found");
    exit(EXIT_FAILURE);
  }

  Colormap colormap = XCreateColormap(display, root, vi->visual, AllocNone);

  XSetWindowAttributes swa;
  swa.colormap = colormap;
  swa.event_mask = ExposureMask | KeyPressMask | KeyReleaseMask | StructureNotifyMask;

  window = XCreateWindow(display, root, 0, 0, width, height, 0, vi->depth, InputOutput, vi->visual,
                         CWColormap | CWEventMask, &swa);
  XStoreName(display, window, title);
  XMapWindow(display, window);

  // Load glXCreateContextAttribsARB
  GLXCREATECONTEXTATTRIBSARBPROC glXCreateContextAttribsARB =
      (GLXCREATECONTEXTATTRIBSARBPROC)glXGetProcAddressARB((const GLubyte*)"glXCreateContextAttribsARB");

  if (!glXCreateContextAttribsARB) {
    LOG(L_ERR, "glXCreateContextAttribsARB not available");
    exit(EXIT_FAILURE);
  }

  // Create OpenGL context
  static int context_attribs[] = {
    GLX_CONTEXT_MAJOR_VERSION_ARB, 4,
    GLX_CONTEXT_MINOR_VERSION_ARB, 5,
    GLX_CONTEXT_PROFILE_MASK_ARB, GLX_CONTEXT_CORE_PROFILE_BIT_ARB,
    0
  };

  gl_context = glXCreateContextAttribsARB(display, fb_configs[0], nullptr, True, context_attribs);
  if (!gl_context) {
    LOG(L_ERR, "Failed to create modern OpenGL context");
    exit(EXIT_FAILURE);
  }

  glXMakeCurrent(display, window, gl_context);
  LOG(L_DBG, "OpenGL context created successfully");

  const char* gl_version = (const char*)glGetString(GL_VERSION);
  const char* gl_renderer = (const char*)glGetString(GL_RENDERER);
  const char* glsl_version = (const char*)glGetString(GL_SHADING_LANGUAGE_VERSION);

  if (!gl_version || !gl_renderer || !glsl_version) {
      LOG(L_ERR, "Failed to retrieve OpenGL version or renderer. Context may not be valid.");
  } else {
      LOG(L_DBG, "OpenGL Version: %s", gl_version);
      LOG(L_DBG, "Renderer: %s", gl_renderer);
      LOG(L_DBG, "GLSL Version: %s", glsl_version);
  }


  XFree(vi);
  XFree(fb_configs);
}

static X11WindowDimension get_window_dimension() {
  XWindowAttributes gwa;
  XGetWindowAttributes(display, window, &gwa);
  return {gwa.width, gwa.height};
}

static double get_time_in_seconds() {
  struct timeval time_now{};
  gettimeofday(&time_now, nullptr);
  return time_now.tv_sec + (time_now.tv_usec / 1.0e6);
}

static void resize_backbuffer(OffscreenBuffer* buffer, int width, int height) {
  if (buffer->mem != nullptr) {
    LOG(L_DBG, "Calling free() in resize_backbuffer");
    free(buffer->mem);
  }

  buffer->width = width;
  buffer->height = height;

  int bytes_per_pixel = 4;
  int bitmap_size = width * height * bytes_per_pixel;
  buffer->mem = malloc(bitmap_size);
  buffer->pitch = width * bytes_per_pixel;
}

static void display_buffer_in_window() {
  if (!g_backbuffer.mem) return;

  glDrawPixels(
      g_backbuffer.width,
      g_backbuffer.height,
      GL_RGBA,
      GL_UNSIGNED_BYTE,
      g_backbuffer.mem);
  glXSwapBuffers(display, window);
}

static void cleanup_x11() {
  glXMakeCurrent(display, None, nullptr);
  glXDestroyContext(display, gl_context);
  XDestroyWindow(display, window);
  XCloseDisplay(display);
}

void main_loop() {
  LOG(L_INFO, "Entering main loop.");

  // Allocate game memory
  GameMemory memory;
  memory.persist_mem_size = MB(64);
  void* start_persist_mem = malloc(memory.persist_mem_size);
  memory.persist_mem = start_persist_mem;
  memory.trans_mem_size = MB(64);
  void* start_trans_mem = malloc(memory.trans_mem_size);
  memory.trans_mem = start_trans_mem;
  memory.is_init = true;

  if (memory.persist_mem == nullptr || memory.trans_mem == nullptr) {
    LOG(L_ERR, "Failed to allocate game memory. Exiting main loop.");
    return;
  }

  LOG(L_DBG, "Game memory allocated. Persistent: %llu MB, Transient: %llu MB.",
      memory.persist_mem_size / MB(1), memory.trans_mem_size / MB(1));

  double last_time = get_time_in_seconds();
  g_running = true;

  while (g_running) {
    // Process X11 events
    while (XPending(display)) {
      XEvent event;
      XNextEvent(display, &event);

      switch (event.type) {
        case Expose:
          display_buffer_in_window();
          break;

        case ConfigureNotify: {
          X11WindowDimension dim = get_window_dimension();
          resize_backbuffer(&g_backbuffer, dim.width, dim.height);
          LOG(L_DBG, "Window resized to %dx%d.", dim.width, dim.height);
        } break;

        case KeyPress: {
          KeySym key = XLookupKeysym(&event.xkey, 0);
          if (key == XK_Escape) {
            LOG(L_INFO, "Escape key pressed, exiting.");
            g_running = false;
          }
        } break;

        default:
          break;
      }
    }

    // Calculate delta time
    double current_time = get_time_in_seconds();
    double delta_time = current_time - last_time;
    last_time = current_time;

    // Game update and rendering
    game_update_render(&memory, &g_backbuffer, delta_time);
    display_buffer_in_window();
  }

  free(start_trans_mem);
  free(start_persist_mem);
  LOG(L_DBG, "Game memory freed.");
  LOG(L_INFO, "Exiting main loop.");
}

int main(int argc, char** argv) {
  LOG(L_INFO, "Initializing application...");

  initialize_x11("Sleeve", WIN_WIDTH, WIN_HEIGHT);
  resize_backbuffer(&g_backbuffer, WIN_WIDTH, WIN_HEIGHT);
  LOG(L_DBG, "Backbuffer initialized to %dx%d", WIN_WIDTH, WIN_HEIGHT);

  main_loop();

  cleanup_x11();
  LOG(L_INFO, "Application terminated successfully.");

  return EXIT_SUCCESS;
}
