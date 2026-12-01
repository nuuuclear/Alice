/* alice.h - a small library for your input and graphical needs

In exactly ONE source file:
    #define ALICE_IMPLEMENTATION
    #include "alice.h"

Backends (automatically selected for you):
    Windows (Win32/GDI)
        link -luser32 -lgdi32 -lshell32 -limm32
    Linux (BSD X11)
        link -lX11
    WebAssembly (Emscripten)
        selected automatically when compiling with emcc

        would be built with:
        emcc example.c -I. -o index.html -sASYNCIFY -O2

        add -sALLOW_MEMORY_GROWTH (recommended)
        add -sASSERTIONS to debug

    anything else (SDL2)
        #define ALICE_USE_SDL2

        link SDL2
        
        This is here to support whatever sdl2 supports (mostly...)
        Use this for Mac and Wayland
    headless
        #define ALICE_NO_BACKEND

        Has no window, you can still draw on surfaces and inject inputs
        Usefull for testing. also this is good for implementing custom backends

Optional macros (before the implementation include):
    ALICE_STATIC
        make all functions static
    ALICE_MALLOC/CALLOC/FREE
        override the allocator
    ALICE_X11_SHM
        For X11, send frames through shared memory (MIT-SHM) instead of the X socket
        This should perform faster!. with automatic fallback for remote displays

        link -lXext
    ALICE_WAIT_SPIN_NS
        alice_wait_until() sleeps for most of the wait and busy waits
        for the last stretch to wake up on time.
        length in nanoseconds (default 2000000 or 2ms, 0 on Emscripten)
    ALICE_EMSCRIPTEN_CANVAS (Emscripten)
        CSS selector of the canvas drawn to (default is "#canvas")
    ALICE_EMSCRIPTEN_NO_ASYNC (Emscripten)
        disable ASYNCIFY/JSPI
*/

#if defined(ALICE_IMPLEMENTATION) && defined(__STRICT_ANSI__) \
    && !defined(_WIN32) && !defined(__APPLE__) \
    && !defined(_POSIX_C_SOURCE) && !defined(_GNU_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#ifndef ALICE_H
#define ALICE_H

#define ALICE_HAS_TEXT_INPUT 1
#define ALICE_HAS_CLIPBOARD 1
#define ALICE_HAS_FILE_DIALOG 1

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifndef ALICE_API
    #ifdef ALICE_STATIC
        #define ALICE_API static
    #else
        #define ALICE_API extern
    #endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

////////////////////////////////////////////////////////////
//   Types   ///////////////////////////////////////
////////////////////////////////////////////

typedef struct alice_window alice_window;

typedef struct alice_config {
    const char *title;      // a window title in UTF-8
    int width;              // framebuffer width in pixels
    int height;             // framebuffer height in pixels
    int scale;              // initial window size multiplier (of the framebuffer's size)
    bool resizable;
    bool stretch;           // fill the whole window with a non-integer stretch
    bool fit_window;        // keep the framebuffer sized to the window (window size / scale)
    bool fullscreen;        // start in fullscreen
    bool text_input;        // start with IME text input
} alice_config;

typedef struct alice_surface {
    uint32_t *pixels;       // 0xAARRGGBB, row[y] major, starts in top row
    int width;
    int height;
    int pitch;              // bytes per row
    bool window_owned;
    alice_window *owner;
} alice_surface;

typedef alice_surface alice_framebuffer;

enum {
    ALICE_KEY_UNKNOWN = 0,
    // 1 to 255 are printable keys with ASCII values (uppercase letters)
    ALICE_KEY_ESCAPE = 256,
    ALICE_KEY_ENTER,
    ALICE_KEY_TAB,
    ALICE_KEY_BACKSPACE,
    ALICE_KEY_INSERT,
    ALICE_KEY_DELETE,
    ALICE_KEY_RIGHT,
    ALICE_KEY_LEFT,
    ALICE_KEY_DOWN,
    ALICE_KEY_UP,
    ALICE_KEY_PAGE_UP,
    ALICE_KEY_PAGE_DOWN,
    ALICE_KEY_HOME,
    ALICE_KEY_END,
    ALICE_KEY_CAPS_LOCK,
    ALICE_KEY_SCROLL_LOCK,
    ALICE_KEY_NUM_LOCK,
    ALICE_KEY_PRINT_SCREEN,
    ALICE_KEY_PAUSE,
    ALICE_KEY_F1,
    ALICE_KEY_F2,
    ALICE_KEY_F3,
    ALICE_KEY_F4,
    ALICE_KEY_F5,
    ALICE_KEY_F6,
    ALICE_KEY_F7,
    ALICE_KEY_F8,
    ALICE_KEY_F9,
    ALICE_KEY_F10,
    ALICE_KEY_F11,
    ALICE_KEY_F12,
    ALICE_KEY_LEFT_SHIFT,
    ALICE_KEY_RIGHT_SHIFT,
    ALICE_KEY_LEFT_CTRL,
    ALICE_KEY_RIGHT_CTRL,
    ALICE_KEY_LEFT_ALT,
    ALICE_KEY_RIGHT_ALT,
    ALICE_KEY_LEFT_SUPER,
    ALICE_KEY_RIGHT_SUPER,
    ALICE_KEY_COUNT = 512
};

enum {
    ALICE_MOUSE_LEFT = 1,
    ALICE_MOUSE_MIDDLE,
    ALICE_MOUSE_RIGHT,
    ALICE_MOUSE_X1,
    ALICE_MOUSE_X2,
    ALICE_MOUSE_BUTTON_COUNT = 8
};

typedef enum alice_event_type {
    ALICE_EVENT_NONE = 0,
    ALICE_EVENT_QUIT,
    ALICE_EVENT_RESIZE,
    ALICE_EVENT_KEY_DOWN,
    ALICE_EVENT_KEY_UP,
    ALICE_EVENT_MOUSE_MOVE,
    ALICE_EVENT_MOUSE_DOWN,
    ALICE_EVENT_MOUSE_UP,
    ALICE_EVENT_MOUSE_WHEEL,
    ALICE_EVENT_DROP_FILE,
    ALICE_EVENT_TEXT,
    ALICE_EVENT_IME_COMPOSITION
} alice_event_type;

typedef struct alice_event {
    alice_event_type type;
    int key;
    int x;
    int y;
    int button;
    int wheel;
    bool repeat;
    int width;
    int height;
    const char *path; // UTF-8 path string, dnd dropped file
    uint32_t codepoint;
    const char *text;
    int cursor;
    int select_start;
    int select_length;
} alice_event;

typedef enum alice_cursor {
    ALICE_CURSOR_ARROW = 0,
    ALICE_CURSOR_IBEAM,
    ALICE_CURSOR_CROSSHAIR,
    ALICE_CURSOR_HAND,
    ALICE_CURSOR_WAIT,
    ALICE_CURSOR_MOVE,
    ALICE_CURSOR_COUNT
} alice_cursor;


//// window

// create and show a window. returns NULL upon failure
ALICE_API alice_window *alice_create(const alice_config *config);
ALICE_API void alice_destroy(alice_window *window);

// change the window title (UTF-8)
ALICE_API bool alice_set_title(alice_window *window, const char *title);
ALICE_API bool alice_set_fullscreen(alice_window *window, bool fullscreen);
ALICE_API bool alice_is_fullscreen(const alice_window *window);

//// cursor

// hide or show the mouse cursor while it is over the window
ALICE_API bool alice_set_cursor_visible(alice_window *window, bool visible);

// pick the shape of the mouse cursor over the window (shown while it is visible)
ALICE_API bool alice_set_cursor(alice_window *window, alice_cursor cursor);
ALICE_API bool alice_set_mouse(alice_window *window, int x, int y);
ALICE_API bool alice_center_mouse(alice_window *window);

//// text input

ALICE_API void alice_start_text_input(alice_window *window);
ALICE_API void alice_stop_text_input(alice_window *window);
ALICE_API bool alice_is_text_input_active(const alice_window *window);
ALICE_API void alice_set_text_input_rect(alice_window *window, int x, int y, int width, int height);

//// clipboard

ALICE_API bool alice_set_clipboard(alice_window *window, const char *text);
ALICE_API const char *alice_get_clipboard(alice_window *window);

//// file dialogs

typedef struct alice_file_filter {
    const char *name;
    const char *extensions;
} alice_file_filter;

typedef struct alice_file_dialog {
    const char *title;
    const char *default_path;
    const alice_file_filter *filters;
    int filter_count;
} alice_file_dialog;

ALICE_API const char *alice_open_file_dialog(alice_window *window, const alice_file_dialog *options);
ALICE_API const char *const *alice_open_files_dialog(alice_window *window, const alice_file_dialog *options, int *count);
ALICE_API const char *alice_save_file_dialog(alice_window *window, const alice_file_dialog *options);
ALICE_API const char *alice_folder_dialog(alice_window *window, const alice_file_dialog *options);

//// event

ALICE_API bool alice_poll_event(alice_window *window, alice_event *event);
ALICE_API void alice_push_event(alice_window *window, const alice_event *event);

ALICE_API bool alice_key_down(const alice_window *window, int key);
ALICE_API bool alice_mouse_down(const alice_window *window, int button);
ALICE_API void alice_get_mouse(const alice_window *window, int *x, int *y);

//// surface

ALICE_API alice_surface *alice_get_surface(alice_window *window);
ALICE_API alice_surface *alice_surface_create(int width, int height);
ALICE_API alice_surface *alice_surface_clone(const alice_surface *surface);
ALICE_API void alice_surface_destroy(alice_surface *surface);
ALICE_API bool alice_surface_resize(alice_surface *surface, int width, int height);
ALICE_API bool alice_surface_resize_stretched(alice_surface *surface, int width, int height);

//// rendering

ALICE_API alice_framebuffer *alice_get_framebuffer(alice_window *window);
ALICE_API void alice_present(alice_window *window);

ALICE_API void alice_clear(alice_surface *surface, uint32_t color);
ALICE_API void alice_draw_point(alice_surface *surface, int x, int y, uint32_t color);
ALICE_API void alice_draw_line_thick(alice_surface *surface, int start_x, int start_y, int end_x, int end_y, int thickness, uint32_t color);
ALICE_API void alice_draw_line(alice_surface *surface, int start_x, int start_y, int end_x, int end_y, uint32_t color);

ALICE_API void alice_draw_rect(alice_surface *surface, int x, int y, int width, int height, uint32_t color);

ALICE_API void alice_draw_rect_outline(alice_surface *surface, int x, int y, int width, int height, uint32_t color);
ALICE_API void alice_draw_circle(alice_surface *surface, int center_x, int center_y, int radius, uint32_t color);
ALICE_API void alice_draw_circle_outline(alice_surface *surface, int center_x, int center_y, int radius, uint32_t color);

// gets the argb value of the pixel at (x, y). this will return 0x00000000 outside of the surface
ALICE_API uint32_t alice_get_pixel(const alice_surface *surface, int x, int y);

// copy an area of pixels onto the framebuffer
ALICE_API void alice_blit(alice_surface *surface, int x, int y, const uint32_t *pixels, int width, int height, int pitch);
ALICE_API void alice_blit_keyed(alice_surface *surface, int x, int y, const uint32_t *pixels, int width, int height, int pitch, uint32_t key);


ALICE_API void alice_draw_surface(alice_surface *target, int x, int y, const alice_surface *source);

ALICE_API void alice_draw_surface_part(
    alice_surface *target, int x, int y,
    const alice_surface *source, int source_x, int source_y, int width, int height
);

ALICE_API void alice_draw_surface_keyed(alice_surface *target, int x, int y, const alice_surface *source, uint32_t key);

ALICE_API void alice_draw_surface_stretched(
    alice_surface *target, int x, int y, int width, int height,
    const alice_surface *source, int source_x, int source_y, int source_width, int source_height
);

// save the framebuffer as BMP a file, returns false upon failure
ALICE_API bool alice_save_bmp(const alice_surface *surface, const char *path);
ALICE_API alice_surface *alice_load_bmp(const char *path);

//// time

// monotonic milliseconds from an arbitrary starting point
ALICE_API uint64_t alice_time(void);

// monotonic nanoseconds from an arbitrary starting point
ALICE_API uint64_t alice_time_ns(void);

ALICE_API void alice_sleep(uint32_t milliseconds);

ALICE_API void alice_wait_until(uint64_t time_ms);
ALICE_API void alice_wait_until_ns(uint64_t time_ns);

ALICE_API bool alice_begin_timer_period(uint32_t milliseconds);
ALICE_API void alice_end_timer_period(void);

typedef struct alice_frame_timer {
    uint64_t next_ns; // when the next frame is due
    uint64_t last_ns; // when alice_frame_wait last returned
    bool started;
} alice_frame_timer;

ALICE_API double alice_frame_wait(alice_frame_timer *timer, double fps);

#ifdef __cplusplus
}
#endif

#endif /* ALICE_H */

#if defined(ALICE_IMPLEMENTATION) && !defined(ALICE_IMPLEMENTATION_ONCE)
#define ALICE_IMPLEMENTATION_ONCE

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <limits.h>
#include <locale.h>
#include <wchar.h>

#if !defined(_WIN32) && !defined(CLOCK_MONOTONIC)
    #error "alice.h needs POSIX timers: \
        compile with -D_POSIX_C_SOURCE=200809L (or drop -std=c99 strict mode), \
        or include alice.h before other headers."
#endif

#ifndef ALICE_MALLOC
    #define ALICE_MALLOC(size)          malloc(size)
    #define ALICE_CALLOC(count, size)   calloc((count), (size))
    #define ALICE_FREE(ptr)             free(ptr)
#endif

#ifndef ALICE_WAIT_SPIN_NS
    #if defined(__EMSCRIPTEN__) && !defined(ALICE_NO_BACKEND) && !defined(ALICE_USE_SDL2)
        #define ALICE_WAIT_SPIN_NS 0u
    #else
        #define ALICE_WAIT_SPIN_NS 2000000u
    #endif
#endif

#if defined(__GNUC__)
    #define ALICE_UNUSED __attribute__((unused))
#else
    #define ALICE_UNUSED
#endif

#if defined(_MSC_VER)
    #define ALICE_THREAD_LOCAL __declspec(thread)
#else
    #define ALICE_THREAD_LOCAL __thread
#endif

// backend selector
#if defined(ALICE_NO_BACKEND)
    #define ALICE_BACKEND_NONE
#elif defined(ALICE_USE_SDL2)
    #define ALICE_BACKEND_SDL2
#elif defined(__EMSCRIPTEN__)
    #define ALICE_BACKEND_EMSCRIPTEN
#elif defined(_WIN32)
    #define ALICE_BACKEND_WIN32
#elif defined(__APPLE__)
    #error "alice.h has no native macOS backend. #define ALICE_USE_SDL2 (and link SDL2) or ALICE_NO_BACKEND."
#elif defined(__unix__) || defined(__linux__)
    #define ALICE_BACKEND_X11
#else
    #error "alice.h: unsupported platform. #define ALICE_USE_SDL2 or ALICE_NO_BACKEND."
#endif

#if defined(ALICE_BACKEND_EMSCRIPTEN) && !defined(ALICE_EMSCRIPTEN_NO_ASYNC)
    #define ALICE_WEB_ASYNC
#endif

#if defined(ALICE_BACKEND_EMSCRIPTEN) && !defined(ALICE_EMSCRIPTEN_CANVAS)
    #define ALICE_EMSCRIPTEN_CANVAS "#canvas"
#endif

// clock and sleep functions need this on windows with any backend
#if defined(_WIN32) && !defined(ALICE_BACKEND_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #if defined(ALICE_BACKEND_SDL2)
        #include <commdlg.h>
        #include <shlobj.h>
    #endif
#endif

#if defined(ALICE_BACKEND_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #include <shellapi.h>
    #include <commdlg.h>
    #include <shlobj.h>
    #include <imm.h>
    #if defined(_MSC_VER)
        #pragma comment(lib, "imm32.lib")
    #endif
    #ifndef VK_PROCESSKEY
        #define VK_PROCESSKEY 0xE5
    #endif
#elif defined(ALICE_BACKEND_X11)
    #include <X11/Xlib.h>
    #include <X11/XKBlib.h>
    #include <X11/Xutil.h>
    #include <X11/Xatom.h>
    #include <X11/cursorfont.h>
    #include <X11/keysym.h>
    #if defined(ALICE_X11_SHM)
        #include <X11/extensions/XShm.h>
        #include <sys/ipc.h>
        #include <sys/shm.h>
    #endif
#elif defined(ALICE_BACKEND_EMSCRIPTEN)
    #include <emscripten.h>
#elif defined(ALICE_BACKEND_SDL2)
    #if defined(__has_include)
        #if __has_include(<SDL2/SDL.h>)
            #include <SDL2/SDL.h>
        #else
            #include <SDL.h>
        #endif
    #else
        #include <SDL.h>
    #endif
#endif

#if !defined(_WIN32) && (defined(ALICE_BACKEND_X11) || defined(ALICE_BACKEND_SDL2))
    #include <unistd.h>
    #include <fcntl.h>
    #include <signal.h>
    #include <sys/select.h>
    #include <sys/wait.h>
#endif
#if !defined(_WIN32)
    #include <sys/stat.h>
#endif

// generic window state

#define ALICE_EVENT_QUEUE_SIZE 512u
#define ALICE_MAX_WINDOW_SIDE  32767

#if defined(ALICE_BACKEND_X11)
struct alice_x_preedit_char { uint32_t codepoint; bool target; };
#endif

struct alice_window {
    int             scale;
    bool            resizable;
    bool            stretch;
    bool            fit_window;
    bool            fullscreen;
    bool            cursor_hidden;
    int             cursor_shape;

    alice_surface   surface;

    int             client_width;
    int             client_height;

    int             view_x, view_y;
    int             view_w, view_h;

    bool            keys[ALICE_KEY_COUNT];
    bool            mouse_buttons[ALICE_MOUSE_BUTTON_COUNT];
    int             mouse_x;
    int             mouse_y;

    alice_event     events[ALICE_EVENT_QUEUE_SIZE];
    unsigned        event_head, event_count;
    bool            quit_queued;
    char           *polled_string;

    bool            text_input;
    bool            ime_composing;
    int             text_rect_x, text_rect_y, text_rect_w, text_rect_h;

    char           *clipboard_text;
    char           *clipboard_read;

    char          **dialog_paths;
    int             dialog_count;

    void           *gpu_state;
    bool          (*gpu_present)(alice_window *window);
    void          (*gpu_destroy)(alice_window *window);

    // backend specific
#if defined(ALICE_BACKEND_WIN32)
    HWND            hwnd;
    HDC             dc;
    HDC             mem_dc; // staging bitmap
    HBITMAP         dib;
    HGDIOBJ         old_bitmap;
    uint32_t       *dib_pixels;
    int             dib_width, dib_height;
    int            *column_map;
    int             map_source_width; // surface width column_map was built for
    bool            borders_dirty;
    int             wheel_remainder;
    LONG_PTR        saved_style;
    WINDOWPLACEMENT saved_placement;
    HIMC            default_imc;
    wchar_t         high_surrogate;
#elif defined(ALICE_BACKEND_X11)
    Display        *display;
    int             screen;
    Window          window;
    GC              gc;
    Atom            wm_protocols, wm_delete;
    bool            detectable_repeat;

    Atom            xdnd_aware, xdnd_enter, xdnd_position, xdnd_status, xdnd_leave;
    Atom            xdnd_drop, xdnd_finished, xdnd_selection, xdnd_type_list;
    Atom            xdnd_action_copy, uri_list, drop_property;
    Window          xdnd_source;
    int             xdnd_version;
    bool            xdnd_accept;
    int             xdnd_x, xdnd_y;

    XImage         *image;
    char           *image_data; // allocated pixels (NULL for shared memory)
    int             image_width, image_height;
    int            *column_map;
    bool            fast_format;
    unsigned long   channel_mask[3];
    int             channel_shift[3];

    Atom            net_wm_state, net_wm_fullscreen, net_wm_name, net_wm_icon_name, utf8_string;
    Atom            clipboard_atom, clipboard_targets, clipboard_text_atom, clipboard_incr, clipboard_property;
    int             windowed_width, windowed_height;
    Cursor          cursors[ALICE_CURSOR_COUNT];
    Cursor          blank_cursor;

    long            event_mask;
    bool            has_focus;
    XIM             im;
    XIC             ic;
    XIMCallback     im_destroy_cb;
    XIMCallback     ic_callbacks[5];
    struct alice_x_preedit_char *preedit;
    int             preedit_length, preedit_capacity, preedit_caret;
#if defined(ALICE_X11_SHM)
    XShmSegmentInfo shm;
    bool            use_shm;
    bool            shm_pending;
#endif
#elif defined(ALICE_BACKEND_EMSCRIPTEN)
    bool            web_open;
#elif defined(ALICE_BACKEND_SDL2)
    SDL_Window     *window;
    SDL_Renderer   *renderer;
    SDL_Texture    *texture;
    uint32_t        window_id;
    bool            video_initialised;
    SDL_Cursor     *cursors[ALICE_CURSOR_COUNT];
#endif
};

static bool alice_backend_create(alice_window *window, const alice_config *config);
static void alice_backend_destroy(alice_window *window);
static void alice_backend_pump(alice_window *window);
static void alice_backend_present(alice_window *window);
static bool alice_backend_resize(alice_window *window);

static bool alice_backend_set_title(alice_window *window, const char *title);
static bool alice_backend_set_fullscreen(alice_window *window, bool fullscreen);

static bool alice_backend_apply_cursor(alice_window *window);
static bool alice_backend_warp_mouse(alice_window *window, int pixel_x, int pixel_y);

static void alice_backend_text_input(alice_window *window, bool active);
static void alice_backend_text_rect(alice_window *window);

static bool alice_backend_clipboard_set(alice_window *window, const char *text);
static char *alice_backend_clipboard_get(alice_window *window);

typedef enum alice_dialog_kind {
    ALICE_DIALOG_OPEN,
    ALICE_DIALOG_SAVE,
    ALICE_DIALOG_FOLDER
} alice_dialog_kind;

static int alice_backend_file_dialog(
    alice_window *window, alice_dialog_kind kind, bool multiple,
    const alice_file_dialog *options, char ***paths
);

static void alice_update_viewport(alice_window *window);

static char *alice_copy_string(const char *text) {
    size_t length = strlen(text);
    char *copy = (char *)ALICE_MALLOC(length + 1u);
    if (copy)
        memcpy(copy, text, length + 1u);
    return copy;
}

static const char *alice_event_owned_string(const alice_event *event) {
    if (event->type == ALICE_EVENT_DROP_FILE)
        return event->path;
    if (event->type == ALICE_EVENT_IME_COMPOSITION)
        return event->text;
    return NULL;
}

static void alice_event_free_owned(alice_event *event) {
    const char *owned = alice_event_owned_string(event);
    if (owned) {
        ALICE_FREE((void *)owned);
        if (event->type == ALICE_EVENT_DROP_FILE)
            event->path = NULL;
        else
            event->text = NULL;
    }
}

static bool alice_queue_push(alice_window *window, const alice_event *event) {
    unsigned last
    =   (window->event_head + window->event_count + ALICE_EVENT_QUEUE_SIZE - 1u)
    %   ALICE_EVENT_QUEUE_SIZE;

    if (event->type == ALICE_EVENT_MOUSE_MOVE && window->event_count > 0
    &&  window->events[last].type == ALICE_EVENT_MOUSE_MOVE
    ) {
        window->events[last] = *event;
        return true;
    }

    if (event->type == ALICE_EVENT_IME_COMPOSITION && window->event_count > 0
    &&  window->events[last].type == ALICE_EVENT_IME_COMPOSITION
    ) {
        alice_event_free_owned(&window->events[last]);
        window->events[last] = *event;
        return true;
    }

    if (window->event_count >= ALICE_EVENT_QUEUE_SIZE) {
        if (event->type == ALICE_EVENT_QUIT) {
            alice_event_free_owned(&window->events[last]);
            window->events[last] = *event;
        }
        return false;
    }
    window->events[(window->event_head + window->event_count) % ALICE_EVENT_QUEUE_SIZE] = *event;
    window->event_count++;
    return true;
}

static bool alice_input_codepoint_ok(uint32_t codepoint) {
    return codepoint >= 0x20u && codepoint <= 0x10FFFFu
        && codepoint != 0x7Fu
        && !(codepoint >= 0x80u && codepoint <= 0x9Fu)
        && !(codepoint >= 0xD800u && codepoint <= 0xDFFFu);
}

void alice_push_event(alice_window *window, const alice_event *event) {
    if (!window || !event || event->type == ALICE_EVENT_NONE)
        return;

    switch (event->type) {
    case ALICE_EVENT_KEY_DOWN:
    case ALICE_EVENT_KEY_UP:
        if (event->key > 0 && event->key < ALICE_KEY_COUNT)
            window->keys[event->key] = (event->type == ALICE_EVENT_KEY_DOWN);
        break;

    case ALICE_EVENT_MOUSE_MOVE:
        window->mouse_x = event->x;
        window->mouse_y = event->y;
        break;

    case ALICE_EVENT_MOUSE_DOWN:
    case ALICE_EVENT_MOUSE_UP:
        if (event->button > 0 && event->button < ALICE_MOUSE_BUTTON_COUNT) {
            window->mouse_buttons[event->button] = (event->type == ALICE_EVENT_MOUSE_DOWN);
        }
        window->mouse_x = event->x;
        window->mouse_y = event->y;
        break;

    case ALICE_EVENT_RESIZE:
        if (event->width <= 0 || event->height <= 0)
            return;
        if (event->width == window->client_width && event->height == window->client_height)
            return;
        
        window->client_width  = event->width;
        window->client_height = event->height;
        if (window->fit_window) {
            int fit_w = event->width  / window->scale;
            int fit_h = event->height / window->scale;
            alice_surface_resize(&window->surface, fit_w < 1 ? 1 : fit_w, fit_h < 1 ? 1 : fit_h);
        }
        alice_update_viewport(window);
        break;

    case ALICE_EVENT_QUIT:
        if (window->quit_queued)
            return;
        window->quit_queued = true;
        break;

    case ALICE_EVENT_DROP_FILE: {
        alice_event owned;
        if (!event->path)
            return;
        owned = *event;
        owned.path = alice_copy_string(event->path);
        if (!owned.path)
            return;
        if (!alice_queue_push(window, &owned))
            ALICE_FREE((void *)owned.path);
        return;
    }

    case ALICE_EVENT_TEXT:
        if (!alice_input_codepoint_ok(event->codepoint))
            return;
        break;

    case ALICE_EVENT_IME_COMPOSITION: {
        alice_event owned = *event;
        int length;

        owned.text = alice_copy_string(event->text ? event->text : "");
        if (!owned.text)
            return;
        length = (int)strlen(owned.text);

        if (owned.cursor < 0)
            owned.cursor = 0;
        if (owned.cursor > length)
            owned.cursor = length;
        if (owned.select_start < 0)
            owned.select_start = 0;
        if (owned.select_start > length)
            owned.select_start = length;
        if (owned.select_length < 0)
            owned.select_length = 0;
        if (owned.select_length > length - owned.select_start)
            owned.select_length = length - owned.select_start;
        
        window->ime_composing = length > 0;
        if (!alice_queue_push(window, &owned))
            ALICE_FREE((void *)owned.text);
        
        return;
    }

    default:
        break;
    }
    alice_queue_push(window, event);
}

bool alice_poll_event(alice_window *window, alice_event *event) {
    if (!window || !event)
        return false;

    ALICE_FREE(window->polled_string);
    window->polled_string = NULL;

    if (window->event_count == 0)
        alice_backend_pump(window);
    if (window->event_count == 0)
        return false;

    *event = window->events[window->event_head];
    window->event_head = (window->event_head + 1u) % ALICE_EVENT_QUEUE_SIZE;
    window->event_count--;
    
    if (event->type == ALICE_EVENT_QUIT)
        window->quit_queued = false;
    else
        window->polled_string = (char *)alice_event_owned_string(event);

    return true;
}

static void alice_update_viewport(alice_window *window) {
    int kx = window->client_width  / window->surface.width;
    int ky = window->client_height / window->surface.height;
    int scale_factor  = kx < ky ? kx : ky;

    if (window->stretch || scale_factor < 1) {
        window->view_x = 0;
        window->view_y = 0;
        window->view_w = window->client_width;
        window->view_h = window->client_height;
    } else {
        window->view_w = window->surface.width  * scale_factor;
        window->view_h = window->surface.height * scale_factor;
        window->view_x = (window->client_width  - window->view_w) / 2;
        window->view_y = (window->client_height - window->view_h) / 2;
    }
}

// convert a window pixel coordinate to framebuffer coordinate
static ALICE_UNUSED int alice_to_framebuffer(int value, int framebuffer_size, int client_size) {
    int64_t value_count, quotient;

    if (client_size <= 0)
        return 0;

    value_count = (int64_t)value * framebuffer_size;
    quotient = value_count / client_size;
    if (value_count % client_size < 0)
        --quotient;
    return (int)quotient;
}

static ALICE_UNUSED int alice_map_x(const alice_window *window, int pixel_x) {
    return alice_to_framebuffer(pixel_x - window->view_x, window->surface.width, window->view_w);
}

static ALICE_UNUSED int alice_map_y(const alice_window *window, int pixel_y) {
    return alice_to_framebuffer(pixel_y - window->view_y, window->surface.height, window->view_h);
}

static ALICE_UNUSED void alice_fill_scaled(
    const alice_window *window, void *image, size_t pitch,
    int image_width, int image_height, const int *column_map
) {
    int fwidth  = window->surface.width;
    int fheight = window->surface.height;

    int scale_factor = (
        image_width % fwidth == 0
    &&  image_height % fheight == 0
    &&  image_width / fwidth == image_height / fheight
    ) ? image_width / fwidth : 0;

    int y, previous_row = -1;
    const uint32_t *previous_dst = NULL;

    for (y = 0; y < image_height; ++y) {
        int source_y = alice_to_framebuffer(y, fheight, image_height);
        const uint32_t *source_pixels = window->surface.pixels + (size_t)source_y * (size_t)fwidth;
        uint32_t *destination_pixels = (uint32_t *)((char *)image + (size_t)y * pitch);
        int x;

        if (source_y == previous_row) {
            memcpy(destination_pixels, previous_dst, (size_t)image_width * sizeof(uint32_t));
        } else if (scale_factor == 1) {
            memcpy(destination_pixels, source_pixels, (size_t)image_width * sizeof(uint32_t));
        } else if (scale_factor == 2) {
            for (x = 0; x < fwidth; ++x) {
                destination_pixels[2 * x]     = source_pixels[x];
                destination_pixels[2 * x + 1] = source_pixels[x];
            }
        } else if (scale_factor > 2) {
            uint32_t *out = destination_pixels;
            for (x = 0; x < fwidth; ++x) {
                uint32_t pixel_pointer = source_pixels[x];
                int inner_index;
                for (inner_index = 0; inner_index < scale_factor; ++inner_index) {
                    *out++ = pixel_pointer;
                }
            }
        } else {
            for (x = 0; x < image_width; ++x) {
                destination_pixels[x] = source_pixels[column_map[x]];
            }
        }
        previous_dst = destination_pixels;
        previous_row = source_y;
    }
}

static ALICE_UNUSED alice_event alice_make_event(alice_event_type type) {
    alice_event event;
    memset(&event, 0, sizeof(event));
    event.type = type;
    return event;
}

static ALICE_UNUSED void alice_emit_key(alice_window *window, int key, bool down, bool repeat) {
    alice_event event;
    if (!down && window->text_input && key > 0 && key < ALICE_KEY_COUNT && !window->keys[key])
        return;
    event = alice_make_event(down ? ALICE_EVENT_KEY_DOWN : ALICE_EVENT_KEY_UP);
    event.key = key;
    event.repeat = down && repeat;
    alice_push_event(window, &event);
}

static ALICE_UNUSED size_t alice_u8_next(const unsigned char *p, size_t avail, uint32_t *out) {
    unsigned lead = p[0];
    uint32_t codepoint;
    size_t need, index;

    if (lead < 0x80u) {
        *out = lead;
        return 1;
    }

    if (lead >= 0xC2u && lead <= 0xDFu) {
        need = 1;
        codepoint = lead & 0x1Fu;
    }
    else if (lead >= 0xE0u && lead <= 0xEFu) {
        need = 2;
        codepoint = lead & 0x0Fu;
    }
    else if (lead >= 0xF0u && lead <= 0xF4u) {
        need = 3;
        codepoint = lead & 0x07u;
    }
    else goto invalid;

    for (index = 1; index <= need; ++index) {
        if (index >= avail || (p[index] & 0xC0u) != 0x80u) {
            goto invalid;
        }

        codepoint = (codepoint << 6) | (p[index] & 0x3Fu);
    }
    if ((need == 2 && codepoint < 0x800u)
    ||  (need == 3 && (codepoint < 0x10000u || codepoint > 0x10FFFFu))
    ||  (codepoint >= 0xD800u && codepoint <= 0xDFFFu)
    ) goto invalid;

    *out = codepoint;
    return need + 1;
invalid:
    *out = 0xFFFDu;
    return 1;
}

static ALICE_UNUSED int alice_u8_encode(uint32_t codepoint, char *out) {
    if (codepoint > 0x10FFFFu || (codepoint >= 0xD800u && codepoint <= 0xDFFFu))
        return 0;
    if (codepoint < 0x80u) {
        out[0] = (char)codepoint;
        return 1;
    }
    if (codepoint < 0x800u) {
        out[0] = (char)(0xC0u | (codepoint >> 6));
        out[1] = (char)(0x80u | (codepoint & 0x3Fu));
        return 2;
    }
    if (codepoint < 0x10000u) {
        out[0] = (char)(0xE0u | (codepoint >> 12));
        out[1] = (char)(0x80u | ((codepoint >> 6) & 0x3Fu));
        out[2] = (char)(0x80u | (codepoint & 0x3Fu));
        return 3;
    }
    out[0] = (char)(0xF0u | (codepoint >> 18));
    out[1] = (char)(0x80u | ((codepoint >> 12) & 0x3Fu));
    out[2] = (char)(0x80u | ((codepoint >> 6) & 0x3Fu));
    out[3] = (char)(0x80u | (codepoint & 0x3Fu));
    return 4;
}

static ALICE_UNUSED void alice_emit_text(alice_window *window, uint32_t codepoint) {
    alice_event event;
    if (!window->text_input || !alice_input_codepoint_ok(codepoint))
        return;
    event = alice_make_event(ALICE_EVENT_TEXT);
    event.codepoint = codepoint;
    alice_push_event(window, &event);
}

static ALICE_UNUSED void alice_emit_text_utf8(alice_window *window, const char *text, size_t length) {
    size_t at = 0;
    while (at < length) {
        uint32_t codepoint;
        at += alice_u8_next((const unsigned char *)text + at, length - at, &codepoint);
        alice_emit_text(window, codepoint);
    }
}

static ALICE_UNUSED void alice_emit_ime(
    alice_window *window, const char *text, int cursor, int select_start, int select_length
) {
    alice_event event;
    if (!window->text_input)
        return;
    if ((!text || !text[0]) && !window->ime_composing)
        return; // nothing to clear
    event = alice_make_event(ALICE_EVENT_IME_COMPOSITION);
    event.text = text ? text : "";
    event.cursor = cursor;
    event.select_start = select_start;
    event.select_length = select_length;
    alice_push_event(window, &event);
}

static ALICE_UNUSED void alice_input_rect_pixels(const alice_window *window, int *x, int *y, int *w, int *h) {
    int fw = window->surface.width, fh = window->surface.height;
    *x = window->view_x + (int)((int64_t)window->text_rect_x * window->view_w / fw);
    *y = window->view_y + (int)((int64_t)window->text_rect_y * window->view_h / fh);
    *w = (int)((int64_t)window->text_rect_w * window->view_w / fw);
    *h = (int)((int64_t)window->text_rect_h * window->view_h / fh);
}

static ALICE_UNUSED void alice_emit_mouse_move(alice_window *window, int pixel_x, int pixel_y) {
    alice_event event = alice_make_event(ALICE_EVENT_MOUSE_MOVE);
    event.x = alice_map_x(window, pixel_x);
    event.y = alice_map_y(window, pixel_y);
    alice_push_event(window, &event);
}

static ALICE_UNUSED void alice_emit_button(alice_window *window, int button, bool down, int pixel_x, int pixel_y) {
    alice_event event = alice_make_event(down ? ALICE_EVENT_MOUSE_DOWN : ALICE_EVENT_MOUSE_UP);
    event.button = button;
    event.x = alice_map_x(window, pixel_x);
    event.y = alice_map_y(window, pixel_y);
    alice_push_event(window, &event);
}

static ALICE_UNUSED void alice_emit_wheel(alice_window *window, int delta, int pixel_x, int pixel_y) {
    alice_event event = alice_make_event(ALICE_EVENT_MOUSE_WHEEL);
    event.wheel = delta;
    event.x = alice_map_x(window, pixel_x);
    event.y = alice_map_y(window, pixel_y);
    alice_push_event(window, &event);
}

static ALICE_UNUSED void alice_emit_drop(alice_window *window, const char *path, int pixel_x, int pixel_y) {
    alice_event event = alice_make_event(ALICE_EVENT_DROP_FILE);
    event.path = path;
    event.x = alice_map_x(window, pixel_x);
    event.y = alice_map_y(window, pixel_y);
    alice_push_event(window, &event);
}

static ALICE_UNUSED void alice_emit_resize(alice_window *window, int client_width, int client_height) {
    alice_event event = alice_make_event(ALICE_EVENT_RESIZE);
    event.width = client_width;
    event.height = client_height;
    alice_push_event(window, &event);
}

static ALICE_UNUSED void alice_emit_quit(alice_window *window) {
    alice_event event = alice_make_event(ALICE_EVENT_QUIT);
    alice_push_event(window, &event);
}

static ALICE_UNUSED void alice_release_all(alice_window *window) {
    int index;
    for (index = 1; index < ALICE_KEY_COUNT; ++index) {
        if (window->keys[index]) alice_emit_key(window, index, false, false);
    }
    for (index = 1; index < ALICE_MOUSE_BUTTON_COUNT; ++index) {
        if (window->mouse_buttons[index]) {
            alice_event event = alice_make_event(ALICE_EVENT_MOUSE_UP);
            event.button = index;
            event.x = window->mouse_x;
            event.y = window->mouse_y;
            alice_push_event(window, &event);
        }
    }
}

////////////////////////////////////////////////////////////
//   File dialogs   ////////////////////////////////
////////////////////////////////////////////

typedef struct alice_path_list {
    char **items;
    int count;
    int capacity;
} alice_path_list;

static ALICE_UNUSED bool alice_path_list_push(alice_path_list *list, char *path) {
    if (!path)
        return false;
    if (list->count + 1 >= list->capacity) {
        int capacity = list->capacity ? list->capacity * 2 : 8;
        char **items = (char **)ALICE_CALLOC((size_t)capacity, sizeof(char *));
        if (!items) {
            ALICE_FREE(path);
            return false;
        }
        if (list->count)
            memcpy(items, list->items, (size_t)list->count * sizeof(char *));
        ALICE_FREE(list->items);
        list->items = items;
        list->capacity = capacity;
    }
    list->items[list->count++] = path;
    return true;
}

static void alice_dialog_free_list(char **paths) {
    int index;
    if (!paths)
        return;
    for (index = 0; paths[index]; ++index)
        ALICE_FREE(paths[index]);
    ALICE_FREE(paths);
}

static ALICE_UNUSED int alice_path_list_finish(alice_path_list *list, char ***paths) {
    if (list->count == 0) {
        ALICE_FREE(list->items);
        *paths = NULL;
        return 0;
    }
    *paths = list->items;
    return list->count;
}

static ALICE_UNUSED bool alice_path_is_dir(const char *path) {
#if defined(_WIN32)
    int count = MultiByteToWideChar(CP_UTF8, 0, path, -1, NULL, 0);
    wchar_t *wide;
    DWORD attributes;

    if (count <= 0)
        return false;
    wide = (wchar_t *)ALICE_MALLOC((size_t)count * sizeof(wchar_t));
    if (!wide)
        return false;
    MultiByteToWideChar(CP_UTF8, 0, path, -1, wide, count);
    attributes = GetFileAttributesW(wide);
    ALICE_FREE(wide);
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
#else
    struct stat info;
    return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
#endif
}

static ALICE_UNUSED void alice_split_default_path(const char *path, char **dir, char **name) {
    size_t length, cut;
    bool found = false;

    *dir = NULL;
    *name = NULL;
    if (!path || !path[0])
        return;
    if (alice_path_is_dir(path)) {
        *dir = alice_copy_string(path);
        return;
    }
    length = strlen(path);
    for (cut = length; cut > 0; --cut) {
        char c = path[cut - 1];
        if (c == '/'
#if defined(_WIN32)
        ||  c == '\\'
#endif
        ) {
            found = true;
            break;
        }
    }
    if (!found) {
        *name = alice_copy_string(path);
        return;
    }
    if (cut < length)
        *name = alice_copy_string(path + cut);
    if (cut > 1 && path[cut - 2] != ':')
        cut -= 1;
    *dir = (char *)ALICE_MALLOC(cut + 1u);
    if (*dir) {
        memcpy(*dir, path, cut);
        (*dir)[cut] = 0;
    }
}

static ALICE_UNUSED bool alice_next_extension(const char **cursor, char *out, size_t capacity) {
    const char *c = *cursor;
    size_t length = 0;

    while (*c == ';' || *c == ',' || *c == ' ')
        ++c;
    if (!*c) {
        *cursor = c;
        return false;
    }
    while (*c == '*')
        ++c;
    if (*c == '.')
        ++c;
    while (*c && *c != ';' && *c != ',' && *c != ' ') {
        if (length + 1 < capacity)
            out[length++] = *c;
        ++c;
    }
    if (length == 0)
        out[length++] = '*';
    out[length] = 0;
    *cursor = c;
    return true;
}

#if defined(_WIN32) && (defined(ALICE_BACKEND_WIN32) || defined(ALICE_BACKEND_SDL2))

static wchar_t *alice_win_utf8_to_wide(const char *text, int length) {
    int count = MultiByteToWideChar(CP_UTF8, 0, text, length, NULL, 0);
    wchar_t *wide;

    if (count <= 0)
        return NULL;
    wide = (wchar_t *)ALICE_MALLOC(((size_t)count + 1u) * sizeof(wchar_t));
    if (!wide)
        return NULL;
    if (MultiByteToWideChar(CP_UTF8, 0, text, length, wide, count) <= 0) {
        ALICE_FREE(wide);
        return NULL;
    }
    wide[count] = 0;
    return wide;
}

static char *alice_win_wide_to_utf8(const wchar_t *wide, int units) {
    int size = WideCharToMultiByte(CP_UTF8, 0, wide, units, NULL, 0, NULL, NULL);
    char *utf8;

    if (size <= 0)
        return NULL;
    utf8 = (char *)ALICE_MALLOC((size_t)size + 1u);
    if (!utf8)
        return NULL;
    if (WideCharToMultiByte(CP_UTF8, 0, wide, units, utf8, size, NULL, NULL) <= 0) {
        ALICE_FREE(utf8);
        return NULL;
    }
    utf8[size] = 0;
    return utf8;
}

static wchar_t *alice_win_filter_string(const alice_file_dialog *options, wchar_t default_ext[4]) {
    static const char all_files[] = "All files";
    size_t capacity = sizeof(all_files) + 16u, used = 0;
    char *buffer;
    wchar_t *wide;
    int index;

    for (index = 0; index < options->filter_count && options->filters; ++index) {
        const alice_file_filter *filter = &options->filters[index];

        capacity
        +=  (filter->name ? strlen(filter->name) : 0)
        +   3u
        *   (filter->extensions ? strlen(filter->extensions) : 0)
        +   16u;
    }

    buffer = (char *)ALICE_MALLOC(capacity);
    if (!buffer) return NULL;

    for (index = 0; index < options->filter_count && options->filters; ++index) {
        const alice_file_filter *filter = &options->filters[index];
        const char *extensions = filter->extensions ? filter->extensions : "";
        const char *label = filter->name && filter->name[0] ? filter->name : extensions;
        const char *cursor = extensions;
        char token[64];
        bool first = true;

        memcpy(buffer + used, label, strlen(label));
        used += strlen(label);
        buffer[used++] = 0;

        while (alice_next_extension(&cursor, token, sizeof(token))) {
            size_t length = strlen(token);

            if (!first)
                buffer[used++] = ';';
            if (token[0] == '*' && !token[1]) {
                memcpy(buffer + used, "*.*", 3);
                used += 3;
            } else {
                buffer[used++] = '*';
                buffer[used++] = '.';
                memcpy(buffer + used, token, length);
                used += length;
                if (index == 0 && first && length <= 3 && !default_ext[0]) {
                    size_t k;
                    for (k = 0; k < length; ++k)
                        default_ext[k] = (wchar_t)(unsigned char)token[k];
                    default_ext[length] = 0;
                }
            }
            first = false;
        }
        if (first) {
            memcpy(buffer + used, "*.*", 3);
            used += 3;
        }
        buffer[used++] = 0;
    }

    memcpy(buffer + used, all_files, sizeof(all_files));
    used += sizeof(all_files);
    memcpy(buffer + used, "*.*", 3);
    used += 3;
    buffer[used++] = 0;
    buffer[used++] = 0;

    wide = alice_win_utf8_to_wide(buffer, (int)used);
    ALICE_FREE(buffer);
    return wide;
}

typedef BOOL    (WINAPI *alice_win_ofn_fn)(LPOPENFILENAMEW);
typedef HRESULT (WINAPI *alice_win_coinit_fn)(LPVOID, DWORD);
typedef void    (WINAPI *alice_win_couninit_fn)(void);
typedef void    (WINAPI *alice_win_cofree_fn)(LPVOID);

static int CALLBACK alice_win_browse_callback(HWND hwnd, UINT message, LPARAM param, LPARAM data) {
    (void)param;
    if (message == BFFM_INITIALIZED && data)
        SendMessageW(hwnd, BFFM_SETSELECTIONW, TRUE, data);
    return 0;
}

static int alice_win_file_dialog(
    HWND owner, alice_dialog_kind kind, bool multiple,
    const alice_file_dialog *options, char ***paths
) {
    alice_path_list list;
    wchar_t *title = NULL, *dir = NULL, *name = NULL;
    char *dir_utf8 = NULL, *name_utf8 = NULL;

    memset(&list, 0, sizeof(list));
    *paths = NULL;

    if (options->title && options->title[0])
        title = alice_win_utf8_to_wide(options->title, -1);
    alice_split_default_path(options->default_path, &dir_utf8, &name_utf8);
    if (dir_utf8)
        dir = alice_win_utf8_to_wide(dir_utf8, -1);
    if (name_utf8)
        name = alice_win_utf8_to_wide(name_utf8, -1);

    if (kind == ALICE_DIALOG_FOLDER) {
        HMODULE ole = LoadLibraryW(L"ole32.dll");
        alice_win_coinit_fn co_init = ole ? (alice_win_coinit_fn)(void (*)(void))GetProcAddress(ole, "CoInitializeEx") : NULL;
        alice_win_couninit_fn co_uninit = ole ? (alice_win_couninit_fn)(void (*)(void))GetProcAddress(ole, "CoUninitialize") : NULL;
        alice_win_cofree_fn co_free = ole ? (alice_win_cofree_fn)(void (*)(void))GetProcAddress(ole, "CoTaskMemFree") : NULL;
        HRESULT init_result = E_FAIL;
        wchar_t display[MAX_PATH], chosen[MAX_PATH];
        BROWSEINFOW info;
        LPITEMIDLIST item;

        if (co_init)
            init_result = co_init(NULL, 0x2 /* COINIT_APARTMENTTHREADED */);

        memset(&info, 0, sizeof(info));
        info.hwndOwner = owner;
        info.pszDisplayName = display;
        info.lpszTitle = title;
        info.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
        if (dir) {
            info.lpfn = alice_win_browse_callback;
            info.lParam = (LPARAM)dir;
        }
        item = SHBrowseForFolderW(&info);
        if (item) {
            if (SHGetPathFromIDListW(item, chosen))
                alice_path_list_push(&list, alice_win_wide_to_utf8(chosen, -1));
            if (co_free)
                co_free(item);
        }
        if (SUCCEEDED(init_result) && co_uninit)
            co_uninit();
    } else {
        HMODULE module = LoadLibraryW(L"comdlg32.dll");
        alice_win_ofn_fn function = module
            ? (alice_win_ofn_fn)(void (*)(void))GetProcAddress(module, kind == ALICE_DIALOG_SAVE ? "GetSaveFileNameW" : "GetOpenFileNameW")
            : NULL;
        const DWORD capacity = 65536u;
        wchar_t default_ext[4] = { 0, 0, 0, 0 };
        wchar_t *filter, *buffer;
        OPENFILENAMEW ofn;

        if (function) {
            buffer = (wchar_t *)ALICE_CALLOC(capacity, sizeof(wchar_t));
            filter = alice_win_filter_string(options, default_ext);
            if (buffer && filter) {
                if (name) {
                    size_t length = (size_t)lstrlenW(name);
                    if (length > MAX_PATH)
                        length = MAX_PATH;
                    memcpy(buffer, name, length * sizeof(wchar_t));
                }

                memset(&ofn, 0, sizeof(ofn));
                ofn.lStructSize = sizeof(ofn);
                ofn.hwndOwner = owner;
                ofn.lpstrFilter = filter;
                ofn.nFilterIndex = 1;
                ofn.lpstrFile = buffer;
                ofn.nMaxFile = capacity;
                ofn.lpstrInitialDir = dir;
                ofn.lpstrTitle = title;
                ofn.Flags = OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_ENABLESIZING;
                if (kind == ALICE_DIALOG_SAVE) {
                    ofn.Flags |= OFN_OVERWRITEPROMPT;
                    if (default_ext[0])
                        ofn.lpstrDefExt = default_ext;
                } else {
                    ofn.Flags |= OFN_FILEMUSTEXIST;
                    if (multiple)
                        ofn.Flags |= OFN_ALLOWMULTISELECT;
                }

                if (function(&ofn)) {
                    size_t first = (size_t)lstrlenW(buffer);

                    if (kind == ALICE_DIALOG_OPEN && multiple && buffer[first + 1]) {
                        const wchar_t *file = buffer + first + 1;
                        bool has_slash = first > 0 && (buffer[first - 1] == L'\\' || buffer[first - 1] == L'/');

                        while (*file) {
                            size_t length = (size_t)lstrlenW(file);
                            size_t total = first + (has_slash ? 0u : 1u) + length;
                            wchar_t *full = (wchar_t *)ALICE_MALLOC((total + 1u) * sizeof(wchar_t));

                            if (full) {
                                memcpy(full, buffer, first * sizeof(wchar_t));
                                if (!has_slash)
                                    full[first] = L'\\';
                                memcpy(full + first + (has_slash ? 0u : 1u), file, length * sizeof(wchar_t));
                                full[total] = 0;
                                alice_path_list_push(&list, alice_win_wide_to_utf8(full, -1));
                                ALICE_FREE(full);
                            }
                            file += length + 1u;
                        }
                    } else {
                        alice_path_list_push(&list, alice_win_wide_to_utf8(buffer, -1));
                    }
                }
            }
            ALICE_FREE(buffer);
            ALICE_FREE(filter);
        }
    }

    ALICE_FREE(title);
    ALICE_FREE(dir);
    ALICE_FREE(name);
    ALICE_FREE(dir_utf8);
    ALICE_FREE(name_utf8);
    return alice_path_list_finish(&list, paths);
}

#elif !defined(_WIN32) && (defined(ALICE_BACKEND_X11) || defined(ALICE_BACKEND_SDL2))

typedef struct alice_args {
    char **items;
    int count;
    int capacity;
    bool failed;
} alice_args;

static void alice_args_add(alice_args *args, const char *prefix, const char *text, const char *suffix) {
    size_t a = prefix ? strlen(prefix) : 0u, b = text ? strlen(text) : 0u, c = suffix ? strlen(suffix) : 0u;
    char *copy;

    if (args->failed)
        return;
    if (args->count + 2 > args->capacity) {
        int capacity = args->capacity ? args->capacity * 2 : 32;
        char **items = (char **)ALICE_CALLOC((size_t)capacity, sizeof(char *));
        if (!items) {
            args->failed = true;
            return;
        }
        if (args->count)
            memcpy(items, args->items, (size_t)args->count * sizeof(char *));
        ALICE_FREE(args->items);
        args->items = items;
        args->capacity = capacity;
    }
    copy = (char *)ALICE_MALLOC(a + b + c + 1u);
    if (!copy) {
        args->failed = true;
        return;
    }
    if (a) memcpy(copy, prefix, a);
    if (b) memcpy(copy + a, text, b);
    if (c) memcpy(copy + a + b, suffix, c);
    copy[a + b + c] = 0;
    args->items[args->count++] = copy;
    args->items[args->count] = NULL;
}

static void alice_args_free(alice_args *args) {
    int index;
    for (index = 0; index < args->count; ++index)
        ALICE_FREE(args->items[index]);
    ALICE_FREE(args->items);
    memset(args, 0, sizeof(*args));
}

static void alice_append_text(char *dst, size_t capacity, const char *text) {
    size_t used = strlen(dst), length = strlen(text);
    if (used + length + 1u > capacity)
        return;
    memcpy(dst + used, text, length + 1u);
}

static ALICE_UNUSED void alice_glob_list(char *out, size_t capacity, const char *extensions, bool both_cases) {
    const char *cursor = extensions ? extensions : "";
    char token[64];

    out[0] = 0;
    while (alice_next_extension(&cursor, token, sizeof(token))) {
        char piece[300];
        size_t length = 0, index;

        if (out[0])
            alice_append_text(out, capacity, " ");
        if (token[0] == '*' && !token[1]) {
            alice_append_text(out, capacity, "*");
            continue;
        }
        piece[length++] = '*';
        piece[length++] = '.';
        for (index = 0; token[index]; ++index) {
            char c = token[index];
            bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');

            if (both_cases && letter) {
                piece[length++] = '[';
                piece[length++] = (char)(c | 0x20);
                piece[length++] = (char)(c & ~0x20);
                piece[length++] = ']';
            } else {
                piece[length++] = c;
            }
        }
        piece[length] = 0;
        alice_append_text(out, capacity, piece);
    }
}

static int alice_posix_run(alice_window *window, alice_args *args, int x_fd, char **output) {
    const size_t limit = 4u * 1024u * 1024u;
    size_t length = 0, capacity = 0;
    char *buffer = NULL;
    int fds[2], exec_fds[2], status = 0;
    bool exited = false;
    pid_t pid;

    *output = NULL;
    if (args->failed || !args->count || pipe(fds) != 0)
        return -1;

    if (pipe(exec_fds) != 0) {
        close(fds[0]);
        close(fds[1]);
        return -1;
    }
    fcntl(exec_fds[1], F_SETFD, FD_CLOEXEC);

    pid = fork();
    if (pid < 0) {
        close(fds[0]);
        close(fds[1]);
        close(exec_fds[0]);
        close(exec_fds[1]);
        return -1;
    }
    if (pid == 0) {
        char failed_byte = 1;
        int null_fd = open("/dev/null", O_RDWR);
        dup2(fds[1], 1);
        if (null_fd >= 0) {
            dup2(null_fd, 0);
            dup2(null_fd, 2);
            if (null_fd > 2)
                close(null_fd);
        }
        close(fds[0]);
        close(fds[1]);
        close(exec_fds[0]);
        execvp(args->items[0], args->items);
        if (write(exec_fds[1], &failed_byte, 1) < 0) { }
        _exit(127);
    }

    close(fds[1]);
    close(exec_fds[1]);
    {
        char got_byte;
        ssize_t got;
        do {
            got = read(exec_fds[0], &got_byte, 1);
        } while (got < 0 && errno == EINTR);
        close(exec_fds[0]);
        if (got > 0) {
            close(fds[0]);
            while (waitpid(pid, &status, 0) < 0 && errno == EINTR)
                ;
            return 127;
        }
    }

    for (;;) {
        fd_set set;
        struct timeval wait;
        int maxfd = fds[0], ready;

        FD_ZERO(&set);
        FD_SET(fds[0], &set);
        if (x_fd >= 0) {
            FD_SET(x_fd, &set);
            if (x_fd > maxfd)
                maxfd = x_fd;
        }
        wait.tv_sec = 0;
        wait.tv_usec = 50000;
        ready = select(maxfd + 1, &set, NULL, NULL, x_fd >= 0 ? &wait : NULL);
        if (ready < 0) {
            if (errno == EINTR)
                continue;
            break;
        }
        if (x_fd >= 0)
            alice_backend_pump(window);
        if (ready > 0 && FD_ISSET(fds[0], &set)) {
            char chunk[1024];
            ssize_t got = read(fds[0], chunk, sizeof(chunk));

            if (got > 0) {
                if (length + (size_t)got + 1u > capacity && capacity < limit) {
                    size_t grown = capacity ? capacity * 2u : 2048u;
                    char *bigger = (char *)ALICE_MALLOC(grown);
                    if (bigger) {
                        if (length)
                            memcpy(bigger, buffer, length);
                        ALICE_FREE(buffer);
                        buffer = bigger;
                        capacity = grown;
                    }
                }
                if (buffer && length + (size_t)got + 1u <= capacity) {
                    memcpy(buffer + length, chunk, (size_t)got);
                    length += (size_t)got;
                }
            } else if (got == 0) {
                break;
            } else if (errno != EINTR) {
                break;
            }
        }
    }
    close(fds[0]);
    for (;;) {
        pid_t result = waitpid(pid, &status, 0);
        if (result == pid) {
            exited = true;
            break;
        }
        if (result < 0 && errno == EINTR)
            continue;
        break;
    }

    if (buffer)
        buffer[length] = 0;
    *output = buffer;
    if (exited)
        return WIFEXITED(status) ? WEXITSTATUS(status) : -1;

    return buffer && buffer[0] ? 0 : 1;
}

static int alice_parse_lines(char *text, bool multiple, char ***paths) {
    alice_path_list list;
    char *line = text;

    memset(&list, 0, sizeof(list));
    while (text && *line && (multiple || list.count == 0)) {
        char *end = strchr(line, '\n');
        size_t length = end ? (size_t)(end - line) : strlen(line);

        if (length && line[length - 1] == '\r')
            --length;
        if (length) {
            char *copy = (char *)ALICE_MALLOC(length + 1u);
            if (copy) {
                memcpy(copy, line, length);
                copy[length] = 0;
                alice_path_list_push(&list, copy);
            }
        }
        if (!end)
            break;
        line = end + 1;
    }
    return alice_path_list_finish(&list, paths);
}

#if defined(__APPLE__)

static void alice_osascript_args(alice_args *args, alice_dialog_kind kind, bool multiple, const alice_file_dialog *options) {
    char *dir = NULL, *name = NULL;
    char command[320], extensions[1024];
    int index;

    alice_split_default_path(options->default_path, &dir, &name);
    extensions[0] = 0;
    for (index = 0; kind == ALICE_DIALOG_OPEN && options->filters && index < options->filter_count; ++index) {
        const char *cursor = options->filters[index].extensions ? options->filters[index].extensions : "";
        char token[64];

        while (alice_next_extension(&cursor, token, sizeof(token))) {
            if (token[0] == '*' && !token[1]) {
                extensions[0] = 0;
                index = options->filter_count;
                break;
            }
            if (extensions[0])
                alice_append_text(extensions, sizeof(extensions), ",");
            alice_append_text(extensions, sizeof(extensions), token);
        }
    }

    alice_args_add(args, NULL, "osascript", NULL);
    alice_args_add(args, NULL, "-e", NULL); alice_args_add(args, NULL, "on run argv", NULL);
    alice_args_add(args, NULL, "-e", NULL); alice_args_add(args, NULL, "set theTitle to item 1 of argv", NULL);
    alice_args_add(args, NULL, "-e", NULL); alice_args_add(args, NULL, "set theDir to item 2 of argv", NULL);
    alice_args_add(args, NULL, "-e", NULL); alice_args_add(args, NULL, "set theName to item 3 of argv", NULL);
    alice_args_add(args, NULL, "-e", NULL); alice_args_add(args, NULL, "set theExts to item 4 of argv", NULL);
    alice_args_add(args, NULL, "-e", NULL); alice_args_add(args, NULL, "set AppleScript's text item delimiters to \",\"", NULL);
    alice_args_add(args, NULL, "-e", NULL); alice_args_add(args, NULL, "set extList to text items of theExts", NULL);

    if (kind == ALICE_DIALOG_SAVE)
        strcpy(command, "set r to choose file name with prompt theTitle");
    else if (kind == ALICE_DIALOG_FOLDER)
        strcpy(command, "set r to choose folder with prompt theTitle");
    else
        strcpy(command, "set r to choose file with prompt theTitle");
    if (kind == ALICE_DIALOG_SAVE && name)
        alice_append_text(command, sizeof(command), " default name theName");
    if (dir)
        alice_append_text(command, sizeof(command), " default location (POSIX file theDir as alias)");
    if (kind == ALICE_DIALOG_OPEN && extensions[0])
        alice_append_text(command, sizeof(command), " of type extList");
    if (kind == ALICE_DIALOG_OPEN && multiple)
        alice_append_text(command, sizeof(command), " with multiple selections allowed");
    alice_args_add(args, NULL, "-e", NULL); alice_args_add(args, NULL, command, NULL);

    if (kind == ALICE_DIALOG_OPEN && multiple) {
        alice_args_add(args, NULL, "-e", NULL); alice_args_add(args, NULL, "set out to \"\"", NULL);
        alice_args_add(args, NULL, "-e", NULL); alice_args_add(args, NULL, "repeat with f in r", NULL);
        alice_args_add(args, NULL, "-e", NULL); alice_args_add(args, NULL, "set out to out & POSIX path of (contents of f) & linefeed", NULL);
        alice_args_add(args, NULL, "-e", NULL); alice_args_add(args, NULL, "end repeat", NULL);
        alice_args_add(args, NULL, "-e", NULL); alice_args_add(args, NULL, "return out", NULL);
    } else {
        alice_args_add(args, NULL, "-e", NULL); alice_args_add(args, NULL, "return POSIX path of r", NULL);
    }
    alice_args_add(args, NULL, "-e", NULL); alice_args_add(args, NULL, "end run", NULL);

    alice_args_add(args, options->title && options->title[0] == '-' ? " " : NULL, options->title ? options->title : "", NULL);
    alice_args_add(args, NULL, dir ? dir : "", NULL);
    alice_args_add(args, name && name[0] == '-' ? " " : NULL, name ? name : "", NULL);
    alice_args_add(args, NULL, extensions, NULL);

    ALICE_FREE(dir);
    ALICE_FREE(name);
}

#else /* zenity / kdialog */

static void alice_zenity_args(
    alice_args *args, alice_dialog_kind kind, bool multiple,
    const alice_file_dialog *options, unsigned long attach
) {
    int index;

    alice_args_add(args, NULL, "zenity", NULL);
    alice_args_add(args, NULL, "--file-selection", NULL);
    if (options->title && options->title[0])
        alice_args_add(args, "--title=", options->title, NULL);

    if (kind == ALICE_DIALOG_SAVE) {
        alice_args_add(args, NULL, "--save", NULL);
        alice_args_add(args, NULL, "--confirm-overwrite", NULL);
    } else if (kind == ALICE_DIALOG_FOLDER) {
        alice_args_add(args, NULL, "--directory", NULL);
    } else if (multiple) {
        alice_args_add(args, NULL, "--multiple", NULL);
        alice_args_add(args, NULL, "--separator=\n", NULL);
    }

    if (options->default_path && options->default_path[0]) {
        size_t length = strlen(options->default_path);
        bool slash = options->default_path[length - 1] != '/' && alice_path_is_dir(options->default_path);

        alice_args_add(args, "--filename=", options->default_path, slash ? "/" : NULL);
    }

    if (attach) {
        char id[32];
        snprintf(id, sizeof(id), "%lu", attach);
        alice_args_add(args, NULL, "--modal", NULL);
        alice_args_add(args, "--attach=", id, NULL);
    }

    if (kind != ALICE_DIALOG_FOLDER && options->filters && options->filter_count > 0) {
        for (index = 0; index < options->filter_count; ++index) {
            const alice_file_filter *filter = &options->filters[index];
            char globs[1024], entry[2200];

            alice_glob_list(globs, sizeof(globs), filter->extensions, true);
            entry[0] = 0;
            alice_append_text(entry, sizeof(entry), filter->name && filter->name[0] ? filter->name : globs);
            alice_append_text(entry, sizeof(entry), " | ");
            alice_append_text(entry, sizeof(entry), globs);
            alice_args_add(args, "--file-filter=", entry, NULL);
        }
        alice_args_add(args, NULL, "--file-filter=All files | *", NULL);
    }
}

static void alice_kdialog_args(
    alice_args *args, alice_dialog_kind kind, bool multiple,
    const alice_file_dialog *options, unsigned long attach
) {
    bool filtered = kind != ALICE_DIALOG_FOLDER && options->filters && options->filter_count > 0;
    char filters[4096];
    int index;

    alice_args_add(args, NULL, "kdialog", NULL);
    if (attach) {
        char id[32];
        snprintf(id, sizeof(id), "%lu", attach);
        alice_args_add(args, NULL, "--attach", NULL);
        alice_args_add(args, NULL, id, NULL);
    }
    if (options->title && options->title[0]) {
        alice_args_add(args, NULL, "--title", NULL);
        alice_args_add(args, NULL, options->title, NULL);
    }
    alice_args_add(args, NULL,
        kind == ALICE_DIALOG_SAVE ? "--getsavefilename"
        : kind == ALICE_DIALOG_FOLDER ? "--getexistingdirectory" : "--getopenfilename", NULL);

    if (options->default_path && options->default_path[0])
        alice_args_add(args, NULL, options->default_path, NULL);
    else if (filtered)
        alice_args_add(args, NULL, ".", NULL);

    if (filtered) {
        filters[0] = 0;
        for (index = 0; index < options->filter_count; ++index) {
            const alice_file_filter *filter = &options->filters[index];
            char globs[1024];

            alice_glob_list(globs, sizeof(globs), filter->extensions, false);
            alice_append_text(filters, sizeof(filters), globs);
            alice_append_text(filters, sizeof(filters), "|");
            alice_append_text(filters, sizeof(filters), filter->name && filter->name[0] ? filter->name : globs);
            alice_append_text(filters, sizeof(filters), "\n");
        }
        alice_append_text(filters, sizeof(filters), "*|All files");
        alice_args_add(args, NULL, filters, NULL);
    }
    if (kind == ALICE_DIALOG_OPEN && multiple) {
        alice_args_add(args, NULL, "--multiple", NULL);
        alice_args_add(args, NULL, "--separate-output", NULL);
    }
}

#endif /* __APPLE__ */

static int alice_posix_file_dialog(
    alice_window *window, alice_dialog_kind kind, bool multiple,
    const alice_file_dialog *options, unsigned long attach, int x_fd,
    char ***paths
) {
    char *output = NULL;
    int status = -1;

    *paths = NULL;
#if defined(__APPLE__)
    {
        alice_args args;
        memset(&args, 0, sizeof(args));
        alice_osascript_args(&args, kind, multiple, options);
        status = alice_posix_run(window, &args, x_fd, &output);
        alice_args_free(&args);
    }
#else
    {
        const char *desktop = getenv("XDG_CURRENT_DESKTOP");
        bool kde = desktop && strstr(desktop, "KDE") != NULL;
        int attempt;

        for (attempt = 0; attempt < 2; ++attempt) {
            alice_args args;
            memset(&args, 0, sizeof(args));
            if ((attempt == 0) == kde)
                alice_kdialog_args(&args, kind, multiple, options, attach);
            else
                alice_zenity_args(&args, kind, multiple, options, attach);
            ALICE_FREE(output);
            output = NULL;
            status = alice_posix_run(window, &args, x_fd, &output);
            alice_args_free(&args);
            if (status != 127 && status != -1)
                break;
        }
    }
#endif
    {
        int count = status == 0 && output ? alice_parse_lines(output, multiple, paths) : 0;
        ALICE_FREE(output);
        return count;
    }
}

#endif /* dialog backends */

#if defined(ALICE_BACKEND_NONE)

static bool alice_backend_create(alice_window *window, const alice_config *config) {
    (void)window;
    (void)config;
    return true;
}
static void alice_backend_destroy(alice_window *window)  { (void)window; }
static void alice_backend_pump(alice_window *window)     { (void)window; }
static void alice_backend_present(alice_window *window)  { (void)window; }
static bool alice_backend_resize(alice_window *window)   { (void)window; return true; }
static bool alice_backend_set_title(alice_window *window, const char *title) { (void)window; (void)title; return true; }
static bool alice_backend_set_fullscreen(alice_window *window, bool fullscreen) { (void)window; (void)fullscreen; return true; }
static bool alice_backend_apply_cursor(alice_window *window) { (void)window; return true; }
static bool alice_backend_warp_mouse(alice_window *window, int pixel_x, int pixel_y) { (void)window; (void)pixel_x; (void)pixel_y; return true; }
static void alice_backend_text_input(alice_window *window, bool active) { (void)window; (void)active; }
static void alice_backend_text_rect(alice_window *window) { (void)window; }
static bool alice_backend_clipboard_set(alice_window *window, const char *text) {
    char *copy = alice_copy_string(text);
    if (!copy)
        return false;
    ALICE_FREE(window->clipboard_text);
    window->clipboard_text = copy;
    return true;
}
static char *alice_backend_clipboard_get(alice_window *window) {
    return window->clipboard_text ? alice_copy_string(window->clipboard_text) : NULL;
}
static int alice_backend_file_dialog(
    alice_window *window, alice_dialog_kind kind, bool multiple,
    const alice_file_dialog *options, char ***paths
) {
    (void)window;
    (void)kind;
    (void)multiple;
    (void)options;
    
    *paths = NULL;
    return 0;
}

#elif defined(ALICE_BACKEND_WIN32)

static const wchar_t alice_win_class_name[] = L"AliceDefaultWindow";
static bool alice_win_class_registered;

static const struct { WORD virtual_key; int key; } alice_win_key_table[] = {
    { VK_ESCAPE,    ALICE_KEY_ESCAPE },     { VK_RETURN,   ALICE_KEY_ENTER },
    { VK_TAB,       ALICE_KEY_TAB },        { VK_BACK,     ALICE_KEY_BACKSPACE },
    { VK_INSERT,    ALICE_KEY_INSERT },     { VK_DELETE,   ALICE_KEY_DELETE },
    { VK_RIGHT,     ALICE_KEY_RIGHT },      { VK_LEFT,     ALICE_KEY_LEFT },
    { VK_DOWN,      ALICE_KEY_DOWN },       { VK_UP,       ALICE_KEY_UP },
    { VK_PRIOR,     ALICE_KEY_PAGE_UP },    { VK_NEXT,     ALICE_KEY_PAGE_DOWN },
    { VK_HOME,      ALICE_KEY_HOME },       { VK_END,      ALICE_KEY_END },
    { VK_CAPITAL,   ALICE_KEY_CAPS_LOCK },  { VK_SCROLL,   ALICE_KEY_SCROLL_LOCK },
    { VK_NUMLOCK,   ALICE_KEY_NUM_LOCK },   { VK_SNAPSHOT, ALICE_KEY_PRINT_SCREEN },
    { VK_PAUSE,     ALICE_KEY_PAUSE },
    { VK_LSHIFT,    ALICE_KEY_LEFT_SHIFT }, { VK_RSHIFT,   ALICE_KEY_RIGHT_SHIFT },
    { VK_LCONTROL,  ALICE_KEY_LEFT_CTRL },  { VK_RCONTROL, ALICE_KEY_RIGHT_CTRL },
    { VK_LMENU,     ALICE_KEY_LEFT_ALT },   { VK_RMENU,    ALICE_KEY_RIGHT_ALT },
    { VK_LWIN,      ALICE_KEY_LEFT_SUPER }, { VK_RWIN,     ALICE_KEY_RIGHT_SUPER },
    { VK_SPACE,     ' ' },
    { VK_OEM_1,     ';' },  { VK_OEM_PLUS,      '=' },  { VK_OEM_COMMA, ',' },
    { VK_OEM_MINUS, '-' },  { VK_OEM_PERIOD,    '.' },  { VK_OEM_2,     '/' },
    { VK_OEM_3,     '`' },  { VK_OEM_4,         '[' },  { VK_OEM_5,     '\\' },
    { VK_OEM_6,     ']' },  { VK_OEM_7,         '\'' }, { VK_OEM_102,   '\\' },
    { VK_MULTIPLY,  '*' },  { VK_ADD,           '+' },  { VK_SUBTRACT,  '-' },
    { VK_DECIMAL,   '.' },  { VK_DIVIDE,        '/' }
};

// translate WM_KEYDOWN/UP virtual key
static int alice_win_key(WPARAM virtual_key, LPARAM message_parameter) {
    unsigned scancode = (unsigned)((message_parameter >> 16) & 0xFF);
    bool extended = (message_parameter & (1L << 24)) != 0;
    size_t index;

    if (virtual_key == VK_SHIFT)
        virtual_key = MapVirtualKeyW(scancode, MAPVK_VSC_TO_VK_EX);
    else if (virtual_key == VK_CONTROL)
        virtual_key = extended ? VK_RCONTROL : VK_LCONTROL;
    else if (virtual_key == VK_MENU)
        virtual_key = extended ? VK_RMENU : VK_LMENU;

    if ((virtual_key >= 'A' && virtual_key <= 'Z')
    ||  (virtual_key >= '0' && virtual_key <= '9')
    )   return (int)virtual_key;

    if (virtual_key >= VK_NUMPAD0 && virtual_key <= VK_NUMPAD9)
        return '0' + (int)(virtual_key - VK_NUMPAD0);
    if (virtual_key >= VK_F1 && virtual_key <= VK_F12)
        return ALICE_KEY_F1 + (int)(virtual_key - VK_F1);

    for (index = 0; index < sizeof(alice_win_key_table) / sizeof(alice_win_key_table[0]); ++index) {
        if (alice_win_key_table[index].virtual_key == virtual_key)
            return alice_win_key_table[index].key;
    }
    
    return ALICE_KEY_UNKNOWN;
}

static int alice_win_button(UINT msg, WPARAM message_word) {
    switch (msg) {
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP: 
        return ALICE_MOUSE_LEFT;
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
        return ALICE_MOUSE_MIDDLE;
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
        return ALICE_MOUSE_RIGHT;
    default:
        return GET_XBUTTON_WPARAM(message_word) == XBUTTON1 ? ALICE_MOUSE_X1 : ALICE_MOUSE_X2;
    }
}

static bool alice_win_any_button_down(const alice_window *window) {
    int index;
    for (index = 1; index < ALICE_MOUSE_BUTTON_COUNT; ++index) {
        if (window->mouse_buttons[index])
            return true;
    }
    return false;
}

static void alice_win_free_dib(alice_window *window) {
    if (window->dib) {
        SelectObject(window->mem_dc, window->old_bitmap);
        DeleteObject(window->dib);
        window->dib = NULL;
        window->old_bitmap = NULL;
        window->dib_pixels = NULL;
    }
    ALICE_FREE(window->column_map);
    window->column_map = NULL;
}

static bool alice_win_sync_dib(alice_window *window) {
    BITMAPINFO bmi;
    void *bits = NULL;
    HBITMAP dib;
    int *columns;
    int x;

    if (!window->mem_dc)
        return true;
    if (window->dib
    &&  window->dib_width == window->view_w
    &&  window->dib_height == window->view_h
    &&  window->map_source_width == window->surface.width
    )   return true;
    if (window->view_w <= 0 || window->view_h <= 0)
        return false;

    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth       = window->view_w;
    bmi.bmiHeader.biHeight      = -window->view_h;
    bmi.bmiHeader.biPlanes      = 1;
    bmi.bmiHeader.biBitCount    = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    dib = CreateDIBSection(window->mem_dc, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
    columns = (int *)ALICE_MALLOC((size_t)window->view_w * sizeof(int));
    if (!dib || !bits || !columns) {
        if (dib)
            DeleteObject(dib);
        ALICE_FREE(columns);
        return false;
    }

    alice_win_free_dib(window);
    window->dib = dib;
    window->old_bitmap = SelectObject(window->mem_dc, dib);
    window->dib_pixels = (uint32_t *)bits;
    window->dib_width = window->view_w;
    window->dib_height = window->view_h;
    window->map_source_width = window->surface.width;
    window->column_map = columns;
    for (x = 0; x < window->view_w; ++x) {
        columns[x] = alice_to_framebuffer(x, window->surface.width, window->view_w);
    }
    
    window->borders_dirty = true;
    return true;
}

static void alice_win_paint(alice_window *window) {
    int client_width = window->client_width, client_height = window->client_height;

    if (!window->hwnd
    ||  !window->dc
    ||  !window->mem_dc
    ||  !window->dib
    ||  !window->dib_pixels
    ||  !window->column_map
    ||  window->dib_width <= 0
    ||  window->dib_height <= 0
    ||  window->view_w <= 0
    ||  window->view_h <= 0
    ||  client_width <= 0
    ||  client_height <= 0
    ) return;

    // black borders
    if (window->borders_dirty) {
        if (window->view_x > 0) {
            PatBlt(window->dc, 0, 0, window->view_x, client_height, BLACKNESS);
            PatBlt(
                window->dc,
                window->view_x + window->view_w,0,
                client_width - (window->view_x + window->view_w), client_height,
                BLACKNESS
            );
        }
        if (window->view_y > 0) {
            PatBlt(window->dc, 0, 0, client_width, window->view_y, BLACKNESS);
            PatBlt(
                window->dc,
                0, window->view_y + window->view_h, 
                client_width, client_height - (window->view_y + window->view_h),
                BLACKNESS
            );
        }
        window->borders_dirty = false;
    }

    if (!alice_win_sync_dib(window))
        return;

    alice_fill_scaled(
        window, window->dib_pixels, (size_t)window->dib_width * sizeof(uint32_t),
        window->dib_width, window->dib_height, window->column_map
    );
    BitBlt(
        window->dc,
        window->view_x, window->view_y,
        window->view_w, window->view_h,
        window->mem_dc, 0, 0, SRCCOPY
    );
    GdiFlush();
}

#ifndef IDC_HAND
    #define IDC_HAND MAKEINTRESOURCE(32649)
#endif

static void alice_win_set_cursor(const alice_window *window) {
    LPCTSTR name;

    switch (window->cursor_shape) {
    case ALICE_CURSOR_IBEAM:     name = IDC_IBEAM;   break;
    case ALICE_CURSOR_CROSSHAIR: name = IDC_CROSS;   break;
    case ALICE_CURSOR_HAND:      name = IDC_HAND;    break;
    case ALICE_CURSOR_WAIT:      name = IDC_WAIT;    break;
    case ALICE_CURSOR_MOVE:      name = IDC_SIZEALL; break;
    default:                     name = IDC_ARROW;   break;
    }
    SetCursor(window->cursor_hidden ? NULL : LoadCursor(NULL, name));
}

static wchar_t *alice_win_ime_string(HIMC imc, DWORD kind, int *count) {
    LONG bytes = ImmGetCompositionStringW(imc, kind, NULL, 0);
    wchar_t *buffer;

    *count = 0;
    if (bytes <= 0)
        return NULL;
    buffer = (wchar_t *)ALICE_MALLOC((size_t)bytes + sizeof(wchar_t));
    if (!buffer)
        return NULL;
    if (ImmGetCompositionStringW(imc, kind, buffer, (DWORD)bytes) != bytes) {
        ALICE_FREE(buffer);
        return NULL;
    }
    *count = (int)(bytes / (LONG)sizeof(wchar_t));
    buffer[*count] = 0;
    return buffer;
}

static void alice_win_emit_utf16(alice_window *window, const wchar_t *units, int count) {
    int index;
    for (index = 0; index < count; ++index) {
        uint32_t codepoint = units[index];
        if (codepoint >= 0xD800u && codepoint <= 0xDBFFu
        &&  index + 1 < count && units[index + 1] >= 0xDC00u && units[index + 1] <= 0xDFFFu
        ) {
            codepoint = 0x10000u + ((codepoint - 0xD800u) << 10) + (uint32_t)(units[index + 1] - 0xDC00u);
            ++index;
        }
        alice_emit_text(window, codepoint);
    }
}

static void alice_win_place_ime(alice_window *window, HIMC imc) {
    COMPOSITIONFORM composition;
    CANDIDATEFORM candidate;
    int x, y, w, h;

    alice_input_rect_pixels(window, &x, &y, &w, &h);

    memset(&composition, 0, sizeof(composition));
    composition.dwStyle = CFS_POINT;
    composition.ptCurrentPos.x = x;
    composition.ptCurrentPos.y = y;
    ImmSetCompositionWindow(imc, &composition);

    memset(&candidate, 0, sizeof(candidate));
    candidate.dwIndex = 0;
    candidate.dwStyle = CFS_EXCLUDE;
    candidate.ptCurrentPos.x = x;
    candidate.ptCurrentPos.y = y + h;
    candidate.rcArea.left = x;
    candidate.rcArea.top = y;
    candidate.rcArea.right = x + w;
    candidate.rcArea.bottom = y + h;
    ImmSetCandidateWindow(imc, &candidate);
}

static void alice_win_ime_composition(alice_window *window, LPARAM flags) {
    HIMC imc = ImmGetContext(window->hwnd);
    wchar_t *result = NULL, *units = NULL;
    BYTE *attributes = NULL;
    int result_count = 0, count = 0, index;

    if (!imc)
        return;

    if (flags & GCS_RESULTSTR) {
        result = alice_win_ime_string(imc, GCS_RESULTSTR, &result_count);
        if (result)
            alice_win_emit_utf16(window, result, result_count);
        ALICE_FREE(result);
    }

    units = alice_win_ime_string(imc, GCS_COMPSTR, &count);
    if (units) {
        char *text = (char *)ALICE_MALLOC((size_t)count * 3u + 1u);
        int *offsets = (int *)ALICE_MALLOC(((size_t)count + 1u) * sizeof(int));
        int cursor, select_start = 0, select_end = 0, offset = 0;

        attributes = (BYTE *)ALICE_MALLOC((size_t)count + 1u);
        if (attributes
        &&  ImmGetCompositionStringW(imc, GCS_COMPATTR, attributes, (DWORD)count) != count
        ) memset(attributes, 0, (size_t)count + 1u);

        if (text && offsets) {
            for (index = 0; index < count; ++index) {
                uint32_t codepoint = units[index];
                offsets[index] = offset;

                if (codepoint >= 0xD800u
                &&  codepoint <= 0xDBFFu
                &&  index + 1 < count
                &&  units[index + 1] >= 0xDC00u
                &&  units[index + 1] <= 0xDFFFu
                ) {
                    codepoint = 0x10000u + ((codepoint - 0xD800u) << 10) + (uint32_t)(units[index + 1] - 0xDC00u);
                    offsets[++index] = offset;
                }

                offset += alice_u8_encode(codepoint, text + offset);
            }

            offsets[count] = offset;
            text[offset] = '\0';

            cursor = (int)LOWORD(ImmGetCompositionStringW(imc, GCS_CURSORPOS, NULL, 0));
            if (cursor < 0)
                cursor = 0;
            if (cursor > count)
                cursor = count;

            if (attributes) {
                for (index = 0; index < count; ++index) {
                    if (attributes[index] == ATTR_TARGET_CONVERTED
                    ||  attributes[index] == ATTR_TARGET_NOTCONVERTED
                    ) break;
                }
                if (index < count) {
                    int end = index;
                    while (end < count
                    &&    (attributes[end] == ATTR_TARGET_CONVERTED
                        || attributes[end] == ATTR_TARGET_NOTCONVERTED)
                    ) ++end;
                    select_start = offsets[index];
                    select_end = offsets[end];
                }
            }
            alice_emit_ime(window, text, offsets[cursor], select_start, select_end - select_start);
        }
        ALICE_FREE(text);
        ALICE_FREE(offsets);
        ALICE_FREE(attributes);
    } else {
        alice_emit_ime(window, "", 0, 0, 0);
    }
    ALICE_FREE(units);

    alice_win_place_ime(window, imc);
    ImmReleaseContext(window->hwnd, imc);
}

static LRESULT CALLBACK alice_win_proc(HWND hwnd, UINT msg, WPARAM message_word, LPARAM message_parameter) {
    alice_window *window = (alice_window *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    if (msg == WM_NCCREATE) {
        window = (alice_window *)((CREATESTRUCTW *)message_parameter)->lpCreateParams;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)window);
        if (window)
            window->hwnd = hwnd;
    }
    if (!window)
        return DefWindowProcW(hwnd, msg, message_word, message_parameter);

    switch (msg) {
    case WM_CLOSE:
        alice_emit_quit(window); 
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        window->borders_dirty = true;
        alice_win_paint(window);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (message_word == VK_PROCESSKEY)
            break;
        alice_emit_key(
            window,
            alice_win_key(message_word, message_parameter),
            true,
            (message_parameter & (1L << 30)) != 0
        );
        break;

    case WM_KEYUP:
    case WM_SYSKEYUP:
        alice_emit_key(
            window,
            alice_win_key(message_word, message_parameter),
            false,
            false
        );
        break;

    case WM_KILLFOCUS:
        alice_release_all(window);
        break;

    case WM_CHAR:
        if (window->text_input) {
            wchar_t unit = (wchar_t)message_word;
            if (unit >= 0xD800 && unit <= 0xDBFF) {
                window->high_surrogate = unit;
            } else if (unit >= 0xDC00 && unit <= 0xDFFF) {
                if (window->high_surrogate) {
                    wchar_t pair[2];
                    pair[0] = window->high_surrogate;
                    pair[1] = unit;
                    alice_win_emit_utf16(window, pair, 2);
                }
                window->high_surrogate = 0;

            } else {
                window->high_surrogate = 0;
                alice_emit_text(window, (uint32_t)unit);
            }
        }
        return 0;

    case WM_IME_SETCONTEXT:
        message_parameter = (LPARAM)((DWORD)message_parameter & ~(DWORD)ISC_SHOWUICOMPOSITIONWINDOW);
        break;

    case WM_IME_STARTCOMPOSITION:
        if (window->text_input)
            return 0;
        break;

    case WM_IME_COMPOSITION:
        if (window->text_input) {
            alice_win_ime_composition(window, message_parameter);
            return 0;
        }
        break;

    case WM_IME_ENDCOMPOSITION:
        if (window->text_input) {
            alice_emit_ime(window, "", 0, 0, 0);
            return 0;
        }
        break;

    case WM_IME_NOTIFY:
        if (window->text_input
        &&  (message_word == IMN_OPENCANDIDATE || message_word == IMN_CHANGECANDIDATE)
        ) {
            HIMC imc = ImmGetContext(hwnd);
            if (imc) {
                alice_win_place_ime(window, imc);
                ImmReleaseContext(hwnd, imc);
            }
        }
        break;

    case WM_SIZE:
        if (message_word != SIZE_MINIMIZED) {
            alice_emit_resize(
                window,
                (int)LOWORD(message_parameter),
                (int)HIWORD(message_parameter)
            );
            alice_win_sync_dib(window);
            window->borders_dirty = true;
        }
        break;

    case WM_MOUSEMOVE:
        alice_emit_mouse_move(
            window,
            (int)(short)LOWORD(message_parameter),
            (int)(short)HIWORD(message_parameter)
        );
        break;

    case WM_LBUTTONDOWN: case WM_MBUTTONDOWN: case WM_RBUTTONDOWN: case WM_XBUTTONDOWN:
        SetCapture(hwnd);
        alice_emit_button(
            window,
            alice_win_button(msg, message_word),
            true,
            (int)(short)LOWORD(message_parameter),
            (int)(short)HIWORD(message_parameter)
        );
        return msg == WM_XBUTTONDOWN ? TRUE : 0;

    case WM_LBUTTONUP: case WM_MBUTTONUP: case WM_RBUTTONUP: case WM_XBUTTONUP:
        alice_emit_button(
            window, alice_win_button(msg, message_word),
            false,
            (int)(short)LOWORD(message_parameter),
            (int)(short)HIWORD(message_parameter)
        );
        if (!alice_win_any_button_down(window))
            ReleaseCapture();
        return msg == WM_XBUTTONUP ? TRUE : 0;

    case WM_MOUSEWHEEL: {
        POINT pixel_pointer;
        int notches;
        window->wheel_remainder += GET_WHEEL_DELTA_WPARAM(message_word);
        notches = window->wheel_remainder / WHEEL_DELTA;
        window->wheel_remainder -= notches * WHEEL_DELTA;

        if (notches != 0) {
            pixel_pointer.x = (short)LOWORD(message_parameter);
            pixel_pointer.y = (short)HIWORD(message_parameter);
            ScreenToClient(hwnd, &pixel_pointer);
            alice_emit_wheel(window, notches, pixel_pointer.x, pixel_pointer.y);
        }

        return 0;
    }

    case WM_DROPFILES: {
        HDROP drop = (HDROP)message_word;
        POINT point;
        UINT count, index;

        point.x = point.y = 0;
        DragQueryPoint(drop, &point);
        count = DragQueryFileW(drop, 0xFFFFFFFFu, NULL, 0);
        for (index = 0; index < count; ++index) {
            UINT length = DragQueryFileW(drop, index, NULL, 0);
            wchar_t *wide = (wchar_t *)ALICE_MALLOC(((size_t)length + 1u) * sizeof(wchar_t));
            if (!wide)
                continue;
            if (DragQueryFileW(drop, index, wide, length + 1u)) {
                int size = WideCharToMultiByte(CP_UTF8, 0, wide, -1, NULL, 0, NULL, NULL);
                char *utf8 = size > 0 ? (char *)ALICE_MALLOC((size_t)size) : NULL;
                if (utf8 && WideCharToMultiByte(CP_UTF8, 0, wide, -1, utf8, size, NULL, NULL) > 0)
                    alice_emit_drop(window, utf8, point.x, point.y);
                ALICE_FREE(utf8);
            }
            ALICE_FREE(wide);
        }
        DragFinish(drop);
        return 0;
    }

    case WM_SETCURSOR:
        if (LOWORD(message_parameter) == HTCLIENT) {
            alice_win_set_cursor(window);
            return TRUE;
        }
        break;

    case WM_ERASEBKGND:
        return 1;

    case WM_DESTROY:
        window->hwnd = NULL;
        return 0;

    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, message_word, message_parameter);
}

static bool alice_backend_create(alice_window *window, const alice_config *config) {
    HINSTANCE instance = GetModuleHandleW(NULL);
    wchar_t title[256];
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rect;

    if (!alice_win_class_registered) {
        WNDCLASSEXW wc;
        memset(&wc, 0, sizeof(wc));
        wc.cbSize           = sizeof(wc);
        wc.style            = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
        wc.lpfnWndProc      = alice_win_proc;
        wc.hInstance        = instance;
        wc.hCursor          = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground    = (HBRUSH)(COLOR_WINDOW + 1);
        wc.lpszClassName    = alice_win_class_name;

        if (!RegisterClassExW(&wc)
        &&  GetLastError() != ERROR_CLASS_ALREADY_EXISTS
        ) return false;

        alice_win_class_registered = true;
    }

    if (!MultiByteToWideChar(
        CP_UTF8, 0, config->title ? config->title : "Alice",
        -1, title, 256)
    ) lstrcpyW(title, L"Alice");

    if (window->resizable) style |= WS_THICKFRAME | WS_MAXIMIZEBOX;
    rect.left = 0;
    rect.top = 0;
    rect.right = window->client_width;
    rect.bottom = window->client_height;
    AdjustWindowRect(&rect, style, FALSE);

    window->hwnd = CreateWindowExW(
        0, alice_win_class_name, title, style,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rect.right - rect.left, rect.bottom - rect.top,
        NULL, NULL, instance, window
    );
    if (!window->hwnd) return false;
    DragAcceptFiles(window->hwnd, TRUE);

    window->default_imc = ImmGetContext(window->hwnd);
    if (window->default_imc)
        ImmReleaseContext(window->hwnd, window->default_imc);

    window->dc = GetDC(window->hwnd);
    if (!window->dc) return false;
    window->mem_dc = CreateCompatibleDC(window->dc);
    if (!window->mem_dc) return false;
    window->borders_dirty = true;
    if (!alice_win_sync_dib(window)) return false;

    ShowWindow(window->hwnd, SW_SHOW);
    UpdateWindow(window->hwnd);
    return true;
}

static void alice_backend_destroy(alice_window *window) {
    alice_win_free_dib(window);
    if (window->mem_dc) {
        DeleteDC(window->mem_dc);
        window->mem_dc = NULL;
    }
    if (window->hwnd) {
        if (window->dc)
            ReleaseDC(window->hwnd, window->dc);
        window->dc = NULL;
        SetWindowLongPtrW(window->hwnd, GWLP_USERDATA, 0);
        DestroyWindow(window->hwnd);
        window->hwnd = NULL;
    }
}

static void alice_backend_pump(alice_window *window) {
    MSG msg;
    while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            alice_emit_quit(window);
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

static bool alice_win_open_clipboard(alice_window *window) {
    int attempt;

    for (attempt = 0; attempt < 10; ++attempt) {
        if (OpenClipboard(window->hwnd))
            return true;
        Sleep(2);
    }
    return false;
}

static bool alice_backend_clipboard_set(alice_window *window, const char *text) {
    size_t length = strlen(text), extra = 0, index;
    char *converted, *out;
    wchar_t *locked;
    HGLOBAL memory;
    bool ok = false;
    int count;

    if (!window->hwnd || length >= (size_t)INT_MAX / 2u)
        return false;

    for (index = 0; index < length; ++index) {
        if (text[index] == '\n'
        &&  (index == 0 || text[index - 1] != '\r')
        ) ++extra;
    }
    converted = (char *)ALICE_MALLOC(length + extra + 1u);
    if (!converted)
        return false;
    out = converted;
    for (index = 0; index < length; ++index) {
        if (text[index] == '\n' && (index == 0 || text[index - 1] != '\r'))
            *out++ = '\r';
        *out++ = text[index];
    }
    *out = '\0';

    count = MultiByteToWideChar(CP_UTF8, 0, converted, -1, NULL, 0);
    memory = count > 0 ? GlobalAlloc(GMEM_MOVEABLE, (SIZE_T)count * sizeof(wchar_t)) : NULL;
    if (memory) {
        locked = (wchar_t *)GlobalLock(memory);
        if (locked) {
            bool wide_ok = MultiByteToWideChar(CP_UTF8, 0, converted, -1, locked, count) > 0;
            GlobalUnlock(memory);

            if (wide_ok && alice_win_open_clipboard(window)) {
                if (EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, memory)) {
                    ok = true;
                    memory = NULL;
                }
                CloseClipboard();
            }
        }
        if (memory)
            GlobalFree(memory);
    }
    ALICE_FREE(converted);
    return ok;
}

static char *alice_backend_clipboard_get(alice_window *window) {
    char *result = NULL;
    HANDLE handle;
    const wchar_t *wide;

    if (!window->hwnd
    ||  !IsClipboardFormatAvailable(CF_UNICODETEXT)
    ||  !alice_win_open_clipboard(window)
    )   return NULL;

    handle = GetClipboardData(CF_UNICODETEXT);
    wide = handle ? (const wchar_t *)GlobalLock(handle) : NULL;
    if (wide) {
        size_t limit = (size_t)GlobalSize(handle) / sizeof(wchar_t), units = 0;
        int size = 0;

        while (units < limit && wide[units])
            ++units;

        if (units > 0 && units <= (size_t)INT_MAX)
            size = WideCharToMultiByte(CP_UTF8, 0, wide, (int)units, NULL, 0, NULL, NULL);

        if (size > 0) {
            result = (char *)ALICE_MALLOC((size_t)size + 1u);
            if (result && WideCharToMultiByte(CP_UTF8, 0, wide, (int)units, result, size, NULL, NULL) > 0) {
                char *in = result, *out = result;
                result[size] = '\0';
                for (; *in; ++in) {
                    if (*in == '\r' && in[1] == '\n')
                        continue;
                    *out++ = *in;
                }
                *out = '\0';
            } else {
                ALICE_FREE(result);
                result = NULL;
            }
        }
        GlobalUnlock(handle);
    }
    CloseClipboard();
    return result;
}

static void alice_backend_present(alice_window *window) {
    alice_win_paint(window);
}

static bool alice_backend_resize(alice_window *window) {
    return alice_win_sync_dib(window);
}

static bool alice_backend_set_title(alice_window *window, const char *title) {
    wchar_t *wide;
    bool ok;
    int count;

    if (!window->hwnd)
        return false;
    count = MultiByteToWideChar(CP_UTF8, 0, title, -1, NULL, 0);
    if (count <= 0)
        return false;
    wide = (wchar_t *)ALICE_MALLOC((size_t)count * sizeof(wchar_t));
    if (!wide)
        return false;
    ok = MultiByteToWideChar(CP_UTF8, 0, title, -1, wide, count) > 0
      && SetWindowTextW(window->hwnd, wide) != 0;
    ALICE_FREE(wide);
    return ok;
}

static bool alice_backend_set_fullscreen(alice_window *window, bool fullscreen) {
    HWND hwnd = window->hwnd;

    if (!hwnd)
        return false;

    if (fullscreen) {
        MONITORINFO info;
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);

        memset(&info, 0, sizeof(info));
        info.cbSize = sizeof(info);
        window->saved_placement.length = sizeof(window->saved_placement);
        if (!GetWindowPlacement(hwnd, &window->saved_placement)
        ||  !GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &info)
        )   return false;

        window->saved_style = style;
        SetWindowLongPtrW(hwnd, GWL_STYLE, style & ~(LONG_PTR)WS_OVERLAPPEDWINDOW);
        SetWindowPos(
            hwnd, HWND_TOP,
            info.rcMonitor.left, info.rcMonitor.top,
            info.rcMonitor.right - info.rcMonitor.left,
            info.rcMonitor.bottom - info.rcMonitor.top,
            SWP_NOOWNERZORDER | SWP_FRAMECHANGED
        );
    } else {
        SetWindowLongPtrW(hwnd, GWL_STYLE, window->saved_style);
        SetWindowPlacement(hwnd, &window->saved_placement);
        SetWindowPos(
            hwnd, NULL, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED
        );
    }
    return true;
}

static bool alice_backend_apply_cursor(alice_window *window) {
    POINT point;
    RECT client;

    if (window->hwnd
    &&  GetCursorPos(&point)
    &&  WindowFromPoint(point) == window->hwnd
    &&  ScreenToClient(window->hwnd, &point)
    &&  GetClientRect(window->hwnd, &client)
    &&  PtInRect(&client, point)
    )   alice_win_set_cursor(window);
    return true;
}

static void alice_backend_text_input(alice_window *window, bool active) {
    if (!window->hwnd)
        return;
    if (active) {
        ImmAssociateContext(window->hwnd, window->default_imc);
    } else {
        HIMC imc = ImmGetContext(window->hwnd);
        if (imc) {
            ImmNotifyIME(imc, NI_COMPOSITIONSTR, CPS_CANCEL, 0);
            ImmReleaseContext(window->hwnd, imc);
        }
        ImmAssociateContext(window->hwnd, NULL);
        window->high_surrogate = 0;
    }
}

static void alice_backend_text_rect(alice_window *window) {
    HIMC imc;
    if (!window->hwnd || !window->text_input)
        return;
    imc = ImmGetContext(window->hwnd);
    if (imc) {
        alice_win_place_ime(window, imc);
        ImmReleaseContext(window->hwnd, imc);
    }
}

static bool alice_backend_warp_mouse(alice_window *window, int pixel_x, int pixel_y) {
    POINT point;

    if (!window->hwnd || GetForegroundWindow() != window->hwnd)
        return false;

    point.x = pixel_x;
    point.y = pixel_y;
    return ClientToScreen(window->hwnd, &point) && SetCursorPos(point.x, point.y);
}

static int alice_backend_file_dialog(
    alice_window *window, alice_dialog_kind kind, bool multiple,
    const alice_file_dialog *options, char ***paths
) {
    return alice_win_file_dialog(window->hwnd, kind, multiple, options, paths);
}

#elif defined(ALICE_BACKEND_X11)

static const struct { KeySym key_symbol; int key; } alice_x_key_table[] = {
    { XK_Escape,    ALICE_KEY_ESCAPE },     { XK_Return,    ALICE_KEY_ENTER },
    { XK_KP_Enter,  ALICE_KEY_ENTER },      { XK_Tab,       ALICE_KEY_TAB },
    { XK_ISO_Left_Tab, ALICE_KEY_TAB },     { XK_BackSpace, ALICE_KEY_BACKSPACE },
    { XK_Insert,    ALICE_KEY_INSERT },     { XK_Delete,    ALICE_KEY_DELETE },
    { XK_Right,     ALICE_KEY_RIGHT },      { XK_Left,      ALICE_KEY_LEFT },
    { XK_Down,      ALICE_KEY_DOWN },       { XK_Up,        ALICE_KEY_UP },
    { XK_Page_Up,   ALICE_KEY_PAGE_UP },    { XK_Page_Down, ALICE_KEY_PAGE_DOWN },
    { XK_Home,      ALICE_KEY_HOME },       { XK_End,       ALICE_KEY_END },
    { XK_Caps_Lock, ALICE_KEY_CAPS_LOCK },  { XK_Scroll_Lock, ALICE_KEY_SCROLL_LOCK },
    { XK_Num_Lock,  ALICE_KEY_NUM_LOCK },   { XK_Print,     ALICE_KEY_PRINT_SCREEN },
    { XK_Pause,     ALICE_KEY_PAUSE },
    { XK_Shift_L,   ALICE_KEY_LEFT_SHIFT }, { XK_Shift_R,   ALICE_KEY_RIGHT_SHIFT },
    { XK_Control_L, ALICE_KEY_LEFT_CTRL },  { XK_Control_R, ALICE_KEY_RIGHT_CTRL },
    { XK_Alt_L,     ALICE_KEY_LEFT_ALT },   { XK_Meta_L,    ALICE_KEY_LEFT_ALT },
    { XK_Alt_R,     ALICE_KEY_RIGHT_ALT },  { XK_Meta_R,    ALICE_KEY_RIGHT_ALT },
    { XK_ISO_Level3_Shift, ALICE_KEY_RIGHT_ALT },
    { XK_Super_L,   ALICE_KEY_LEFT_SUPER }, { XK_Super_R,   ALICE_KEY_RIGHT_SUPER },
    { XK_KP_Home,   ALICE_KEY_HOME },       { XK_KP_End,    ALICE_KEY_END },
    { XK_KP_Left,   ALICE_KEY_LEFT },       { XK_KP_Right,  ALICE_KEY_RIGHT },
    { XK_KP_Up,     ALICE_KEY_UP },         { XK_KP_Down,   ALICE_KEY_DOWN },
    { XK_KP_Prior,  ALICE_KEY_PAGE_UP },    { XK_KP_Next,   ALICE_KEY_PAGE_DOWN },
    { XK_KP_Insert, ALICE_KEY_INSERT },     { XK_KP_Delete, ALICE_KEY_DELETE },
    { XK_KP_Decimal,    '.' },  { XK_KP_Add,    '+' },  { XK_KP_Subtract,   '-' },
    { XK_KP_Multiply,   '*' },  { XK_KP_Divide, '/' }
};

static int alice_x_key(KeySym key_symbol) {
    size_t index;

    if (key_symbol >= XK_a && key_symbol <= XK_z)
        return (int)(key_symbol - XK_a + 'A');
    if (key_symbol >= XK_space && key_symbol <= XK_asciitilde)
        return (int)key_symbol;
    if (key_symbol >= XK_KP_0 && key_symbol <= XK_KP_9)
        return '0' + (int)(key_symbol - XK_KP_0);
    if (key_symbol >= XK_F1 && key_symbol <= XK_F12)
        return ALICE_KEY_F1 + (int)(key_symbol - XK_F1);

    for (index = 0; index < sizeof(alice_x_key_table) / sizeof(alice_x_key_table[0]); ++index)
        if (alice_x_key_table[index].key_symbol == key_symbol)
            return alice_x_key_table[index].key;
    return ALICE_KEY_UNKNOWN;
}

static KeySym alice_x_keysym(XKeyEvent *key) {
    KeySym key_symbol = XLookupKeysym(key, 0);
    bool keypad_nav = (key_symbol >= XK_KP_Home && key_symbol <= XK_KP_Delete) || key_symbol == XK_KP_Insert;
    if (keypad_nav && (key->state & Mod2Mask))
        key_symbol = XLookupKeysym(key, 1);
    return key_symbol;
}

static int alice_x_button(unsigned button) {
    switch (button) {
    case Button1:   return ALICE_MOUSE_LEFT;
    case Button2:   return ALICE_MOUSE_MIDDLE;
    case Button3:   return ALICE_MOUSE_RIGHT;
    case 8:         return ALICE_MOUSE_X1;
    case 9:         return ALICE_MOUSE_X2;
    default:        return 0;
    }
}

static void alice_x_dnd_reset(alice_window *window) {
    window->xdnd_source = 0;
    window->xdnd_version = 0;
    window->xdnd_accept = false;
}

static void alice_x_dnd_send(alice_window *window, Atom message, long data1, long data2, long data4) {
    XEvent reply;
    memset(&reply, 0, sizeof(reply));
    reply.xclient.type          = ClientMessage;
    reply.xclient.display       = window->display;
    reply.xclient.window        = window->xdnd_source;
    reply.xclient.message_type  = message;
    reply.xclient.format        = 32;
    reply.xclient.data.l[0]     = (long)window->window;
    reply.xclient.data.l[1]     = data1;
    reply.xclient.data.l[2]     = data2;
    reply.xclient.data.l[4]     = data4;
    XSendEvent(window->display, window->xdnd_source, False, NoEventMask, &reply);
    XFlush(window->display);
}

static bool alice_x_dnd_offers_files(alice_window *window, const XClientMessageEvent *message) {
    unsigned long index;

    if (!(message->data.l[1] & 1)) {
        for (index = 2; index < 5; ++index) {
            if ((Atom)message->data.l[index] == window->uri_list)
                return true;
        }
        return false;
    }

    {
        Atom actual_type;
        int actual_format;
        unsigned long count = 0, remaining;
        unsigned char *data = NULL;
        bool found = false;

        if (XGetWindowProperty(
                window->display,(Window)message->data.l[0], window->xdnd_type_list,
                0, 1024, False, XA_ATOM, &actual_type, &actual_format, &count, &remaining, &data
            ) == Success && data && actual_type == XA_ATOM && actual_format == 32
        ) {
            const Atom *types = (const Atom *)data;
            for (index = 0; index < count; ++index) {
                if (types[index] == window->uri_list)
                    found = true;
            }
        }
        if (data)
            XFree(data);
        return found;
    }
}

static int alice_hex_value(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static void alice_x_dnd_emit_uri(alice_window *window, const char *uri, size_t length) {
    static const char prefix[] = "file://";
    size_t in = 0, out = 0;
    char *path;

    if (length < sizeof(prefix) - 1 || memcmp(uri, prefix, sizeof(prefix) - 1) != 0)
        return;
    uri += sizeof(prefix) - 1;
    length -= sizeof(prefix) - 1;

    // skip the host, which is empty for most local files
    while (in < length && uri[in] != '/')
        ++in;
    if (in >= length)
        return;

    path = (char *)ALICE_MALLOC(length - in + 1u);
    if (!path)
        return;
    while (in < length) {
        int high = -1, low = -1;
        if (uri[in] == '%' && in + 2 < length) {
            high = alice_hex_value(uri[in + 1]);
            low  = alice_hex_value(uri[in + 2]);
        }
        if (high >= 0 && low >= 0) {
            path[out++] = (char)(high * 16 + low);
            in += 3;
        } else {
            path[out++] = uri[in++];
        }
    }
    path[out] = '\0';

    alice_emit_drop(window, path, window->xdnd_x, window->xdnd_y);
    ALICE_FREE(path);
}

static void alice_x_dnd_parse(alice_window *window, const char *text, size_t length) {
    size_t start = 0;
    while (start < length) {
        size_t end = start;
        while (end < length && text[end] != '\r' && text[end] != '\n' && text[end] != '\0')
            ++end;
        if (end > start && text[start] != '#')
            alice_x_dnd_emit_uri(window, text + start, end - start);
        start = end + 1;
    }
}

static void alice_x_dnd_enter(alice_window *window, const XClientMessageEvent *message) {
    int version = (int)(((unsigned long)message->data.l[1] >> 24) & 0xFFu);

    alice_x_dnd_reset(window);
    window->xdnd_source  = (Window)message->data.l[0];
    window->xdnd_version = version > 5 ? 5 : version;
    window->xdnd_accept  = alice_x_dnd_offers_files(window, message);
}

static void alice_x_dnd_position(alice_window *window, const XClientMessageEvent *message) {
    Window child;
    int root_x, root_y, x = 0, y = 0;

    if ((Window)message->data.l[0] != window->xdnd_source)
        return;

    root_x = (int)(((unsigned long)message->data.l[2] >> 16) & 0xFFFFu);
    root_y = (int)((unsigned long)message->data.l[2] & 0xFFFFu);
    XTranslateCoordinates(
        window->display, RootWindow(window->display, window->screen), window->window,
        root_x, root_y, &x, &y, &child
    );
    window->xdnd_x = x;
    window->xdnd_y = y;

    alice_x_dnd_send(
        window, window->xdnd_status,
        window->xdnd_accept ? 1 : 0, 0,
        window->xdnd_accept ? (long)window->xdnd_action_copy : 0
    );
}

static void alice_x_dnd_drop(alice_window *window, const XClientMessageEvent *message) {
    if ((Window)message->data.l[0] != window->xdnd_source)
        return;

    if (window->xdnd_accept) {
        Time stamp = window->xdnd_version >= 1 ? (Time)message->data.l[2] : CurrentTime;
        XConvertSelection(
            window->display, window->xdnd_selection, window->uri_list,
            window->drop_property, window->window, stamp
        );
    } else {
        if (window->xdnd_version >= 2)
            alice_x_dnd_send(window, window->xdnd_finished, 0, 0, 0);
        alice_x_dnd_reset(window);
    }
}

static void alice_x_dnd_selection(alice_window *window, const XSelectionEvent *event) {
    Atom actual_type;
    int actual_format;
    unsigned long count = 0, remaining;
    unsigned char *data = NULL;
    bool success = false;

    if (event->selection != window->xdnd_selection || window->xdnd_source == 0)
        return;

    if (event->property == window->drop_property
    &&  XGetWindowProperty(
            window->display, window->window, window->drop_property,
            0, 65536, True, AnyPropertyType, &actual_type, &actual_format, &count, &remaining, &data
        ) == Success && data && actual_format == 8
    ) {
        alice_x_dnd_parse(window, (const char *)data, (size_t)count);
        success = true;
    }
    if (data)
        XFree(data);

    if (window->xdnd_version >= 2)
        alice_x_dnd_send(
            window, window->xdnd_finished,
            success ? 1 : 0, success ? (long)window->xdnd_action_copy : 0, 0
        );
    alice_x_dnd_reset(window);
}

static void alice_x_im_destroyed(XIM im, XPointer client, XPointer call) {
    alice_window *window = (alice_window *)client;
    (void)im; (void)call;
    window->im = NULL;
    window->ic = NULL;
}

static void alice_x_ic_destroyed(XIC ic, XPointer client, XPointer call) {
    alice_window *window = (alice_window *)client;
    (void)ic; (void)call;
    window->ic = NULL;
}

static void alice_x_emit_preedit(alice_window *window) {
    int count = window->preedit_length, index, offset = 0;
    int cursor_index = window->preedit_caret;
    int cursor = 0, select_start = 0, select_end = 0;
    bool in_target = false, seen_target = false;
    char *text = (char *)ALICE_MALLOC((size_t)count * 4u + 1u);

    if (!text)
        return;
    if (cursor_index < 0) cursor_index = 0;
    if (cursor_index > count) cursor_index = count;

    for (index = 0; index < count; ++index) {
        bool target = window->preedit[index].target;
        if (index == cursor_index)
            cursor = offset;
        if (target && !seen_target) {
            seen_target = in_target = true;
            select_start = offset;
        } else if (!target && in_target) {
            in_target = false;
            select_end = offset;
        }
        offset += alice_u8_encode(window->preedit[index].codepoint, text + offset);
    }
    if (cursor_index >= count)
        cursor = offset;
    if (in_target)
        select_end = offset;
    text[offset] = '\0';

    alice_emit_ime(window, text, cursor, select_start, seen_target ? select_end - select_start : 0);
    ALICE_FREE(text);
}

static int alice_x_preedit_start(XIC ic, XPointer client, XPointer call) {
    alice_window *window = (alice_window *)client;
    (void)ic; (void)call;
    window->preedit_length = 0;
    window->preedit_caret = 0;
    return -1;
}

static void alice_x_preedit_done(XIC ic, XPointer client, XPointer call) {
    alice_window *window = (alice_window *)client;
    (void)ic; (void)call;
    window->preedit_length = 0;
    window->preedit_caret = 0;
    alice_x_emit_preedit(window);
}

static void alice_x_preedit_caret(XIC ic, XPointer client, XPointer call) {
    alice_window *window = (alice_window *)client;
    XIMPreeditCaretCallbackStruct *caret = (XIMPreeditCaretCallbackStruct *)call;
    (void)ic;
    if (caret && caret->direction == XIMAbsolutePosition) {
        window->preedit_caret = caret->position;
        alice_x_emit_preedit(window);
    }
}

static void alice_x_preedit_draw(XIC ic, XPointer client, XPointer call) {
    alice_window *window = (alice_window *)client;
    XIMPreeditDrawCallbackStruct *draw = (XIMPreeditDrawCallbackStruct *)call;
    struct alice_x_preedit_char *inserted = NULL;
    int first, removed, count = 0, new_length, index;
    (void)ic;

    if (!draw)
        return;
    first   = draw->chg_first < 0 ? 0 : draw->chg_first;
    removed = draw->chg_length < 0 ? 0 : draw->chg_length;
    if (first > window->preedit_length)
        first = window->preedit_length;
    if (removed > window->preedit_length - first)
        removed = window->preedit_length - first;

    if (draw->text && draw->text->length > 0) {
        XIMText *source = draw->text;
        inserted = (struct alice_x_preedit_char *)
            ALICE_MALLOC((size_t)source->length * sizeof(*inserted));
        if (!inserted)
            return;
        if (source->encoding_is_wchar) {
            for (index = 0; index < (int)source->length && source->string.wide_char[index]; ++index)
                inserted[count++].codepoint = (uint32_t)source->string.wide_char[index];
        } else if (source->string.multi_byte) {
            const char *bytes = source->string.multi_byte;
            mbstate_t state;
            memset(&state, 0, sizeof(state));
            while (count < (int)source->length && *bytes) {
                wchar_t wide;
                size_t used = mbrtowc(&wide, bytes, MB_CUR_MAX, &state);
                if (used == (size_t)-1 || used == (size_t)-2 || used == 0)
                    break;
                inserted[count++].codepoint = (uint32_t)wide;
                bytes += used;
            }
        }
        for (index = 0; index < count; ++index) {
            inserted[index].target
            =   source->feedback
            &&  (source->feedback[index] & (XIMReverse | XIMHighlight)) != 0;
        }
    }

    new_length = window->preedit_length - removed + count;
    if (new_length > window->preedit_capacity) {
        int capacity = new_length < 64 ? 64 : new_length * 2;
        struct alice_x_preedit_char *grown = (struct alice_x_preedit_char *)
            ALICE_MALLOC((size_t)capacity * sizeof(*grown));
        if (!grown) {
            ALICE_FREE(inserted);
            return;
        }
        if (window->preedit_length > 0)
            memcpy(grown, window->preedit, (size_t)window->preedit_length * sizeof(*grown));
        ALICE_FREE(window->preedit);
        window->preedit = grown;
        window->preedit_capacity = capacity;
    }
    memmove(
        window->preedit + first + count, window->preedit + first + removed,
        (size_t)(window->preedit_length - first - removed) * sizeof(*window->preedit)
    );
    if (count > 0)
        memcpy(window->preedit + first, inserted, (size_t)count * sizeof(*inserted));
    window->preedit_length = new_length;
    window->preedit_caret = draw->caret;
    ALICE_FREE(inserted);
    alice_x_emit_preedit(window);
}

static void alice_x_create_input_context(alice_window *window) {
    XIMStyles *styles = NULL;
    XIMStyle callbacks_style = XIMPreeditCallbacks | XIMStatusNothing;
    XIMStyle plain_style     = XIMPreeditNothing   | XIMStatusNothing;
    bool has_callbacks = false, has_plain = false;
    unsigned long filter = 0;
    unsigned index;

    if (strcmp(setlocale(LC_CTYPE, NULL), "C") == 0)
        setlocale(LC_CTYPE, "");
    XSetLocaleModifiers("");

    window->im = XOpenIM(window->display, NULL, NULL, NULL);
    if (!window->im) {
        XSetLocaleModifiers("@im=none");
        window->im = XOpenIM(window->display, NULL, NULL, NULL);
    }
    if (!window->im)
        return;

    window->im_destroy_cb.client_data = (XPointer)window;
    window->im_destroy_cb.callback = (XIMProc)(void (*)(void))alice_x_im_destroyed;
    XSetIMValues(window->im, XNDestroyCallback, &window->im_destroy_cb, NULL);

    if (XGetIMValues(window->im, XNQueryInputStyle, &styles, NULL) != NULL || !styles) {
        XCloseIM(window->im);
        window->im = NULL;
        return;
    }
    for (index = 0; index < styles->count_styles; ++index) {
        if (styles->supported_styles[index] == callbacks_style) has_callbacks = true;
        if (styles->supported_styles[index] == plain_style)     has_plain = true;
    }
    XFree(styles);

    window->ic_callbacks[0].client_data = (XPointer)window;
    window->ic_callbacks[0].callback    = (XIMProc)(void (*)(void))alice_x_ic_destroyed;
    window->ic_callbacks[1].client_data = (XPointer)window;
    window->ic_callbacks[1].callback    = (XIMProc)(void (*)(void))alice_x_preedit_start;
    window->ic_callbacks[2].client_data = (XPointer)window;
    window->ic_callbacks[2].callback    = (XIMProc)(void (*)(void))alice_x_preedit_done;
    window->ic_callbacks[3].client_data = (XPointer)window;
    window->ic_callbacks[3].callback    = (XIMProc)(void (*)(void))alice_x_preedit_draw;
    window->ic_callbacks[4].client_data = (XPointer)window;
    window->ic_callbacks[4].callback    = (XIMProc)(void (*)(void))alice_x_preedit_caret;

    if (has_callbacks) {
        XVaNestedList list = XVaCreateNestedList(
            0,
            XNPreeditStartCallback, &window->ic_callbacks[1],
            XNPreeditDoneCallback,  &window->ic_callbacks[2],
            XNPreeditDrawCallback,  &window->ic_callbacks[3],
            XNPreeditCaretCallback, &window->ic_callbacks[4],
            NULL
        );
        window->ic = XCreateIC(
            window->im,
            XNInputStyle, callbacks_style,
            XNClientWindow, window->window,
            XNFocusWindow, window->window,
            XNPreeditAttributes, list,
            XNDestroyCallback, &window->ic_callbacks[0],
            NULL
        );
        XFree(list);
    }

    if (!window->ic && has_plain) {
        window->ic = XCreateIC(
            window->im,
            XNInputStyle, plain_style,
            XNClientWindow, window->window,
            XNFocusWindow, window->window,
            XNDestroyCallback, &window->ic_callbacks[0],
            NULL
        );
    }

    if (!window->ic) {
        XCloseIM(window->im);
        window->im = NULL;
        return;
    }

    if (XGetICValues(window->ic, XNFilterEvents, &filter, NULL) == NULL) {
        XSelectInput(window->display, window->window, window->event_mask | (long)filter);
    }
}

static void alice_x_update_ic_focus(alice_window *window) {
    if (!window->ic)
        return;
    if (window->text_input && window->has_focus)
        XSetICFocus(window->ic);
    else
        XUnsetICFocus(window->ic);
}

static void alice_x_place_spot(alice_window *window) {
    XPoint spot;
    XVaNestedList list;
    int x, y, w, h;

    if (!window->ic)
        return;
    alice_input_rect_pixels(window, &x, &y, &w, &h);
    spot.x = (short)x;
    spot.y = (short)(y + h);
    list = XVaCreateNestedList(0, XNSpotLocation, &spot, NULL);
    XSetICValues(window->ic, XNPreeditAttributes, list, NULL);
    XFree(list);
}

static void alice_x_press(alice_window *window, XKeyEvent *xkey, bool force_repeat) {
    int key = alice_x_key(alice_x_keysym(xkey));
    bool repeat = force_repeat || (key > 0 && key < ALICE_KEY_COUNT && window->keys[key]);
    bool emit_key = true;

    if (window->text_input) {
        char stack[64];
        char *buffer = stack, *heap = NULL;
        int length;
        KeySym symbol = NoSymbol;

        if (window->ic) {
            Status status = XLookupNone;
            length = Xutf8LookupString(window->ic, xkey, buffer, (int)sizeof(stack), &symbol, &status);
            if (status == XBufferOverflow) {
                heap = (char *)ALICE_MALLOC((size_t)length + 1u);
                buffer = heap;
                length = heap
                    ? Xutf8LookupString(window->ic, xkey, heap, length, &symbol, &status)
                    : 0;
                if (!heap)
                    status = XLookupNone;
            }
            if (status == XLookupChars || status == XLookupBoth)
                alice_emit_text_utf8(window, buffer, (size_t)length);
            if (status == XLookupChars)
                emit_key = false;
        } else {
            int index;
            length = XLookupString(xkey, stack, (int)sizeof(stack), &symbol, NULL);
            for (index = 0; index < length; ++index)
                alice_emit_text(window, (unsigned char)stack[index]);
            if (length == 0 && (symbol & 0xFF000000ul) == 0x01000000ul)
                alice_emit_text(window, (uint32_t)(symbol & 0x00FFFFFFul));
        }
        ALICE_FREE(heap);
    }
    if (emit_key)
        alice_emit_key(window, key, true, repeat);
}

static int alice_x_lowest_bit(unsigned long mask) {
    int shift = 0;
    while (mask && !(mask & 1ul)) {
        mask >>= 1;
        ++shift;
    }
    return shift;
}

#if defined(ALICE_X11_SHM)

static int alice_x_shm_failed;

static int alice_x_shm_error_handler(Display *display, XErrorEvent *error) {
    (void)display;
    (void)error;
    alice_x_shm_failed = 1;
    return 0;
}

static void alice_x_release_shm(Display *display, XImage *image, XShmSegmentInfo *info) {
    XShmDetach(display, info);
    XSync(display, False);
    shmdt(info->shmaddr);
    image->data = NULL;
    XDestroyImage(image);
}

static XImage *alice_x_create_shm_image(alice_window *window, int width, int height, XShmSegmentInfo *info) {
    XImage *image;
    int (*old_handler)(Display *, XErrorEvent *);

    if (!XShmQueryExtension(window->display))
        return NULL;

    image = XShmCreateImage(
        window->display, DefaultVisual(window->display, window->screen),
        (unsigned)DefaultDepth(window->display, window->screen), ZPixmap, NULL, info,
        (unsigned)width, (unsigned)height
    );
    if (!image)
        return NULL;

    info->shmid = shmget(IPC_PRIVATE, (size_t)image->bytes_per_line * (size_t)height, IPC_CREAT | 0600);
    if (info->shmid < 0) {
        XDestroyImage(image);
        return NULL;
    }
    info->shmaddr = image->data = (char *)shmat(info->shmid, NULL, 0);
    info->readOnly = False;
    if (info->shmaddr == (char *)-1) {
        shmctl(info->shmid, IPC_RMID, NULL);
        image->data = NULL;
        XDestroyImage(image);
        return NULL;
    }

    alice_x_shm_failed = 0;
    old_handler = XSetErrorHandler(alice_x_shm_error_handler);
    XShmAttach(window->display, info);
    XSync(window->display, False);
    XSetErrorHandler(old_handler);

    shmctl(info->shmid, IPC_RMID, NULL);

    if (alice_x_shm_failed) {
        shmdt(info->shmaddr);
        image->data = NULL;
        XDestroyImage(image);
        return NULL;
    }
    return image;
}

#endif

static void alice_x_free_image(alice_window *window) {
    if (window->image) {
#if defined(ALICE_X11_SHM)
        if (window->use_shm) {
            alice_x_release_shm(window->display, window->image, &window->shm);
            window->use_shm = false;
            window->shm_pending = false;
        } else
#endif
        {
            ALICE_FREE(window->image_data);
            window->image->data = NULL;
            XDestroyImage(window->image);
        }
        window->image_data = NULL;
        window->image = NULL;
    }
    ALICE_FREE(window->column_map);
    window->column_map = NULL;
}

static bool alice_x_resize_image(alice_window *window, int width, int height) {
    XImage *image = NULL;
    char *data = NULL;
    int *columns;
    int x;
    bool shared = false;
#if defined(ALICE_X11_SHM)
    XShmSegmentInfo shm;
    memset(&shm, 0, sizeof(shm));
#endif

    if (width <= 0 || height <= 0)
        return false;

#if defined(ALICE_X11_SHM)
    image = alice_x_create_shm_image(window, width, height, &shm);
    shared = image != NULL;
#endif
    if (!image) {
        image = XCreateImage(
            window->display, DefaultVisual(window->display, window->screen),
            (unsigned)DefaultDepth(window->display, window->screen), ZPixmap, 0, NULL,
            (unsigned)width, (unsigned)height, 32, 0
        );
        if (!image)
            return false;
        data = (char *)ALICE_CALLOC((size_t)image->bytes_per_line, (size_t)height);
    }

    columns = (int *)ALICE_MALLOC((size_t)width * sizeof(int));
    if (!columns || (!shared && !data)) {
        ALICE_FREE(columns);
        ALICE_FREE(data);
#if defined(ALICE_X11_SHM)
        if (shared) {
            alice_x_release_shm(window->display, image, &shm);
            return false;
        }
#endif
        XDestroyImage(image);
        return false;
    }
    if (!shared)
        image->data = data;

    alice_x_free_image(window);
    window->image = image;
    window->image_data = data;
    window->column_map = columns;
    window->image_width = width;
    window->image_height = height;
#if defined(ALICE_X11_SHM)
    window->shm = shm;
    window->use_shm = shared;
    if (shared) image->obdata = (char *)&window->shm;
#endif
    for (x = 0; x < width; ++x) {
        columns[x] = alice_to_framebuffer(x, window->surface.width, width);
    }

    return true;
}

static bool alice_x_setup_format(alice_window *window) {
    unsigned long one = 1;
    bool host_little = *(const unsigned char *)&one == 1;
    int index;

    window->channel_mask[0] = window->image->red_mask;
    window->channel_mask[1] = window->image->green_mask;
    window->channel_mask[2] = window->image->blue_mask;
    for (index = 0; index < 3; ++index) {
        if (window->channel_mask[index] == 0) {
            return false;
        }
        window->channel_shift[index] = alice_x_lowest_bit(window->channel_mask[index]);
    }

    window->fast_format
    =   window->image->bits_per_pixel == 32
    &&  window->channel_mask[0] == 0xFF0000ul
    &&  window->channel_mask[1] == 0x00FF00ul
    &&  window->channel_mask[2] == 0x0000FFul
    &&  (window->image->byte_order == LSBFirst) == host_little;
    return true;
}

static unsigned long alice_x_pack(const alice_window *window, uint32_t color) {
    unsigned long value = 0;
    int index;
    for (index = 0; index < 3; ++index) {
        unsigned long c8 = (color >> (16 - 8 * index)) & 0xFFu;
        unsigned long max = window->channel_mask[index] >> window->channel_shift[index];
        value |= (c8 * max / 255ul) << window->channel_shift[index];
    }

    return value;
}

static void alice_x_fill_fast(alice_window *window) {
    alice_fill_scaled(
        window, window->image->data, (size_t)window->image->bytes_per_line,
        window->image_width, window->image_height, window->column_map
    );
}

static void alice_x_fill_slow(alice_window *window) {
    XImage *img = window->image;

    int y;
    for (y = 0; y < window->image_height; ++y) {
        int source_y = alice_to_framebuffer(y, window->surface.height, window->image_height);
        const uint32_t *source_pixels = window->surface.pixels + (size_t)source_y * (size_t)window->surface.width;

        int x;
        for (x = 0; x < window->image_width; ++x) {
            XPutPixel(img, x, y, alice_x_pack(window, source_pixels[window->column_map[x]]));
        }
    }
}

static bool alice_x_uses_shm(const alice_window *window) {
#if defined(ALICE_X11_SHM)
    return window->use_shm;
#else
    (void)window;
    return false;
#endif
}

static void alice_x_present(alice_window *window) {
    XImage *img = window->image;
    bool direct = false;

    if (!window->display || !window->window || !img)
        return;

#if defined(ALICE_X11_SHM)
    if (window->shm_pending) {
        XSync(window->display, False);
        window->shm_pending = false;
    }
#endif

    if (!window->fast_format) {
        alice_x_fill_slow(window);
    } else if (!alice_x_uses_shm(window)
           &&  window->image_width == window->surface.width && window->image_height == window->surface.height
           &&  img->bytes_per_line == window->surface.pitch
    ) {
        img->data = (char *)window->surface.pixels;
        direct = true;
    } else {
        alice_x_fill_fast(window);
    }

#if defined(ALICE_X11_SHM)
    if (window->use_shm) {
        XShmPutImage(
            window->display, window->window, window->gc, img, 0, 0, window->view_x, window->view_y,
            (unsigned)window->image_width, (unsigned)window->image_height, False
        );
        window->shm_pending = true;
    } else
#endif
    {
        XPutImage(
            window->display, window->window, window->gc, img, 0, 0, window->view_x, window->view_y,
            (unsigned)window->image_width, (unsigned)window->image_height
        );
    }
    if (direct)
        img->data = window->image_data;
    XFlush(window->display);
}

static void alice_x_apply_title(alice_window *window, const char *title) {
    int length = (int)strlen(title);

    Xutf8SetWMProperties(window->display, window->window, title, title, NULL, 0, NULL, NULL, NULL);
    XChangeProperty(
        window->display, window->window, window->net_wm_name, window->utf8_string, 8,
        PropModeReplace, (const unsigned char *)title, length
    );
    XChangeProperty(
        window->display, window->window, window->net_wm_icon_name, window->utf8_string, 8,
        PropModeReplace, (const unsigned char *)title, length
    );
}

static void alice_x_set_fixed_size(alice_window *window, int width, int height) {
    XSizeHints hints;
    memset(&hints, 0, sizeof(hints));
    hints.flags = PMinSize | PMaxSize;
    hints.min_width = hints.max_width = width;
    hints.min_height = hints.max_height = height;
    XSetWMNormalHints(window->display, window->window, &hints);
}

static void alice_x_set_free_size(alice_window *window) {
    XSizeHints hints;
    memset(&hints, 0, sizeof(hints));
    hints.flags = PMinSize | PMaxSize;
    hints.min_width = hints.min_height = 1;
    hints.max_width = hints.max_height = ALICE_MAX_WINDOW_SIDE;
    XSetWMNormalHints(window->display, window->window, &hints);
}

static void alice_x_sync_fullscreen(alice_window *window) {
    Atom actual_type;
    int actual_format;
    unsigned long count = 0, remaining, index;
    unsigned char *data = NULL;
    bool fullscreen = false;

    if (XGetWindowProperty(
            window->display, window->window, window->net_wm_state, 0, 1024, False, XA_ATOM,
            &actual_type, &actual_format, &count, &remaining, &data
        ) == Success && data && actual_type == XA_ATOM && actual_format == 32
    ) {
        const long *atoms = (const long *)data;
        for (index = 0; index < count; ++index) {
            if ((Atom)atoms[index] == window->net_wm_fullscreen)
                fullscreen = true;
        }
    }
    if (data)
        XFree(data);

    if (fullscreen != window->fullscreen) {
        window->fullscreen = fullscreen;
        if (!fullscreen && !window->resizable && window->windowed_width > 0)
            alice_x_set_fixed_size(window, window->windowed_width, window->windowed_height);
    }
}

static void alice_backend_destroy(alice_window *window) {
    alice_x_free_image(window);
    if (window->ic)
        XDestroyIC(window->ic);
    if (window->im)
        XCloseIM(window->im);
    window->ic = NULL;
    window->im = NULL;
    ALICE_FREE(window->preedit);
    window->preedit = NULL;

    if (window->display) {
        int cursor_index;
        for (cursor_index = 0; cursor_index < (int)ALICE_CURSOR_COUNT; ++cursor_index) {
            if (window->cursors[cursor_index])
                XFreeCursor(window->display, window->cursors[cursor_index]);
            window->cursors[cursor_index] = 0;
        }
        
        if (window->blank_cursor)
            XFreeCursor(window->display, window->blank_cursor);
        window->blank_cursor = 0;
        if (window->gc)
            XFreeGC(window->display, window->gc);
        if (window->window)
            XDestroyWindow(window->display, window->window);
        XCloseDisplay(window->display);
    }
    window->gc = NULL;
    window->window = 0;
    window->display = NULL;
}

static bool alice_backend_create(alice_window *window, const alice_config *config) {
    unsigned width = (unsigned)window->client_width, height = (unsigned)window->client_height;
    const char *title = config->title ? config->title : "Alice";
    Bool supported = False;
    long events
    =   ExposureMask
    |   KeyPressMask
    |   KeyReleaseMask
    |   ButtonPressMask
    |   ButtonReleaseMask
    |   PointerMotionMask
    |   StructureNotifyMask
    |   FocusChangeMask
    |   PropertyChangeMask;

    window->display = XOpenDisplay(NULL);
    if (!window->display)
        return false;
    window->screen = DefaultScreen(window->display);

    window->window = XCreateSimpleWindow(
        window->display, RootWindow(window->display, window->screen),
        0, 0, width, height, 0,
        BlackPixel(window->display, window->screen),
        BlackPixel(window->display, window->screen)
    );
    if (!window->window) return false;

    window->net_wm_state      = XInternAtom(window->display, "_NET_WM_STATE", False);
    window->net_wm_fullscreen = XInternAtom(window->display, "_NET_WM_STATE_FULLSCREEN", False);
    window->net_wm_name       = XInternAtom(window->display, "_NET_WM_NAME", False);
    window->net_wm_icon_name  = XInternAtom(window->display, "_NET_WM_ICON_NAME", False);
    window->utf8_string       = XInternAtom(window->display, "UTF8_STRING", False);
    window->clipboard_atom      = XInternAtom(window->display, "CLIPBOARD", False);
    window->clipboard_targets   = XInternAtom(window->display, "TARGETS", False);
    window->clipboard_text_atom = XInternAtom(window->display, "TEXT", False);
    window->clipboard_incr      = XInternAtom(window->display, "INCR", False);
    window->clipboard_property  = XInternAtom(window->display, "ALICE_CLIPBOARD", False);
    alice_x_apply_title(window, title);
    window->event_mask = events;
    XSelectInput(window->display, window->window, events);

    window->wm_protocols = XInternAtom(window->display, "WM_PROTOCOLS", False);
    window->wm_delete = XInternAtom(window->display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(window->display, window->window, &window->wm_delete, 1);

    window->xdnd_aware       = XInternAtom(window->display, "XdndAware", False);
    window->xdnd_enter       = XInternAtom(window->display, "XdndEnter", False);
    window->xdnd_position    = XInternAtom(window->display, "XdndPosition", False);
    window->xdnd_status      = XInternAtom(window->display, "XdndStatus", False);
    window->xdnd_leave       = XInternAtom(window->display, "XdndLeave", False);
    window->xdnd_drop        = XInternAtom(window->display, "XdndDrop", False);
    window->xdnd_finished    = XInternAtom(window->display, "XdndFinished", False);
    window->xdnd_selection   = XInternAtom(window->display, "XdndSelection", False);
    window->xdnd_type_list   = XInternAtom(window->display, "XdndTypeList", False);
    window->xdnd_action_copy = XInternAtom(window->display, "XdndActionCopy", False);
    window->uri_list         = XInternAtom(window->display, "text/uri-list", False);
    window->drop_property    = XInternAtom(window->display, "ALICE_DROP", False);
    {
        Atom xdnd_version = 5;
        XChangeProperty(
            window->display, window->window, window->xdnd_aware, XA_ATOM, 32,
            PropModeReplace, (unsigned char *)&xdnd_version, 1
        );
    }

    window->windowed_width  = (int)width;
    window->windowed_height = (int)height;
    if (!window->resizable)
        alice_x_set_fixed_size(window, (int)width, (int)height);

    window->detectable_repeat = XkbSetDetectableAutoRepeat(window->display, True, &supported) && supported;

    window->gc = XCreateGC(window->display, window->window, 0, NULL);
    if (!window->gc || !alice_x_resize_image(window, window->view_w, window->view_h) || !alice_x_setup_format(window))
        return false;

    alice_x_create_input_context(window);

    XMapWindow(window->display, window->window);
    XFlush(window->display);
    return true;
}

#define ALICE_X_CLIPBOARD_TIMEOUT_MS 1000u

static char *alice_x_latin1_to_utf8(const char *text, size_t length) {
    char *out;
    size_t index, used = 0;

    if (length > SIZE_MAX / 2u - 1u)
        return NULL;
    out = (char *)ALICE_MALLOC(length * 2u + 1u);
    if (!out)
        return NULL;
    for (index = 0; index < length; ++index) {
        unsigned char c = (unsigned char)text[index];
        if (c < 0x80u) {
            out[used++] = (char)c;
        } else {
            out[used++] = (char)(0xC0u | (c >> 6));
            out[used++] = (char)(0x80u | (c & 0x3Fu));
        }
    }
    out[used] = '\0';
    return out;
}

static char *alice_x_utf8_to_latin1(const char *text, size_t *out_length) {
    size_t length = strlen(text), index = 0, used = 0;
    char *out = (char *)ALICE_MALLOC(length + 1u);

    if (!out)
        return NULL;
    while (index < length) {
        unsigned char c = (unsigned char)text[index++];
        uint32_t codepoint = c;
        int more = 0;

        if      (c >= 0xF0u && c < 0xF8u) { codepoint = c & 0x07u; more = 3; }
        else if (c >= 0xE0u)              { codepoint = c & 0x0Fu; more = 2; }
        else if (c >= 0xC0u)              { codepoint = c & 0x1Fu; more = 1; }
        else if (c >= 0x80u)              { codepoint = 0xFFFFFFFFu; }

        for (; more > 0; --more) {
            if (index >= length || ((unsigned char)text[index] & 0xC0u) != 0x80u) {
                codepoint = 0xFFFFFFFFu;
                break;
            }
            codepoint = (codepoint << 6) | ((unsigned char)text[index++] & 0x3Fu);
        }
        out[used++] = codepoint < 256u ? (char)codepoint : '?';
    }
    *out_length = used;
    return out;
}

static void alice_x_clipboard_request(alice_window *window, const XSelectionRequestEvent *request) {
    XSelectionEvent reply;
    Atom property = request->property ? request->property : request->target;

    memset(&reply, 0, sizeof(reply));
    reply.type      = SelectionNotify;
    reply.display   = request->display;
    reply.requestor = request->requestor;
    reply.selection = request->selection;
    reply.target    = request->target;
    reply.property  = None;
    reply.time      = request->time;

    if (request->selection == window->clipboard_atom && window->clipboard_text) {
        if (request->target == window->clipboard_targets) {
            Atom targets[4];
            targets[0] = window->clipboard_targets;
            targets[1] = window->utf8_string;
            targets[2] = XA_STRING;
            targets[3] = window->clipboard_text_atom;
            XChangeProperty(
                window->display, request->requestor, property, XA_ATOM, 32,
                PropModeReplace, (unsigned char *)targets, 4
            );
            reply.property = property;
        } else if (request->target == window->utf8_string || request->target == window->clipboard_text_atom) {
            XChangeProperty(
                window->display, request->requestor, property, window->utf8_string, 8,
                PropModeReplace, (const unsigned char *)window->clipboard_text,
                (int)strlen(window->clipboard_text)
            );
            reply.property = property;
        } else if (request->target == XA_STRING) {
            size_t length = 0;
            char *latin1 = alice_x_utf8_to_latin1(window->clipboard_text, &length);
            if (latin1) {
                XChangeProperty(
                    window->display, request->requestor, property, XA_STRING, 8,
                    PropModeReplace, (const unsigned char *)latin1, (int)length
                );
                ALICE_FREE(latin1);
                reply.property = property;
            }
        }
    }

    XSendEvent(window->display, request->requestor, False, NoEventMask, (XEvent *)&reply);
    XFlush(window->display);
}

static Bool alice_x_clipboard_notify_pred(Display *display, XEvent *event, XPointer arg) {
    const alice_window *window = (const alice_window *)arg;
    (void)display;

    return event->type == SelectionNotify
        && event->xselection.requestor == window->window
        && event->xselection.selection == window->clipboard_atom;
}

static Bool alice_x_clipboard_chunk_pred(Display *display, XEvent *event, XPointer arg) {
    const alice_window *window = (const alice_window *)arg;
    (void)display;
    return event->type == PropertyNotify
        && event->xproperty.window == window->window
        && event->xproperty.atom   == window->clipboard_property
        && event->xproperty.state  == PropertyNewValue;
}

static bool alice_x_clipboard_wait(alice_window *window, Bool (*predicate)(Display *, XEvent *, XPointer), XEvent *event) {
    uint64_t deadline = alice_time() + ALICE_X_CLIPBOARD_TIMEOUT_MS;

    for (;;) {
        if (XCheckIfEvent(window->display, event, predicate, (XPointer)window))
            return true;
        if (alice_time() >= deadline)
            return false;
        alice_sleep(1);
    }
}

static char *alice_x_clipboard_read_property(alice_window *window, Atom *type, size_t *length) {
    Atom actual_type = None;
    int actual_format = 0;
    unsigned long count = 0, remaining = 0;
    unsigned char *data = NULL;
    char *copy = NULL;

    *length = 0;
    *type = None;
    if (XGetWindowProperty(
            window->display, window->window, window->clipboard_property,
            0, LONG_MAX, True, AnyPropertyType,
            &actual_type, &actual_format, &count, &remaining, &data
        ) != Success
    )   return NULL;

    *type = actual_type;
    if (data && actual_format == 8) {
        copy = (char *)ALICE_MALLOC((size_t)count + 1u);
        if (copy) {
            memcpy(copy, data, (size_t)count);
            copy[count] = '\0';
            *length = (size_t)count;
        }
    }
    if (data)
        XFree(data);
    return copy;
}

static char *alice_x_clipboard_fetch(alice_window *window, Atom target, size_t *length) {
    XEvent event;
    Atom type = None;
    char *data, *result = NULL;
    size_t used = 0, capacity = 0;

    *length = 0;
    XDeleteProperty(window->display, window->window, window->clipboard_property);
    XConvertSelection(
        window->display, window->clipboard_atom, target,
        window->clipboard_property, window->window, CurrentTime
    );
    XFlush(window->display);

    if (!alice_x_clipboard_wait(window, alice_x_clipboard_notify_pred, &event)
    ||  event.xselection.property == None
    )   return NULL;

    data = alice_x_clipboard_read_property(window, &type, length);
    if (type != window->clipboard_incr)
        return data;

    for (;;) {
        size_t chunk_length;
        char *chunk;

        if (!alice_x_clipboard_wait(window, alice_x_clipboard_chunk_pred, &event))
            break;
        chunk = alice_x_clipboard_read_property(window, &type, &chunk_length);
        if (!chunk) {
            if (type == None)
                continue;
            break;
        }
        if (chunk_length == 0) {
            ALICE_FREE(chunk);
            if (!result)
                result = (char *)ALICE_CALLOC(1u, 1u);
            *length = used;
            return result;
        }
        if (used + chunk_length + 1u > capacity) {
            size_t wanted = capacity * 2u;
            char *bigger;
            if (wanted < used + chunk_length + 1u)
                wanted = used + chunk_length + 1u;
            bigger = (char *)ALICE_MALLOC(wanted);
            if (!bigger) {
                ALICE_FREE(chunk);
                break;
            }
            if (result)
                memcpy(bigger, result, used);
            ALICE_FREE(result);
            result = bigger;
            capacity = wanted;
        }
        memcpy(result + used, chunk, chunk_length);
        used += chunk_length;
        result[used] = '\0';
        ALICE_FREE(chunk);
    }
    ALICE_FREE(result);
    return NULL;
}

static bool alice_backend_clipboard_set(alice_window *window, const char *text) {
    long limit;
    char *copy;

    if (!window->display || !window->window)
        return false;

    limit = (long)(XExtendedMaxRequestSize(window->display)
        ? XExtendedMaxRequestSize(window->display)
        : XMaxRequestSize(window->display)) * 4 - 1024;
    if (limit <= 0 || strlen(text) > (size_t)limit)
        return false;

    copy = alice_copy_string(text);
    if (!copy)
        return false;

    XSetSelectionOwner(window->display, window->clipboard_atom, window->window, CurrentTime);
    if (XGetSelectionOwner(window->display, window->clipboard_atom) != window->window) {
        ALICE_FREE(copy);
        return false;
    }
    ALICE_FREE(window->clipboard_text);
    window->clipboard_text = copy;
    XFlush(window->display);
    return true;
}

static char *alice_backend_clipboard_get(alice_window *window) {
    Window owner;
    size_t length;
    char *text;

    if (!window->display || !window->window)
        return NULL;
    owner = XGetSelectionOwner(window->display, window->clipboard_atom);
    if (owner == None)
        return NULL;
    if (owner == window->window)
        return window->clipboard_text ? alice_copy_string(window->clipboard_text) : NULL;

    text = alice_x_clipboard_fetch(window, window->utf8_string, &length);
    if (!text) {
        char *latin1 = alice_x_clipboard_fetch(window, XA_STRING, &length);
        if (latin1) {
            text = alice_x_latin1_to_utf8(latin1, length);
            ALICE_FREE(latin1);
        }
    }
    return text;
}

static void alice_backend_text_input(alice_window *window, bool active) {
    if (!window->display || !window->ic)
        return;
    if (!active) {
        char *reset = XmbResetIC(window->ic);
        if (reset)
            XFree(reset);
        window->preedit_length = 0;
        window->preedit_caret = 0;
    } else {
        alice_x_place_spot(window);
    }
    alice_x_update_ic_focus(window);
    XFlush(window->display);
}

static void alice_backend_text_rect(alice_window *window) {
    if (!window->display || !window->ic)
        return;
    alice_x_place_spot(window);
    XFlush(window->display);
}

static void alice_backend_pump(alice_window *window) {
    while (window->display && XPending(window->display) > 0) {
        XEvent event_data;
        XNextEvent(window->display, &event_data);
        if (XFilterEvent(&event_data, None))
            continue;

        switch (event_data.type) {
        case ClientMessage: {
            Atom message = event_data.xclient.message_type;

            if (message == window->wm_protocols) {
                if ((Atom)event_data.xclient.data.l[0] == window->wm_delete)
                    alice_emit_quit(window);
            } else if (message == window->xdnd_enter) {
                alice_x_dnd_enter(window, &event_data.xclient);
            } else if (message == window->xdnd_position) {
                alice_x_dnd_position(window, &event_data.xclient);
            } else if (message == window->xdnd_leave) {
                alice_x_dnd_reset(window);
            } else if (message == window->xdnd_drop) {
                alice_x_dnd_drop(window, &event_data.xclient);
            }
            break;
        }

        case SelectionRequest:
            alice_x_clipboard_request(window, &event_data.xselectionrequest);
            break;

        case SelectionClear:
            if (event_data.xselectionclear.selection == window->clipboard_atom) {
                ALICE_FREE(window->clipboard_text);
                window->clipboard_text = NULL;
            }
            break;

        case SelectionNotify:
            alice_x_dnd_selection(window, &event_data.xselection);
            break;

        case DestroyNotify:
            window->window = 0;
            alice_emit_quit(window);
            break;

        case Expose:
            if (event_data.xexpose.count == 0)
                alice_x_present(window);
            break;

        case ConfigureNotify: {
            bool size_changed
            =   event_data.xconfigure.width  != window->client_width
            ||  event_data.xconfigure.height != window->client_height;

            alice_emit_resize(window, event_data.xconfigure.width, event_data.xconfigure.height);
            if (window->view_w != window->image_width || window->view_h != window->image_height)
                alice_x_resize_image(window, window->view_w, window->view_h);
            if (size_changed)
                XClearWindow(window->display, window->window); // repaint the borders black
            break;
        }

        case KeyPress:
            alice_x_press(window, &event_data.xkey, false);
            break;

        case KeyRelease: {
            int key = alice_x_key(alice_x_keysym(&event_data.xkey));

            if (!window->detectable_repeat && XPending(window->display) > 0) {
                XEvent next;
                XPeekEvent(window->display, &next);
                if (next.type == KeyPress
                &&  next.xkey.time == event_data.xkey.time
                &&  next.xkey.keycode == event_data.xkey.keycode
                ) {
                    XNextEvent(window->display, &next);
                    if (!XFilterEvent(&next, None))
                        alice_x_press(window, &next.xkey, true);
                    break;
                }
            }
            alice_emit_key(window, key, false, false);
            break;
        }

        case MotionNotify:
            alice_emit_mouse_move(window, event_data.xmotion.x, event_data.xmotion.y);
            break;

        case ButtonPress:
            if (event_data.xbutton.button == Button4 || event_data.xbutton.button == Button5)
                alice_emit_wheel(
                    window, event_data.xbutton.button == Button4 ? 1 : -1,
                    event_data.xbutton.x, event_data.xbutton.y
                );
            else if (alice_x_button(event_data.xbutton.button))
                alice_emit_button(
                    window, alice_x_button(event_data.xbutton.button), true,
                    event_data.xbutton.x, event_data.xbutton.y
                );
            break;

        case ButtonRelease:
            if (alice_x_button(event_data.xbutton.button))
                alice_emit_button(
                    window, alice_x_button(event_data.xbutton.button), false,
                    event_data.xbutton.x, event_data.xbutton.y
                );
            break;

        case FocusIn:
            window->has_focus = true;
            alice_x_update_ic_focus(window);
            break;

        case FocusOut:
            window->has_focus = false;
            alice_x_update_ic_focus(window);
            alice_release_all(window);
            break;

        case PropertyNotify:
            if (event_data.xproperty.window == window->window
            &&  event_data.xproperty.atom == window->net_wm_state
            )   alice_x_sync_fullscreen(window);
            break;

        default:
            break;
        }
    }
}

static void alice_backend_present(alice_window *window) {
    alice_x_present(window);
}

static bool alice_backend_set_title(alice_window *window, const char *title) {
    if (!window->display || !window->window)
        return false;
    alice_x_apply_title(window, title);
    XFlush(window->display);
    return true;
}

static bool alice_backend_set_fullscreen(alice_window *window, bool fullscreen) {
    XEvent event;

    if (!window->display || !window->window)
        return false;

    if (!window->resizable) {
        if (fullscreen) {
            window->windowed_width  = window->client_width;
            window->windowed_height = window->client_height;
            alice_x_set_free_size(window);
        } else {
            alice_x_set_fixed_size(window, window->windowed_width, window->windowed_height);
        }
    }

    memset(&event, 0, sizeof(event));
    event.xclient.type          = ClientMessage;
    event.xclient.window        = window->window;
    event.xclient.message_type  = window->net_wm_state;
    event.xclient.format        = 32;
    event.xclient.data.l[0]     = fullscreen ? 1 : 0;
    event.xclient.data.l[1]     = (long)window->net_wm_fullscreen;
    event.xclient.data.l[3]     = 1;
    if (!XSendEvent(
            window->display, RootWindow(window->display, window->screen), False,
            SubstructureNotifyMask | SubstructureRedirectMask, &event
    )) return false;

    XFlush(window->display);
    return true;
}

static bool alice_backend_apply_cursor(alice_window *window) {
    static const unsigned shapes[ALICE_CURSOR_COUNT] = {
        XC_left_ptr, XC_xterm, XC_crosshair, XC_hand2, XC_watch, XC_fleur
    };
    Cursor cursor;

    if (!window->display || !window->window)
        return true;

    if (window->cursor_hidden) {
        if (!window->blank_cursor) {
            static const char empty[1] = { 0 };
            XColor black;
            Pixmap pixmap = XCreateBitmapFromData(window->display, window->window, empty, 1, 1);
            if (!pixmap)
                return false;
            memset(&black, 0, sizeof(black));
            window->blank_cursor = XCreatePixmapCursor(window->display, pixmap, pixmap, &black, &black, 0, 0);
            XFreePixmap(window->display, pixmap);
            if (!window->blank_cursor)
                return false;
        }
        cursor = window->blank_cursor;
    } else {
        if (!window->cursors[window->cursor_shape]) {
            window->cursors[window->cursor_shape]
                = XCreateFontCursor(window->display, shapes[window->cursor_shape]);
            if (!window->cursors[window->cursor_shape])
                return false;
        }
        cursor = window->cursors[window->cursor_shape];
    }

    XDefineCursor(window->display, window->window, cursor);
    XFlush(window->display);
    return true;
}

static bool alice_backend_warp_mouse(alice_window *window, int pixel_x, int pixel_y) {
    Window focus, root_return, child_return;
    int revert, root_x, root_y, window_x, window_y;
    unsigned int mask;

    if (!window->display || !window->window)
        return false;

    XGetInputFocus(window->display, &focus, &revert);
    if (focus != window->window) {
        if (focus != PointerRoot
        ||  !XQueryPointer(
                window->display, window->window, &root_return, &child_return,
                &root_x, &root_y, &window_x, &window_y, &mask
            )
        ||  window_x < 0 || window_y < 0
        ||  window_x >= window->client_width || window_y >= window->client_height
        )   return false;
    }

    XWarpPointer(window->display, None, window->window, 0, 0, 0, 0, pixel_x, pixel_y);
    XFlush(window->display);
    return true;
}

static bool alice_backend_resize(alice_window *window) {
    int *columns;
    int x;

    if (!window->display || !window->image)
        return true;

    if (window->view_w != window->image_width || window->view_h != window->image_height) {
        if (!alice_x_resize_image(window, window->view_w, window->view_h))
            return false;
    } else {
        columns = (int *)ALICE_MALLOC((size_t)window->image_width * sizeof(int));
        if (!columns)
            return false;
        for (x = 0; x < window->image_width; ++x)
            columns[x] = alice_to_framebuffer(x, window->surface.width, window->image_width);
        ALICE_FREE(window->column_map);
        window->column_map = columns;
    }

    if (window->window)
        XClearWindow(window->display, window->window);
    return true;
}

static int alice_backend_file_dialog(
    alice_window *window, alice_dialog_kind kind, bool multiple,
    const alice_file_dialog *options, char ***paths
) {
    *paths = NULL;
    if (!window->display || !window->window)
        return 0;

    return alice_posix_file_dialog(window, kind, multiple, options,
        (unsigned long)window->window, ConnectionNumber(window->display), paths);
}

#elif defined(ALICE_BACKEND_SDL2)

static const struct { SDL_Keycode key_symbol; int key; } alice_sdl_key_table[] = {
    { SDLK_ESCAPE,      ALICE_KEY_ESCAPE },         { SDLK_RETURN,      ALICE_KEY_ENTER },
    { SDLK_KP_ENTER,    ALICE_KEY_ENTER },          { SDLK_TAB,         ALICE_KEY_TAB },
    { SDLK_BACKSPACE,   ALICE_KEY_BACKSPACE },      { SDLK_INSERT,      ALICE_KEY_INSERT },
    { SDLK_DELETE,      ALICE_KEY_DELETE },         { SDLK_RIGHT,       ALICE_KEY_RIGHT },
    { SDLK_LEFT,        ALICE_KEY_LEFT },           { SDLK_DOWN,        ALICE_KEY_DOWN },
    { SDLK_UP,          ALICE_KEY_UP },             { SDLK_PAGEUP,      ALICE_KEY_PAGE_UP },
    { SDLK_PAGEDOWN,    ALICE_KEY_PAGE_DOWN },      { SDLK_HOME,        ALICE_KEY_HOME },
    { SDLK_END,         ALICE_KEY_END },            { SDLK_CAPSLOCK,    ALICE_KEY_CAPS_LOCK },
    { SDLK_SCROLLLOCK,  ALICE_KEY_SCROLL_LOCK },    { SDLK_NUMLOCKCLEAR,ALICE_KEY_NUM_LOCK },
    { SDLK_PRINTSCREEN, ALICE_KEY_PRINT_SCREEN },   { SDLK_PAUSE,       ALICE_KEY_PAUSE },
    { SDLK_LSHIFT,      ALICE_KEY_LEFT_SHIFT },     { SDLK_RSHIFT,      ALICE_KEY_RIGHT_SHIFT },
    { SDLK_LCTRL,       ALICE_KEY_LEFT_CTRL },      { SDLK_RCTRL,       ALICE_KEY_RIGHT_CTRL },
    { SDLK_LALT,        ALICE_KEY_LEFT_ALT },       { SDLK_RALT,        ALICE_KEY_RIGHT_ALT },
    { SDLK_LGUI,        ALICE_KEY_LEFT_SUPER },     { SDLK_RGUI,        ALICE_KEY_RIGHT_SUPER },
    { SDLK_KP_0, '0' },     { SDLK_KP_PERIOD,   '.' },  { SDLK_KP_PLUS,     '+' },
    { SDLK_KP_MINUS, '-' }, { SDLK_KP_MULTIPLY, '*' },  { SDLK_KP_DIVIDE,   '/' }
};

static int alice_sdl_key(SDL_Keycode key_symbol) {
    size_t index;

    if (key_symbol >= 'a' && key_symbol <= 'z')
        return (int)(key_symbol - 'a' + 'A');
    if (key_symbol >= ' ' && key_symbol <= '~')
        return (int)key_symbol;
    if (key_symbol >= SDLK_F1 && key_symbol <= SDLK_F12)
        return ALICE_KEY_F1 + (int)(key_symbol - SDLK_F1);
    if (key_symbol >= SDLK_KP_1 && key_symbol <= SDLK_KP_9)
        return '1' + (int)(key_symbol - SDLK_KP_1);

    for (index = 0; index < sizeof(alice_sdl_key_table) / sizeof(alice_sdl_key_table[0]); ++index)
        if (alice_sdl_key_table[index].key_symbol == key_symbol)
            return alice_sdl_key_table[index].key;
    return ALICE_KEY_UNKNOWN;
}

static void alice_backend_destroy(alice_window *window) {
    int cursor_index;
    for (cursor_index = 0; cursor_index < (int)ALICE_CURSOR_COUNT; ++cursor_index) {
        if (window->cursors[cursor_index])
            SDL_FreeCursor(window->cursors[cursor_index]);
        window->cursors[cursor_index] = NULL;
    }
    if (window->cursor_hidden && window->video_initialised) {
        SDL_ShowCursor(SDL_ENABLE);
        window->cursor_hidden = false;
    }
    if (window->texture)
        SDL_DestroyTexture(window->texture);
    if (window->renderer)
        SDL_DestroyRenderer(window->renderer);
    if (window->window)
        SDL_DestroyWindow(window->window);
    if (window->video_initialised)
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
    window->texture = NULL;
    window->renderer = NULL;
    window->window = NULL;
    window->video_initialised = false;
}

static bool alice_backend_create(alice_window *window, const alice_config *config) {
    Uint32 flags = SDL_WINDOW_SHOWN | (window->resizable ? SDL_WINDOW_RESIZABLE : 0);
    int client_width, client_height;

#if defined(SDL_HINT_IME_SHOW_UI)
    SDL_SetHint(SDL_HINT_IME_SHOW_UI, "1");
#endif
#if defined(SDL_HINT_IME_SUPPORT_EXTENDED_TEXT)
    SDL_SetHint(SDL_HINT_IME_SUPPORT_EXTENDED_TEXT, "1");
#endif

    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0)
        return false;
    window->video_initialised = true;

    window->window = SDL_CreateWindow(
        config->title ? config->title : "Alice",
        SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
        window->client_width, window->client_height, flags
    );
    if (!window->window) return false;

    window->window_id = SDL_GetWindowID(window->window);
    window->renderer = SDL_CreateRenderer(window->window, -1, 0);
    if (!window->renderer) return false;

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    window->texture = SDL_CreateTexture(
        window->renderer, SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING, window->surface.width, window->surface.height
    );
    if (!window->texture) return false;

    SDL_GetWindowSize(window->window, &client_width, &client_height);
    window->client_width = client_width;
    window->client_height = client_height;
    alice_update_viewport(window);
    return true;
}

static void alice_backend_present(alice_window *window) {
    if (!window->texture)
        return;
    SDL_UpdateTexture(window->texture, NULL, window->surface.pixels, window->surface.pitch);
    SDL_RenderClear(window->renderer);
    {
        SDL_Rect destination_pixels;
        destination_pixels.x = window->view_x;
        destination_pixels.y = window->view_y;
        destination_pixels.w = window->view_w;
        destination_pixels.h = window->view_h;
        SDL_RenderCopy(window->renderer, window->texture, NULL, &destination_pixels);
    }
    SDL_RenderPresent(window->renderer);
}

static bool alice_backend_set_title(alice_window *window, const char *title) {
    if (!window->window)
        return false;
    SDL_SetWindowTitle(window->window, title);
    return true;
}

static bool alice_backend_set_fullscreen(alice_window *window, bool fullscreen) {
    if (!window->window)
        return false;
    return SDL_SetWindowFullscreen(window->window, fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0) == 0;
}

static bool alice_backend_apply_cursor(alice_window *window) {
    static const SDL_SystemCursor shapes[ALICE_CURSOR_COUNT] = {
        SDL_SYSTEM_CURSOR_ARROW, SDL_SYSTEM_CURSOR_IBEAM, SDL_SYSTEM_CURSOR_CROSSHAIR,
        SDL_SYSTEM_CURSOR_HAND, SDL_SYSTEM_CURSOR_WAIT, SDL_SYSTEM_CURSOR_SIZEALL
    };
    SDL_Cursor **slot = &window->cursors[window->cursor_shape];

    if (!window->window)
        return true;

    if (window->cursor_hidden) {
        SDL_ShowCursor(SDL_DISABLE);
        return true;
    }

    if (!*slot) {
        *slot = SDL_CreateSystemCursor(shapes[window->cursor_shape]);
        if (!*slot)
            return false;
    }
    SDL_SetCursor(*slot);
    SDL_ShowCursor(SDL_ENABLE);
    return true;
}

static void alice_backend_text_rect(alice_window *window) {
    SDL_Rect rect;
    int x, y, w, h;
    if (!window->window)
        return;
    alice_input_rect_pixels(window, &x, &y, &w, &h);
    rect.x = x; rect.y = y; rect.w = w; rect.h = h;
    SDL_SetTextInputRect(&rect);
}

static void alice_backend_text_input(alice_window *window, bool active) {
    if (!window->window)
        return;
    if (active) {
        alice_backend_text_rect(window);
        SDL_StartTextInput();
    } else {
        SDL_StopTextInput();
    }
}

static int alice_sdl_char_to_byte(const char *text, int chars) {
    const unsigned char *at = (const unsigned char *)text;
    while (chars > 0 && *at) {
        uint32_t codepoint;
        at += alice_u8_next(at, 4, &codepoint);
        --chars;
    }
    return (int)((const char *)at - text);
}

static void alice_sdl_emit_edit(alice_window *window, const char *text, int start, int length) {
    int from = alice_sdl_char_to_byte(text, start);
    int to = alice_sdl_char_to_byte(text, start + (length > 0 ? length : 0));
    alice_emit_ime(window, text, from, from, to - from);
}

static bool alice_backend_warp_mouse(alice_window *window, int pixel_x, int pixel_y) {
    if (!window->window || !(SDL_GetWindowFlags(window->window) & SDL_WINDOW_INPUT_FOCUS))
        return false;
    SDL_WarpMouseInWindow(window->window, pixel_x, pixel_y);
    return true;
}

static bool alice_backend_resize(alice_window *window) {
    SDL_Texture *texture;

    if (!window->renderer || !window->texture)
        return true;

    texture = SDL_CreateTexture(
        window->renderer, SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING, window->surface.width, window->surface.height
    );
    if (!texture)
        return false;

    SDL_DestroyTexture(window->texture);
    window->texture = texture;
    return true;
}

static void alice_backend_pump(alice_window *window) {
    SDL_Event event_data;
    while (SDL_PollEvent(&event_data)) {
        switch (event_data.type) {
        case SDL_QUIT:
            alice_emit_quit(window);
            break;

        case SDL_WINDOWEVENT:
            if (event_data.window.windowID != window->window_id)
                break;
            if (event_data.window.event == SDL_WINDOWEVENT_CLOSE)
                alice_emit_quit(window);
            else if (event_data.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
                alice_emit_resize(window, event_data.window.data1, event_data.window.data2);
            else if (event_data.window.event == SDL_WINDOWEVENT_EXPOSED)
                alice_backend_present(window);
            else if (event_data.window.event == SDL_WINDOWEVENT_FOCUS_LOST)
                alice_release_all(window);
            break;

        case SDL_KEYDOWN:
            alice_emit_key(window, alice_sdl_key(event_data.key.keysym.sym), true, event_data.key.repeat != 0);
            break;

        case SDL_KEYUP:
            alice_emit_key(window, alice_sdl_key(event_data.key.keysym.sym), false, false);
            break;

        case SDL_TEXTINPUT:
            if (event_data.text.windowID == window->window_id)
                alice_emit_text_utf8(window, event_data.text.text, strlen(event_data.text.text));
            break;

        case SDL_TEXTEDITING:
            if (event_data.edit.windowID == window->window_id)
                alice_sdl_emit_edit(window, event_data.edit.text, event_data.edit.start, event_data.edit.length);
            break;

#if SDL_VERSION_ATLEAST(2, 0, 22)
        case SDL_TEXTEDITING_EXT:
            if (event_data.editExt.windowID == window->window_id && event_data.editExt.text)
                alice_sdl_emit_edit(window, event_data.editExt.text, event_data.editExt.start, event_data.editExt.length);
            SDL_free(event_data.editExt.text);
            break;
#endif

        case SDL_MOUSEMOTION:
            alice_emit_mouse_move(window, event_data.motion.x, event_data.motion.y);
            break;

        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEBUTTONUP:
            if (event_data.button.button >= 1 && event_data.button.button <= ALICE_MOUSE_X2)
                alice_emit_button(
                    window, (int)event_data.button.button, event_data.type == SDL_MOUSEBUTTONDOWN,
                    event_data.button.x, event_data.button.y
                );
            break;

        case SDL_DROPFILE:
            if (event_data.drop.file) {
                if (event_data.drop.windowID == window->window_id) {
                    int mx, my;
                    SDL_GetMouseState(&mx, &my);
                    alice_emit_drop(window, event_data.drop.file, mx, my);
                }
                SDL_free(event_data.drop.file);
            }
            break;

        case SDL_MOUSEWHEEL: {
            int mx, my;
            SDL_GetMouseState(&mx, &my);
            if (event_data.wheel.y != 0)
                alice_emit_wheel(window, event_data.wheel.y, mx, my);
            break;
        }

        default:
            break;
        }
    }
}

static bool alice_backend_clipboard_set(alice_window *window, const char *text) {
    (void)window;
    return SDL_SetClipboardText(text) == 0;
}

static char *alice_backend_clipboard_get(alice_window *window) {
    char *sdl_text, *copy;
    (void)window;
    if (!SDL_HasClipboardText())
        return NULL;
    sdl_text = SDL_GetClipboardText();
    if (!sdl_text)
        return NULL;
    copy = alice_copy_string(sdl_text);
    SDL_free(sdl_text);
    return copy;
}

static int alice_backend_file_dialog(
    alice_window *window, alice_dialog_kind kind, bool multiple,
    const alice_file_dialog *options, char ***paths
) {
#if defined(_WIN32)
    (void)window;
    return alice_win_file_dialog(NULL, kind, multiple, options, paths);
#else
    return alice_posix_file_dialog(window, kind, multiple, options, 0, -1, paths);
#endif
}

#elif defined(ALICE_BACKEND_EMSCRIPTEN)

enum {
    ALICE_WEB_KEY_DOWN = 1,
    ALICE_WEB_KEY_UP,
    ALICE_WEB_MOVE,
    ALICE_WEB_BUTTON_DOWN,
    ALICE_WEB_BUTTON_UP,
    ALICE_WEB_WHEEL,
    ALICE_WEB_TEXT,
    ALICE_WEB_IME,
    ALICE_WEB_DROP,
    ALICE_WEB_RELEASE
};

#define ALICE_WEB_TABLE_SIZE 33

EM_JS_DEPS(alice_web_deps, "$UTF8ToString,$stringToUTF8,$lengthBytesUTF8,$FS");

EM_JS(int, alice_web_init, (const char *selector, int width, int height, int resizable, const int *table), {
    if (Module["aliceWeb"]) {
        return 0;
    }
    if (typeof window === "undefined" || typeof document === "undefined") {
        return 0;
    }

    var key_table = [];
    for (var index = 0; index < 33; index++) {
        key_table.push(HEAP32[(table >>> 2) + index]);
    }

    var canvas = null;
    var canvas_created = false;
    try {
        canvas = document.querySelector(UTF8ToString(selector));
    } catch (e) {
        canvas = null;
    }
    if (!canvas && Module["canvas"] && Module["canvas"].getContext) {
        canvas = Module["canvas"];
    }
    if (!canvas) {
        canvas = document.createElement("canvas");
        canvas.id = "canvas";
        document.body.appendChild(canvas);
        canvas_created = true;
    }
    if (!canvas.getContext) {
        return 0;
    }

    var context = null;
    try {
        context = canvas.getContext("2d", { alpha: false });
    } catch (e) {
        context = null;
    }
    if (!context) {
        if (canvas_created) {
            document.body.removeChild(canvas);
        }
        return 0;
    }

    var offscreen_canvas = document.createElement("canvas");
    var offscreen_context = offscreen_canvas.getContext("2d");
    if (!offscreen_context) {
        if (canvas_created) {
            document.body.removeChild(canvas);
        }
        return 0;
    }

    var state = {
        canvas: canvas,
        context: context,
        offscreen_canvas: offscreen_canvas,
        offscreen_context: offscreen_context,
        image_data: null,
        pixel_view: null,
        offscreen_width: 0,
        offscreen_height: 0,
        event_queue: [],
        initial_width: width,
        initial_height: height,
        resizable: !!resizable,
        canvas_created: canvas_created,
        mouse_buttons: 0,
        wheel_remainder: 0,
        clipboard_text: "",
        text_input_active: false,
        composing: false,
        key_event_received: false,
        fullscreen_pending: false,
        fullscreen_requested: false,
        event_listeners: [],
        text_area: null,
        saved_styles: {
            touch: canvas.style.touchAction,
            image: canvas.style.imageRendering,
            outline: canvas.style.outline,
            cursor: canvas.style.cursor,
            width: canvas.style.width,
            height: canvas.style.height,
            display: canvas.style.display,
            margin: document.body.style.margin,
            overflow: document.body.style.overflow
        }
    };
    Module["aliceWeb"] = state;

    canvas.width = width;
    canvas.height = height;
    canvas.style.width = width + "px";
    canvas.style.height = height + "px";
    canvas.style.touchAction = "none";
    canvas.style.imageRendering = "pixelated";
    canvas.style.outline = "none";
    if (state.resizable) {
        document.body.style.margin = "0";
        document.body.style.overflow = "hidden";
        canvas.style.display = "block";
    }

    var on = function(target, name, fn, opts) {
        target.addEventListener(name, fn, opts);
        state.event_listeners.push([target, name, fn, opts]);
    };
    var push = function(ev) {
        var event_queue = state.event_queue;
        if (ev[0] === 3 && event_queue.length && event_queue[event_queue.length - 1][0] === 3) {
            event_queue[event_queue.length - 1] = ev;
            return;
        }
        event_queue.push(ev);
    };

    var special_key_names = [
        "Escape", "Enter", "Tab", "Backspace", "Insert", "Delete",
        "ArrowRight", "ArrowLeft", "ArrowDown", "ArrowUp",
        "PageUp", "PageDown", "Home", "End",
        "CapsLock", "ScrollLock", "NumLock", "PrintScreen", "Pause"
    ];
    var punctuation_key_codes = {
        Space: 32,
        Minus: 45,
        Equal: 61,
        BracketLeft: 91,
        BracketRight: 93,
        Backslash: 92,
        Semicolon: 59,
        Quote: 39,
        Backquote: 96,
        Comma: 44,
        Period: 46,
        Slash: 47
    };

    var get_key_code = function(e) {
        var k = e.key || "";
        var right = e.location === 2 ? 1 : 0;
        var i = special_key_names.indexOf(k);
        if (i >= 0) {
            return key_table[i];
        }
        if (k === "Shift") {
            return key_table[20 + right];
        }
        if (k === "Control") {
            return key_table[22 + right];
        }
        if (k === "Alt") {
            return key_table[24 + right];
        }
        if (k === "AltGraph") {
            return key_table[25];
        }
        if (k === "Meta" || k === "OS") {
            return key_table[26 + right];
        }
        if (k.length >= 2 && k.length <= 3 && k.charAt(0) === "F") {
            var f = parseInt(k.substring(1), 10);
            if (f >= 1 && f <= 12) {
                return key_table[19] + f - 1;
            }
        }
        if (k.length === 1) {
            var c = k.charCodeAt(0);
            if (c >= 97 && c <= 122) {
                return c - 32;
            }
            if (c >= 65 && c <= 90) {
                return c;
            }
            if (!e.shiftKey && c >= 32 && c <= 126) {
                return c;
            }
        }
        var code = e.code || "";
        if (code.length === 4 && code.indexOf("Key") === 0) {
            return code.charCodeAt(3);
        }
        if (code.length === 6 && (code.indexOf("Digit") === 0 || code.indexOf("Numpad") === 0)) {
            return code.charCodeAt(5);
        }
        if (code.length === 7 && code.indexOf("Numpad") === 0) {
            return code.charCodeAt(6);
        }
        if (punctuation_key_codes[code]) {
            return punctuation_key_codes[code];
        }
        return 0;
    };
    var is_altgr = function(e) {
        return !!(e.getModifierState && e.getModifierState("AltGraph"));
    };
    var is_printable_key = function(e) {
        var k = e.key || "";
        if (Array.from(k).length !== 1) {
            return false;
        }
        return (!e.ctrlKey && !e.metaKey) || is_altgr(e);
    };
    var is_our_target = function(e) {
        var t = e.target;
        if (t === state.text_area) {
            return true;
        }
        if (t && (
            t.tagName === "INPUT"
        ||  t.tagName === "TEXTAREA"
        ||  t.tagName === "SELECT"
        ||  t.isContentEditable
        )) {
            return false;
        }
        return true;
    };
    var should_prevent_default = function(e, key) {
        if (!key || e.ctrlKey || e.metaKey) {
            return false;
        }
        if (e.key === "F5" || e.key === "F11" || e.key === "F12") {
            return false;
        }
        if (state.text_input_active && is_printable_key(e)) {
            return false;
        }
        return true;
    };

    on(window, "keydown", function(e) {
        if (!is_our_target(e)) {
            return;
        }
        if (e.isComposing || e.keyCode === 229) {
            return;
        }
        var key = get_key_code(e);
        state.key_event_received = true;
        if (should_prevent_default(e, key)) {
            e.preventDefault();
        }
        push([1, key, e.repeat ? 1 : 0, 0]);
    });
    on(window, "keyup", function(e) {
        if (!is_our_target(e)) {
            return;
        }
        state.key_event_received = false;
        if (e.isComposing || e.keyCode === 229) {
            return;
        }
        var key = get_key_code(e);
        if (should_prevent_default(e, key)) {
            e.preventDefault();
        }
        push([2, key, 0, 0]);

        if (e.key === "Meta") {
            push([10, 0, 0, 0]);
        }
    });
    on(window, "blur", function() {
        push([10, 0, 0, 0]); 
    });
    on(document, "visibilitychange", function() {
        if (document.hidden) {
            push([10, 0, 0, 0]);
        }
    });

    var get_pointer_position = function(e) {
        var r = canvas.getBoundingClientRect();
        var sx = r.width > 0 ? canvas.width / r.width : 1;
        var sy = r.height > 0 ? canvas.height / r.height : 1;
        return [Math.floor((e.clientX - r.left) * sx) | 0, Math.floor((e.clientY - r.top) * sy) | 0];
    };

    var update_mouse_buttons = function(e, p) {
        var now = e.buttons | 0;
        var was = state.mouse_buttons;
        if (now === was) {
            return;
        }
        for (var bit = 0; bit < 5; bit++) {
            var m = 1 << bit;
            if ((now & m) !== (was & m)) {
                push([(now & m) ? 4 : 5, key_table[28 + bit], p[0], p[1]]);
            }
        }
        state.mouse_buttons = now;
    };
    on(canvas, "pointerdown", function(e) {
        if (!e.isPrimary) {
            return;
        }
        try {
            canvas.setPointerCapture(e.pointerId);
        } catch (e) {
        }
        var p = get_pointer_position(e);
        push([3, p[0], p[1], 0]);
        update_mouse_buttons(e, p);
    });
    on(canvas, "pointermove", function(e) {
        if (!e.isPrimary) {
            return;
        }
        var p = get_pointer_position(e);
        update_mouse_buttons(e, p);
        push([3, p[0], p[1], 0]);
    });
    var handle_pointer_end = function(e) {
        if (!e.isPrimary) {
            return;
        }
        update_mouse_buttons(e, get_pointer_position(e));
    };
    on(canvas, "pointerup", handle_pointer_end);
    on(canvas, "pointercancel", handle_pointer_end);
    on(canvas, "mousedown", function(e) {
        e.preventDefault();
        window.focus();
        if (state.text_input_active && state.text_area) {
            state.text_area.focus({ preventScroll: true });
        }
    });
    on(canvas, "contextmenu", function(e) {
        e.preventDefault(); 
    });
    on(canvas, "wheel_remainder", function(e) {
        e.preventDefault();
        var d = e.deltaMode === 1 ? e.deltaY / 3 : (e.deltaMode === 2 ? e.deltaY * 10 : e.deltaY / 100);
        state.wheel_remainder -= d;
        var n = state.wheel_remainder < 0 ? Math.ceil(state.wheel_remainder) : Math.floor(state.wheel_remainder);
        if (n !== 0) {
            state.wheel_remainder -= n;
            var p = get_pointer_position(e);
            push([6, n, p[0], p[1]]);
        }
    }, { passive: false });

    on(canvas, "dragover", function(e) {
        e.preventDefault();
        if (e.dataTransfer) {
            e.dataTransfer.dropEffect = "copy";
        }
    });
    on(canvas, "drop", function(e) {
        e.preventDefault();
        var files = e.dataTransfer ? e.dataTransfer.files : null;
        if (!files || typeof FS === "undefined") {
            return;
        }
        var p = get_pointer_position(e);
        try {
            FS.mkdir("/dropped");
        } catch (e) {
        }
        Array.prototype.forEach.call(files, function(f) {
            f.arrayBuffer().then(function(buf) {
                var path = "/dropped/" + f.name.split("/").join("_").split(String.fromCharCode(92)).join("_");
                FS.writeFile(path, new Uint8Array(buf));
                push([9, p[0], p[1], 0, path]);
            });
        });
    });

    var text_area = document.createElement("textarea");
    text_area.setAttribute("autocomplete", "offscreen_canvas");
    text_area.setAttribute("autocorrect", "offscreen_canvas");
    text_area.setAttribute("autocapitalize", "offscreen_canvas");
    text_area.setAttribute("spellcheck", "false");
    text_area.setAttribute("aria-hidden", "true");
    text_area.tabIndex = -1;
    text_area.style.cssText
    =   "position:fixed;left:0;top:0;width:1px;height:1px;margin:0;padding:0;border:0;"
    +   "outline:none;resize:none;overflow:hidden;opacity:0;pointer-events:none;font-size:16px;display:none;";
    document.body.appendChild(text_area);
    state.text_area = text_area;

    on(text_area, "compositionstart", function() {
        state.composing = true; 
    });

    on(text_area, "compositionupdate", function(e) {
        var t = e.data || "";
        push([8, lengthBytesUTF8(t), 0, 0, t]);
    });

    on(text_area, "compositionend", function(e) {
        state.composing = false;
        push([8, 0, 0, 0, ""]);
        if (e.data) {
            push([7, 0, 0, 0, e.data]);
        }
        text_area.value = "";
    });

    on(text_area, "beforeinput", function(e) {
        if (state.composing || e.isComposing) {
            return;
        }
        var had = state.key_event_received;
        state.key_event_received = false;
        if (had) {
            return;
        }

        var k = 0;
        if (e.inputType === "deleteContentBackward") {
            k = key_table[3];
        }
        else if (e.inputType === "insertLineBreak") {
            k = key_table[1];
        }
        if (k) {
            push([1, k, 0, 0]); push([2, k, 0, 0]);
        }
    });
    on(text_area, "input", function(e) {
        var composing = state.composing || e.isComposing;
        var t = e.inputType || "";
        if (!composing && t === "insertText" && e.data) {
            push([7, 0, 0, 0, e.data]);
        }
        if (!composing) {
            text_area.value = "";
        }
    });


    on(document, "paste", function(e) {
        if (!is_our_target(e)) {
            return;
        }
        var d = e.clipboardData;
        if (d) {
            var t = d.getData("text/plain");
            if (typeof t === "string") {
                state.clipboard_text = t;
            }
        }
    });

    return 1;
});

EM_JS(void, alice_web_shutdown, (void), {
    var state = Module["aliceWeb"];
    if (!state) {
        return;
    }
    var d = document;
    if ((d.fullscreenElement || d.webkitFullscreenElement || null) === state.canvas) {
        try {
            (d.exitFullscreen || d.webkitExitFullscreen).call(d);
        } catch (e) {
        }
    }
    for (var i = 0; i < state.event_listeners.length; i++) {
        var l = state.event_listeners[i];
        l[0].removeEventListener(l[1], l[2], l[3]);
    }
    if (state.text_area && state.text_area.parentNode) {
        state.text_area.parentNode.removeChild(state.text_area);
    }
    var c = state.canvas;
    if (state.canvas_created) {
        if (c.parentNode) {
            c.parentNode.removeChild(c);
        }
    } else {
        c.style.touchAction = state.saved_styles.touch;
        c.style.imageRendering = state.saved_styles.image;
        c.style.outline = state.saved_styles.outline;
        c.style.cursor = state.saved_styles.cursor;
        c.style.width = state.saved_styles.width;
        c.style.height = state.saved_styles.height;
        c.style.display = state.saved_styles.display;
    }
    d.body.style.margin = state.saved_styles.margin;
    d.body.style.overflow = state.saved_styles.overflow;
    Module["aliceWeb"] = null;
});

EM_JS(int, alice_web_pop, (int *out, char *text, int cap), {
    var state = Module["aliceWeb"];
    if (!state || !state.event_queue.length) {
        return 0;
    }
    var ev = state.event_queue.shift();
    var o = out >>> 2;
    HEAP32[o] = ev[0];
    HEAP32[o + 1] = ev[1] | 0;
    HEAP32[o + 2] = ev[2] | 0;
    HEAP32[o + 3] = ev[3] | 0;
    if (cap > 0) {
        if (typeof ev[4] === "string") {
            stringToUTF8(ev[4], text, cap);
        } else {
            HEAP8[text] = 0;
        }
    }
    return ev[0];
});

EM_JS(int, alice_web_layout, (int *size), {
    var state = Module["aliceWeb"];
    if (!state) {
        return 0;
    }
    var d = document;
    var real = (d.fullscreenElement || d.webkitFullscreenElement || null) === state.canvas;
    var fs = state.fullscreen_pending ? state.fullscreen_requested : real;
    var w = state.initial_width;
    var h = state.initial_height;
    if (state.resizable || real) {
        w = window.innerWidth | 0; h = window.innerHeight | 0;
    }
    if (w < 1) {
        w = 1;
    }
    if (h < 1) {
        h = 1;
    }
    var c = state.canvas;
    if (c.width !== w || c.height !== h) {
        c.width = w; c.height = h;
    }
    var sw = w + "px";
    var sh = h + "px";
    if (c.style.width !== sw) {
        c.style.width = sw;
    }
    if (c.style.height !== sh) {
        c.style.height = sh;
    }
    HEAP32[size >>> 2] = w;
    HEAP32[(size >>> 2) + 1] = h;
    return fs ? 1 : 0;
});

EM_JS(void, alice_web_blit, (const unsigned int *pixels, int w, int h, int pitch, int vx, int vy, int vw, int vh), {
    var state = Module["aliceWeb"];
    if (!state || vw <= 0 || vh <= 0) {
        return;
    }
    if (state.offscreen_width !== w || state.offscreen_height !== h) {
        state.offscreen_canvas.width = w;
        state.offscreen_canvas.height = h;
        state.image_data = state.offscreen_context.createImageData(w, h);
        state.pixel_view = new Uint32Array(state.image_data.data.buffer);
        state.offscreen_width = w;
        state.offscreen_height = h;
    }
    var src = HEAPU32;
    var dst = state.pixel_view;
    var base = pixels >>> 2;
    var o = 0;
    for (var y = 0; y < h; y++) {
        var i = base + y * pitch;
        for (var x = 0; x < w; x++) {
            var p = src[i + x];
            dst[o++] = 0xFF000000 | ((p & 0xFF) << 16) | (p & 0xFF00) | ((p >>> 16) & 0xFF);
        }
    }
    state.offscreen_context.putImageData(state.image_data, 0, 0);
    var c = state.context;
    var cw = state.canvas.width;
    var ch = state.canvas.height;
    if (vx > 0 || vy > 0 || vx + vw < cw || vy + vh < ch) {
        c.fillStyle = "#000";
        c.fillRect(0, 0, cw, ch);
    }
    c.imageSmoothingEnabled = false;
    c.drawImage(state.offscreen_canvas, 0, 0, w, h, vx, vy, vw, vh);
});

#if defined(ALICE_WEB_ASYNC)

EM_ASYNC_JS(void, alice_web_frame_yield, (void), {
    await new Promise(function(resolve) {
        var done = false;
        var finish = function() {
            if (done) {
                return;
            }
            done = true;
            resolve();
        };
        requestAnimationFrame(finish);
        setTimeout(finish, 100);
    });
});
#endif

EM_JS(void, alice_web_set_title, (const char *title), {
    document.title = UTF8ToString(title);
});

EM_JS(int, alice_web_set_fullscreen, (int on), {
    var state = Module["aliceWeb"];
    if (!state) {
        return 0;
    }
    var d = document;
    var c = state.canvas;
    var cur = (d.fullscreenElement || d.webkitFullscreenElement || null) === c;
    if (!!on === cur) {
        return 1;
    }
    var p = null;
    try {
        if (on) {
            var rq = c.requestFullscreen || c.webkitRequestFullscreen;
            if (!rq) {
                return 0;
            }
            p = rq.call(c);
        } else {
            var ex = d.exitFullscreen || d.webkitExitFullscreen;
            if (!ex) {
                return 0;
            }
            p = ex.call(d);
        }
    } catch (e) {
        return 0;
    }
    state.fullscreen_requested = !!on;
    state.fullscreen_pending = true;
    var done = function() {
        state.fullscreen_pending = false;
    };
    if (p && p.then) {
        p.then(done, done);
    } else {
        setTimeout(done, 500);
    }
    return 1;
});

EM_JS(void, alice_web_set_cursor, (int shape, int hidden), {
    var state = Module["aliceWeb"];
    if (!state) {
        return;
    }
    var names = ["default", "text", "crosshair", "pointer", "wait", "move"];
    state.canvas.style.cursor = hidden ? "none" : (names[shape] || "default");
});

EM_JS(void, alice_web_text_input, (int active), {
    var state = Module["aliceWeb"];
    if (!state || !state.text_area) {
        return;
    }
    var text_area = state.text_area;
    state.composing = false;
    text_area.value = "";
    if (active) {
        state.text_input_active = true;
        text_area.style.display = "block";
        text_area.focus({ preventScroll: true });
    } else {
        state.text_input_active = false;
        text_area.blur();
        text_area.style.display = "none";
    }
});

EM_JS(void, alice_web_text_rect, (int x, int y, int w, int h), {
    var state = Module["aliceWeb"];
    if (!state || !state.text_area) {
        return;
    }
    var r = state.canvas.getBoundingClientRect();
    var sx = state.canvas.width > 0 ? r.width / state.canvas.width : 1;
    var sy = state.canvas.height > 0 ? r.height / state.canvas.height : 1;
    var st = state.text_area.style;
    st.left = (r.left + x * sx) + "px";
    st.top = (r.top + y * sy) + "px";
    st.width = Math.max(1, w * sx) + "px";
    st.height = Math.max(1, h * sy) + "px";
});

EM_JS(int, alice_web_clipboard_set, (const char *text), {
    var state = Module["aliceWeb"];
    if (!state) {
        return 0;
    }
    var clipboard_text = UTF8ToString(text);
    state.clipboard_text = clipboard_text;
    var legacy = function() {
        try {
            var fallback_text_area = document.createElement("textarea");
            fallback_text_area.value = clipboard_text;
            fallback_text_area.style.cssText = "position:fixed;left:0;top:0;opacity:0;";
            document.body.appendChild(fallback_text_area);
            fallback_text_area.focus();
            fallback_text_area.select();
            document.execCommand("copy");
            document.body.removeChild(fallback_text_area);
        } catch (e) {
        }
        if (state.text_input_active && state.text_area) {
            state.text_area.focus({ preventScroll: true });
        }
    };
    try {
        if (navigator.clipboard && navigator.clipboard.writeText) {
            navigator.clipboard.writeText(clipboard_text).catch(legacy);
            return 1;
        }
    } catch (e) {
    }
    legacy();
    return 1;
});

EM_JS(int, alice_web_clipboard_get, (char *buf, int cap), {
    var state = Module["aliceWeb"];
    if (!state) {
        return 0;
    }
    var clipboard_text = state.clipboard_text || "";
    if (buf && cap > 0) {
        stringToUTF8(clipboard_text, buf, cap);
    }
    return lengthBytesUTF8(clipboard_text);
});

static void alice_web_fill_table(int *t) {
    static const int named[19] = {
        ALICE_KEY_ESCAPE, ALICE_KEY_ENTER, ALICE_KEY_TAB, ALICE_KEY_BACKSPACE, ALICE_KEY_INSERT,
        ALICE_KEY_DELETE, ALICE_KEY_RIGHT, ALICE_KEY_LEFT, ALICE_KEY_DOWN, ALICE_KEY_UP,
        ALICE_KEY_PAGE_UP, ALICE_KEY_PAGE_DOWN, ALICE_KEY_HOME, ALICE_KEY_END, ALICE_KEY_CAPS_LOCK,
        ALICE_KEY_SCROLL_LOCK, ALICE_KEY_NUM_LOCK, ALICE_KEY_PRINT_SCREEN, ALICE_KEY_PAUSE
    };
    int i;
    for (i = 0; i < 19; ++i)
        t[i] = named[i];
    t[19] = ALICE_KEY_F1;
    t[20] = ALICE_KEY_LEFT_SHIFT;   t[21] = ALICE_KEY_RIGHT_SHIFT;
    t[22] = ALICE_KEY_LEFT_CTRL;    t[23] = ALICE_KEY_RIGHT_CTRL;
    t[24] = ALICE_KEY_LEFT_ALT;     t[25] = ALICE_KEY_RIGHT_ALT;
    t[26] = ALICE_KEY_LEFT_SUPER;   t[27] = ALICE_KEY_RIGHT_SUPER;
    t[28] = ALICE_MOUSE_LEFT;       t[29] = ALICE_MOUSE_RIGHT;
    t[30] = ALICE_MOUSE_MIDDLE;     t[31] = ALICE_MOUSE_X1;
    t[32] = ALICE_MOUSE_X2;
}

static void alice_web_blit_window(const alice_window *window) {
    alice_web_blit(
        window->surface.pixels, window->surface.width, window->surface.height,
        window->surface.pitch / (int)sizeof(uint32_t),
        window->view_x, window->view_y, window->view_w, window->view_h
    );
}

static void alice_backend_destroy(alice_window *window) {
    if (!window->web_open)
        return;
    alice_web_shutdown();
    window->web_open = false;
}

static bool alice_backend_create(alice_window *window, const alice_config *config) {
    int table[ALICE_WEB_TABLE_SIZE];
    int size[2];

    alice_web_fill_table(table);
    if (!alice_web_init(ALICE_EMSCRIPTEN_CANVAS, window->client_width, window->client_height, window->resizable, table))
        return false;
    window->web_open = true;

    if (config->title)
        alice_web_set_title(config->title);

    window->fullscreen = alice_web_layout(size) != 0;
    alice_emit_resize(window, size[0], size[1]);
    return true;
}

static void alice_backend_present(alice_window *window) {
    if (!window->web_open)
        return;
    alice_web_blit_window(window);
#if defined(ALICE_WEB_ASYNC)
    alice_web_frame_yield();
#endif
}

static bool alice_backend_resize(alice_window *window) {
    (void)window;
    return true;
}

static bool alice_backend_set_title(alice_window *window, const char *title) {
    if (!window->web_open)
        return false;
    alice_web_set_title(title);
    return true;
}

static bool alice_backend_set_fullscreen(alice_window *window, bool fullscreen) {
    if (!window->web_open)
        return false;
    return alice_web_set_fullscreen(fullscreen ? 1 : 0) != 0;
}

static bool alice_backend_apply_cursor(alice_window *window) {
    if (window->web_open)
        alice_web_set_cursor(window->cursor_shape, window->cursor_hidden ? 1 : 0);
    return true;
}

static bool alice_backend_warp_mouse(alice_window *window, int pixel_x, int pixel_y) {
    (void)window;
    (void)pixel_x;
    (void)pixel_y;
    return false;
}

static void alice_backend_text_rect(alice_window *window) {
    int x, y, w, h;
    if (!window->web_open)
        return;
    alice_input_rect_pixels(window, &x, &y, &w, &h);
    alice_web_text_rect(x, y, w, h);
}

static void alice_backend_text_input(alice_window *window, bool active) {
    if (!window->web_open)
        return;
    if (active)
        alice_backend_text_rect(window);
    alice_web_text_input(active ? 1 : 0);
}

static bool alice_backend_clipboard_set(alice_window *window, const char *text) {
    if (!window->web_open)
        return false;
    return alice_web_clipboard_set(text) != 0;
}

static char *alice_backend_clipboard_get(alice_window *window) {
    int length;
    char *copy;

    if (!window->web_open)
        return NULL;
    length = alice_web_clipboard_get(NULL, 0);
    if (length <= 0)
        return NULL;
    copy = (char *)ALICE_MALLOC((size_t)length + 1u);
    if (!copy)
        return NULL;
    alice_web_clipboard_get(copy, length + 1);
    return copy;
}

static void alice_backend_pump(alice_window *window) {
    int size[2];
    int info[4];
    char text[2048];
    int type;

    if (!window->web_open)
        return;

    window->fullscreen = alice_web_layout(size) != 0;
    if (size[0] > 0 && size[1] > 0
    &&  (size[0] != window->client_width || size[1] != window->client_height)
    ) {
        alice_emit_resize(window, size[0], size[1]);
        alice_web_blit_window(window);
    }

    while ((type = alice_web_pop(info, text, (int)sizeof(text))) != 0) {
        switch (type) {
        case ALICE_WEB_KEY_DOWN:
            alice_emit_key(window, info[1], true, info[2] != 0);
            break;

        case ALICE_WEB_KEY_UP:
            alice_emit_key(window, info[1], false, false);
            break;

        case ALICE_WEB_MOVE:
            alice_emit_mouse_move(window, info[1], info[2]);
            break;

        case ALICE_WEB_BUTTON_DOWN:
        case ALICE_WEB_BUTTON_UP:
            alice_emit_button(window, info[1], type == ALICE_WEB_BUTTON_DOWN, info[2], info[3]);
            break;

        case ALICE_WEB_WHEEL:
            if (info[1] != 0)
                alice_emit_wheel(window, info[1], info[2], info[3]);
            break;

        case ALICE_WEB_TEXT:
            alice_emit_text_utf8(window, text, strlen(text));
            break;

        case ALICE_WEB_IME:
            alice_emit_ime(window, text, info[1], info[2], info[3]);
            break;

        case ALICE_WEB_DROP:
            alice_emit_drop(window, text, info[1], info[2]);
            break;

        case ALICE_WEB_RELEASE:
            alice_release_all(window);
            break;

        default:
            break;
        }
    }
}

#if defined(ALICE_WEB_ASYNC)

EM_ASYNC_JS(int, alice_web_pick_files, (const char *accept, int multiple), {
    var state = Module["aliceWeb"];
    if (!state || typeof document === "undefined") {
        return 0;
    }
    state.picked = [];

    var input = document.createElement("input");
    input.type = "file";
    input.accept = UTF8ToString(accept);
    input.multiple = !!multiple;
    input.style.cssText = "position:fixed;left:-1000px;top:0;opacity:0;";
    document.body.appendChild(input);

    var files = await new Promise(function(resolve) {
        var done = false;
        var blurred = false;
        var on_blur = function() {
            blurred = true;
        };
        var finish = function() {
            if (done) {
                return;
            }
            done = true;
            window.removeEventListener("blur", on_blur);
            window.removeEventListener("focus", on_focus);
            resolve(input.files ? Array.prototype.slice.call(input.files) : []);
        };

        var on_focus = function() {
            if (blurred) {
                setTimeout(finish, 1000);
            }
        };
        window.addEventListener("blur", on_blur);
        window.addEventListener("focus", on_focus);
        input.addEventListener("change", finish);
        input.addEventListener("cancel", finish);
        input.click();
    });

    try {
        FS.mkdir("/picked");
    } catch (e) {
    }
    var paths = [];
    for (var index = 0; index < files.length; index++) {
        try {
            var data = await files[index].arrayBuffer();
            var path = "/picked/" + files[index].name.split("/").join("_").split(String.fromCharCode(92)).join("_");
            FS.writeFile(path, new Uint8Array(data));
            paths.push(path);
        } catch (e) {
        }
    }
    if (input.parentNode) {
        input.parentNode.removeChild(input);
    }
    state.picked = paths;
    if (state.text_input_active && state.text_area) {
        state.text_area.focus({ preventScroll: true });
    }
    return paths.length;
});

#endif

EM_JS(int, alice_web_picked_path, (int index, char *buf, int cap), {
    var state = Module["aliceWeb"];
    if (!state || !state.picked || index < 0 || index >= state.picked.length) {
        return 0;
    }
    var path = state.picked[index];
    if (buf && cap > 0) {
        stringToUTF8(path, buf, cap);
    }
    return lengthBytesUTF8(path);
});

static int alice_backend_file_dialog(
    alice_window *window, alice_dialog_kind kind, bool multiple,
    const alice_file_dialog *options, char ***paths
) {
    alice_path_list list;

    memset(&list, 0, sizeof(list));
    *paths = NULL;
#if defined(ALICE_WEB_ASYNC)
    if (window->web_open && kind == ALICE_DIALOG_OPEN) {
        char accept[1024];
        int index, count;

        accept[0] = 0;
        for (index = 0; options->filters && index < options->filter_count; ++index) {
            const char *cursor = options->filters[index].extensions ? options->filters[index].extensions : "";
            char token[64];

            while (alice_next_extension(&cursor, token, sizeof(token))) {
                size_t used = strlen(accept), length = strlen(token);

                if (token[0] == '*' && !token[1]) {
                    accept[0] = 0;
                    index = options->filter_count;
                    break;
                }
                if (used + length + 3u < sizeof(accept))
                    snprintf(accept + used, sizeof(accept) - used, "%s.%s", used ? "," : "", token);
            }
        }

        count = alice_web_pick_files(accept, multiple ? 1 : 0);
        for (index = 0; index < count; ++index) {
            int length = alice_web_picked_path(index, NULL, 0);
            char *path;

            if (length <= 0)
                continue;
            path = (char *)ALICE_MALLOC((size_t)length + 1u);
            if (!path)
                continue;
            alice_web_picked_path(index, path, length + 1);
            alice_path_list_push(&list, path);
        }
    }
#else
    (void)window; (void)kind; (void)multiple; (void)options;
#endif
    return alice_path_list_finish(&list, paths);
}

#endif /* backends */

////////////////////////////////////////////////////////////
//   Window   //////////////////////////////////////
////////////////////////////////////////////

static bool alice_surface_setup(alice_surface *surface, int width, int height) {
    memset(surface, 0, sizeof(*surface));
    if (width <= 0 || height <= 0
    ||  width > ALICE_MAX_WINDOW_SIDE
    ||  height > ALICE_MAX_WINDOW_SIDE
    ||  (size_t)width > SIZE_MAX / sizeof(uint32_t) / (size_t)height
    ) return false;

    surface->pixels = (uint32_t *)ALICE_CALLOC((size_t)width * (size_t)height, sizeof(uint32_t));
    if (!surface->pixels)
        return false;
    surface->width  = width;
    surface->height = height;
    surface->pitch  = width * (int)sizeof(uint32_t);
    return true;
}

alice_window *alice_create(const alice_config *config) {
    alice_window *window;
    int scale;

    if (!config
    ||  config->width <= 0
    ||  config->height <= 0
    ) return NULL;

    scale = config->scale > 0 ? config->scale : 1;
    if ((int64_t)config->width * scale > ALICE_MAX_WINDOW_SIDE
    ||  (int64_t)config->height * scale > ALICE_MAX_WINDOW_SIDE
    ) return NULL;

    window = (alice_window *)ALICE_CALLOC(1, sizeof(*window));
    if (!window) return NULL;
    window->scale         = scale;
    window->resizable     = config->resizable;
    window->client_width  = config->width * scale;
    window->client_height = config->height * scale;
    window->stretch       = config->stretch;
    window->fit_window    = config->fit_window && config->resizable;

    if (!alice_surface_setup(&window->surface, config->width, config->height)) {
        ALICE_FREE(window);
        return NULL;
    }
    window->surface.window_owned = true;
    window->surface.owner = window;
    alice_update_viewport(window);

    if (!alice_backend_create(window, config)) {
        alice_backend_destroy(window);
        ALICE_FREE(window->surface.pixels);
        ALICE_FREE(window);
        return NULL;
    }
    window->text_input = config->text_input;
    alice_backend_text_input(window, window->text_input);
    if (config->fullscreen)
        alice_set_fullscreen(window, true);
    return window;
}

void alice_destroy(alice_window *window) {
    unsigned index;
    if (!window) return;
    for (index = 0; index < window->event_count; ++index)
        alice_event_free_owned(&window->events[(window->event_head + index) % ALICE_EVENT_QUEUE_SIZE]);
    ALICE_FREE(window->polled_string);
    if (window->gpu_destroy)
        window->gpu_destroy(window);
    alice_backend_destroy(window);
    ALICE_FREE(window->clipboard_read);
    ALICE_FREE(window->clipboard_text);
    alice_dialog_free_list(window->dialog_paths);
    ALICE_FREE(window->surface.pixels);
    ALICE_FREE(window);
}

void alice_present(alice_window *window) {
    if (!window)
        return;
    if (window->gpu_present) {
        window->gpu_present(window);
        return;
    }
    alice_backend_present(window);
}

bool alice_set_title(alice_window *window, const char *title) {
    if (!window)
        return false;
    return alice_backend_set_title(window, title ? title : "Alice");
}

bool alice_set_fullscreen(alice_window *window, bool fullscreen) {
    if (!window)
        return false;
    if (window->fullscreen == fullscreen)
        return true;
    if (!alice_backend_set_fullscreen(window, fullscreen))
        return false;
    window->fullscreen = fullscreen;
    return true;
}

bool alice_is_fullscreen(const alice_window *window) {
    return window && window->fullscreen;
}

bool alice_set_cursor_visible(alice_window *window, bool visible) {
    bool previous;

    if (!window)
        return false;
    previous = window->cursor_hidden;
    window->cursor_hidden = !visible;
    if (!alice_backend_apply_cursor(window)) {
        window->cursor_hidden = previous;
        return false;
    }
    return true;
}

static int alice_from_framebuffer(int value, int framebuffer_size, int client_size) {
    int64_t pixel;

    if (framebuffer_size <= 0 || client_size <= 0)
        return 0;

    pixel = ((int64_t)value * 2 + 1) * client_size / ((int64_t)framebuffer_size * 2);

    while (pixel > 0
    &&     alice_to_framebuffer((int)pixel, framebuffer_size, client_size) > value
    )      --pixel;
    while (pixel < client_size - 1
    &&     alice_to_framebuffer((int)pixel, framebuffer_size, client_size) < value
    )      ++pixel;
    return (int)pixel;
}

bool alice_set_mouse(alice_window *window, int x, int y) {
    int pixel_x, pixel_y;

    if (!window)
        return false;

    if (x < 0) {
        x = 0;
    } else if (x >= window->surface.width) {
        x = window->surface.width - 1;
    }

    if (y < 0) {
        y = 0;
    } else if (y >= window->surface.height) {
        y = window->surface.height - 1;
    }

    pixel_x = window->view_x + alice_from_framebuffer(x, window->surface.width,  window->view_w);
    pixel_y = window->view_y + alice_from_framebuffer(y, window->surface.height, window->view_h);
    if (!alice_backend_warp_mouse(window, pixel_x, pixel_y))
        return false;

    window->mouse_x = x;
    window->mouse_y = y;
    return true;
}

bool alice_center_mouse(alice_window *window) {
    if (!window)
        return false;
    return alice_set_mouse(window, window->surface.width / 2, window->surface.height / 2);
}

bool alice_set_cursor(alice_window *window, alice_cursor cursor) {
    int previous;

    if (!window || (int)cursor < 0 || (int)cursor >= (int)ALICE_CURSOR_COUNT)
        return false;
    previous = window->cursor_shape;
    window->cursor_shape = (int)cursor;
    if (!alice_backend_apply_cursor(window)) {
        window->cursor_shape = previous;
        return false;
    }
    return true;
}

////////////////////////////////////////////////////////////
//   Input   ///////////////////////////////////////
////////////////////////////////////////////

bool alice_key_down(const alice_window *window, int key) {
    if (!window) return false;

    if (key >= 'a' && key <= 'z')
        key -= 'a' - 'A';
    return key > 0
        && key < ALICE_KEY_COUNT
        && window->keys[key];
}

void alice_start_text_input(alice_window *window) {
    if (!window || window->text_input)
        return;
    window->text_input = true;
    alice_backend_text_input(window, true);
}

void alice_stop_text_input(alice_window *window) {
    if (!window || !window->text_input)
        return;
    window->text_input = false;
    alice_backend_text_input(window, false);
    if (window->ime_composing) {
        alice_event event = alice_make_event(ALICE_EVENT_IME_COMPOSITION);
        alice_push_event(window, &event);
    }
}

bool alice_is_text_input_active(const alice_window *window) {
    return window && window->text_input;
}

void alice_set_text_input_rect(alice_window *window, int x, int y, int width, int height) {
    if (!window) return;
    window->text_rect_x = x;
    window->text_rect_y = y;
    window->text_rect_w = width  < 0 ? 0 : width;
    window->text_rect_h = height < 0 ? 0 : height;
    alice_backend_text_rect(window);
}

bool alice_set_clipboard(alice_window *window, const char *text) {
    if (!window) return false;
    return alice_backend_clipboard_set(window, text ? text : "");
}

const char *alice_get_clipboard(alice_window *window) {
    if (!window) return NULL;

    ALICE_FREE(window->clipboard_read);

    window->clipboard_read = alice_backend_clipboard_get(window);
    if (window->clipboard_read && !window->clipboard_read[0]) {
        ALICE_FREE(window->clipboard_read);

        window->clipboard_read = NULL;
    }

    return window->clipboard_read;
}

static const char *const *alice_run_file_dialog(
    alice_window *window, alice_dialog_kind kind, bool multiple,
    const alice_file_dialog *options, int *count
) {
    alice_file_dialog none;
    char **paths = NULL;
    int found;

    if (count)
        *count = 0;
    if (!window)
        return NULL;
    if (!options) {
        memset(&none, 0, sizeof(none));
        options = &none;
    }

    alice_dialog_free_list(window->dialog_paths);
    window->dialog_paths = NULL;
    window->dialog_count = 0;

    found = alice_backend_file_dialog(window, kind, multiple, options, &paths);

    memset(window->keys, 0, sizeof(window->keys));
    memset(window->mouse_buttons, 0, sizeof(window->mouse_buttons));

    if (found <= 0 || !paths) {
        alice_dialog_free_list(paths);
        return NULL;
    }

    window->dialog_paths = paths;
    window->dialog_count = found;
    if (count) *count = found;

    return (const char *const *)window->dialog_paths;
}

const char *alice_open_file_dialog(alice_window *window, const alice_file_dialog *options) {
    const char *const *paths = alice_run_file_dialog(window, ALICE_DIALOG_OPEN, false, options, NULL);
    return paths ? paths[0] : NULL;
}

const char *const *alice_open_files_dialog(alice_window *window, const alice_file_dialog *options, int *count) {
    return alice_run_file_dialog(window, ALICE_DIALOG_OPEN, true, options, count);
}

const char *alice_save_file_dialog(alice_window *window, const alice_file_dialog *options) {
    const char *const *paths = alice_run_file_dialog(window, ALICE_DIALOG_SAVE, false, options, NULL);
    return paths ? paths[0] : NULL;
}

const char *alice_folder_dialog(alice_window *window, const alice_file_dialog *options) {
    const char *const *paths = alice_run_file_dialog(window, ALICE_DIALOG_FOLDER, false, options, NULL);
    return paths ? paths[0] : NULL;
}

bool alice_mouse_down(const alice_window *window, int button) {
    return window
        && button > 0
        && button < ALICE_MOUSE_BUTTON_COUNT
        && window->mouse_buttons[button];
}

void alice_get_mouse(const alice_window *window, int *x, int *y) {
    if (!window) return;
    if (x) *x = window->mouse_x;
    if (y) *y = window->mouse_y;
}

alice_surface *alice_get_surface(alice_window *window) {
    return window ? &window->surface : NULL;
}

alice_framebuffer *alice_get_framebuffer(alice_window *window) {
    return alice_get_surface(window);
}

alice_surface *alice_surface_create(int width, int height) {
    alice_surface *surface = (alice_surface *)ALICE_CALLOC(1, sizeof(*surface));
    if (!surface)
        return NULL;
    if (!alice_surface_setup(surface, width, height)) {
        ALICE_FREE(surface);
        return NULL;
    }
    return surface;
}

alice_surface *alice_surface_clone(const alice_surface *surface) {
    alice_surface *copy;

    if (!surface || !surface->pixels)
        return NULL;
    copy = alice_surface_create(surface->width, surface->height);
    if (copy)
        memcpy(copy->pixels, surface->pixels, (size_t)surface->width * (size_t)surface->height * sizeof(uint32_t));
    return copy;
}

void alice_surface_destroy(alice_surface *surface) {
    if (!surface || surface->window_owned)
        return;
    ALICE_FREE(surface->pixels);
    ALICE_FREE(surface);
}

static bool alice_surface_resize_impl(alice_surface *surface, int width, int height, bool stretch) {
    alice_window *window = NULL;
    alice_surface previous;
    uint32_t *pixels;
    int y;

    if (!surface)
        return false;

    if (surface->window_owned) {
        window = surface->owner;
        if (!window)
            return false;
        surface = &window->surface;
    }

    if (!surface->pixels
    ||  width <= 0 || height <= 0
    ||  width > ALICE_MAX_WINDOW_SIDE
    ||  height > ALICE_MAX_WINDOW_SIDE
    ||  (size_t)width > SIZE_MAX / sizeof(uint32_t) / (size_t)height
    )   return false;

    if (width == surface->width && height == surface->height)
        return true;

    pixels = (uint32_t *)ALICE_CALLOC((size_t)width * (size_t)height, sizeof(uint32_t));
    if (!pixels)
        return false;

    if (stretch) {
        int *columns = (int *)ALICE_MALLOC((size_t)width * sizeof(int));
        int x;

        if (!columns) {
            ALICE_FREE(pixels);
            return false;
        }
        for (x = 0; x < width; ++x)
            columns[x] = (int)((int64_t)x * surface->width / width);

        for (y = 0; y < height; ++y) {
            const uint32_t *in = surface->pixels
                + (size_t)((int64_t)y * surface->height / height) * (size_t)surface->width;
            uint32_t *out = pixels + (size_t)y * (size_t)width;
            for (x = 0; x < width; ++x)
                out[x] = in[columns[x]];
        }
        ALICE_FREE(columns);
        
    } else {
        int copy_width  = width  < surface->width  ? width  : surface->width;
        int copy_height = height < surface->height ? height : surface->height;

        for (y = 0; y < copy_height; ++y) {
            memcpy(
                pixels + (size_t)y * (size_t)width,
                surface->pixels + (size_t)y * (size_t)surface->width,
                (size_t)copy_width * sizeof(uint32_t)
            );
        }
    }

    previous = *surface;
    surface->pixels = pixels;
    surface->width  = width;
    surface->height = height;
    surface->pitch  = width * (int)sizeof(uint32_t);

    if (window) {
        alice_update_viewport(window);
        if (!alice_backend_resize(window)) {
            *surface = previous;
            alice_update_viewport(window);
            ALICE_FREE(pixels);
            return false;
        }
    }

    ALICE_FREE(previous.pixels);
    return true;
}

bool alice_surface_resize(alice_surface *surface, int width, int height) {
    return alice_surface_resize_impl(surface, width, height, false);
}

bool alice_surface_resize_stretched(alice_surface *surface, int width, int height) {
    return alice_surface_resize_impl(surface, width, height, true);
}

////////////////////////////////////////////////////////////
//   Drawing   /////////////////////////////////////
////////////////////////////////////////////

static unsigned alice_div255(unsigned value) {
    return (value + 128u + ((value + 128u) >> 8)) >> 8;
}

static uint32_t alice_blend_pixel(uint32_t destination, uint32_t source) {
    unsigned source_alpha = source >> 24;
    unsigned inverse = 255u - source_alpha;
    unsigned destination_alpha = destination >> 24;
    unsigned output_alpha;
    unsigned red, green, blue;

    if (destination_alpha == 255u) {
        uint32_t red_blue
        =   (source & 0x00FF00FFu) * source_alpha
        +   (destination & 0x00FF00FFu) * inverse
        +   0x00800080u;
        uint32_t green_value
        =   ((source >> 8) & 0xFFu) * source_alpha
        +   ((destination >> 8) & 0xFFu) * inverse;
        red_blue += (red_blue >> 8) & 0x00FF00FFu;
        red_blue >>= 8;
        red = (red_blue >> 16) & 0xFFu;
        blue = red_blue & 0xFFu;
        green = alice_div255(green_value);

        return 0xFF000000u | (red << 16) | (green << 8) | blue;
    }

    output_alpha = source_alpha + alice_div255(destination_alpha * inverse);
    if (output_alpha == 0) return 0;

    red
    =   (((source >> 16) & 0xFFu) * source_alpha * 255u
    +   ((destination >> 16) & 0xFFu) * destination_alpha * inverse + output_alpha * 127u)
    /   (output_alpha * 255u);

    green
    =   (((source >> 8) & 0xFFu) * source_alpha * 255u
    +   ((destination >> 8) & 0xFFu) * destination_alpha * inverse + output_alpha * 127u)
    /   (output_alpha * 255u);

    blue
    =   ((source & 0xFFu) * source_alpha * 255u
    +   (destination & 0xFFu) * destination_alpha * inverse + output_alpha * 127u)
    /   (output_alpha * 255u);

    return (output_alpha << 24) | (red << 16) | (green << 8) | blue;
}

static void alice_put_pixel(alice_surface *surface, size_t index, uint32_t color) {
    unsigned alpha = color >> 24;
    if (alpha == 0) return;
    if (alpha == 255) surface->pixels[index] = color;
    else surface->pixels[index] = alice_blend_pixel(surface->pixels[index], color);
}

// clear the screen
void alice_clear(alice_surface *surface, uint32_t color) {
    size_t row_bytes;

    if (!surface || !surface->pixels) return;

    if (surface->width <= 0 || surface->height <= 0
    ||  (size_t)surface->width > SIZE_MAX / sizeof(uint32_t)
    ||  surface->pitch < 0
    ||  (size_t)surface->pitch < (size_t)surface->width * sizeof(uint32_t)
    ) return;

    row_bytes = (size_t)surface->width * sizeof(uint32_t);
    if ((size_t)surface->pitch == row_bytes
    &&  (size_t)surface->height <= SIZE_MAX / row_bytes
    ) {
        size_t byte_count = row_bytes * (size_t)surface->height;
        if (color == 0) {
            memset(surface->pixels, 0, byte_count);
        } else {
            size_t pixel_count = byte_count / sizeof(uint32_t);
            size_t index;
            for (index = 0; index < pixel_count; ++index) {
                surface->pixels[index] = color;
            }
        }
        return;
    }

    if (color == 0) {
        int y;
        for (y = 0; y < surface->height; ++y) {
            memset(
                (unsigned char *)surface->pixels + (size_t)y * (size_t)surface->pitch,
                0,
                row_bytes
            );
        }
        return;
    }

    {
        int y;
        for (y = 0; y < surface->height; ++y) {
            uint32_t *row
            =   (uint32_t *)((unsigned char *)surface->pixels
            +   (size_t)y * (size_t)surface->pitch);

            int x;
            for (x = 0; x < surface->width; ++x) {
                row[x] = color;
            }
        }
    }
}

// draw a point (a pixel) onto the surface
void alice_draw_point(alice_surface *surface, int x, int y, uint32_t color) {
    if (!surface
    ||  !surface->pixels
    ||  x < 0
    ||  y < 0
    ||  x >= surface->width
    ||  y >= surface->height
    ) return;
    
    alice_put_pixel(surface, (size_t)y * (size_t)surface->width + (size_t)x, color);
}

static unsigned alice_line_outcode(const alice_surface *surface, double x, double y) {
    unsigned code = 0;
    if (x < 0.0) code |= 1u;
    else if (x >= surface->width) code |= 2u;
    if (y < 0.0) code |= 4u;
    else if (y >= surface->height) code |= 8u;
    return code;
}

static bool alice_clip_line(const alice_surface *surface, int *x0, int *y0, int *x1, int *y1) {
    double ax = *x0, ay = *y0, bx = *x1, by = *y1;
    unsigned code_a = alice_line_outcode(surface, ax, ay);
    unsigned code_b = alice_line_outcode(surface, bx, by);

    for (;;) {
        double x, y;
        unsigned code;
        if (!(code_a | code_b)) break;
        if (code_a & code_b) return false;
        code = code_a ? code_a : code_b;

        if (code & 8u) {
            if (by == ay) return false;
            x = ax + (bx - ax) * ((surface->height - 1.0 - ay) / (by - ay));
            y = surface->height - 1.0;

        } else if (code & 4u) {
            if (by == ay) return false;
            x = ax + (bx - ax) * ((0.0 - ay) / (by - ay));
            y = 0.0;

        } else if (code & 2u) {
            if (bx == ax) return false;
            y = ay + (by - ay) * ((surface->width - 1.0 - ax) / (bx - ax));
            x = surface->width - 1.0;

        } else {
            if (bx == ax) return false;
            y = ay + (by - ay) * ((0.0 - ax) / (bx - ax));
            x = 0.0;
        }

        if (code == code_a) {
            ax = x;
            ay = y;
            code_a = alice_line_outcode(surface, ax, ay);
        }
        else {
            bx = x;
            by = y;
            code_b = alice_line_outcode(surface, bx, by);
        }
    }
    
    *x0 = (int)(ax + 0.5); *y0 = (int)(ay + 0.5);
    *x1 = (int)(bx + 0.5); *y1 = (int)(by + 0.5);
    if (*x0 > surface->width  - 1) *x0 = surface->width  - 1;
    if (*x1 > surface->width  - 1) *x1 = surface->width  - 1;
    if (*y0 > surface->height - 1) *y0 = surface->height - 1;
    if (*y1 > surface->height - 1) *y1 = surface->height - 1;
    
    return true;
}

static void alice_draw_line_internal(
    alice_surface *surface, int start_x, int start_y, int end_x, int end_y,
    int thickness, uint32_t color, int thick
) {
    int64_t dx, dy, error;
    int step_x, step_y;

    if (!surface
    ||  !surface->pixels
    ||  (color >> 24) == 0
    ||  (thick && thickness < 0)
    )   return;
    if (!alice_clip_line(surface, &start_x, &start_y, &end_x, &end_y))
        return;

    dx = llabs((int64_t)end_x - start_x);
    dy = -llabs((int64_t)end_y - start_y);
    step_x = start_x < end_x ? 1 : -1;
    step_y = start_y < end_y ? 1 : -1;
    error = dx + dy;

    if (!thick && (color >> 24) == 255u) {
        for (;;) {
            surface->pixels[(size_t)start_y * (size_t)surface->width + (size_t)start_x] = color;
            if (start_x == end_x && start_y == end_y)
                break;

            {
                int64_t twice_error = error * 2;
                if (twice_error >= dy) {
                    error += dy; start_x += step_x;
                }
                if (twice_error <= dx) {
                    error += dx; start_y += step_y;
                }
            }
        }
        return;
    }

    for (;;) {
        if (thick) 
            alice_draw_circle(surface, start_x, start_y, thickness, color);
        else 
            alice_put_pixel(surface, (size_t)start_y * (size_t)surface->width + (size_t)start_x, color);

        if (start_x == end_x && start_y == end_y)
            break;
        
        {
            int64_t twice_error = error * 2;
            if (twice_error >= dy) {
                error += dy; start_x += step_x;
            }
            if (twice_error <= dx) {
                error += dx; start_y += step_y;
            }
        }
    }
}

void alice_draw_line(
    alice_surface *surface,
    int start_x, int start_y,
    int end_x, int end_y,
    uint32_t color
) {
    alice_draw_line_internal(surface, start_x, start_y, end_x, end_y, 0, color, false);
}

void alice_draw_line_thick(
    alice_surface *surface,
    int start_x, int start_y,
    int end_x, int end_y,
    int thickness,
    uint32_t color
) {
    alice_draw_line_internal(surface, start_x, start_y, end_x, end_y, thickness, color, true);
}

static void alice_span(alice_surface *surface, int64_t start_x, int64_t end_x, int64_t y, uint32_t color);

void alice_draw_rect(alice_surface *surface, int x, int y, int width, int height, uint32_t color) {
    int64_t start_x, start_y, end_x, end_y, row;

    if (!surface || !surface->pixels || width <= 0 || height <= 0 || (color >> 24) == 0)
        return;

    start_x = x < 0 ? 0 : x;
    start_y = y < 0 ? 0 : y;
    end_x = (int64_t)x + width;
    end_y = (int64_t)y + height;
    if (end_x > surface->width)
        end_x = surface->width;
    if (end_y > surface->height)
        end_y = surface->height;

    for (row = start_y; row < end_y; ++row)
        alice_span(surface, start_x, end_x - 1, row, color);
}

uint32_t alice_get_pixel(const alice_surface *surface, int x, int y) {
    if (!surface
    ||  !surface->pixels
    ||  x < 0
    ||  y < 0
    ||  x >= surface->width
    ||  y >= surface->height
    ) return 0;

    return surface->pixels[(size_t)y * (size_t)surface->width + (size_t)x];
}

// a horizontal run of pixels
static void alice_span(alice_surface *surface, int64_t start_x, int64_t end_x, int64_t y, uint32_t color) {
    uint32_t *row, *pixel, *end;
    unsigned alpha = color >> 24;

    if (!surface || !surface->pixels || alpha == 0 || y < 0 || y >= surface->height)
        return;
    if (start_x < 0)
        start_x = 0;
    if (end_x >= surface->width)
        end_x = (int64_t)surface->width - 1;
    if (start_x > end_x)
        return;

    row   = surface->pixels + (size_t)y * (size_t)surface->width;
    pixel = row + start_x;
    end   = row + end_x + 1;

    if (alpha == 255u) {
        while (pixel < end) *pixel++ = color;
    } else {
        for (; pixel < end; ++pixel) *pixel = alice_blend_pixel(*pixel, color);
    }
}

void alice_draw_rect_outline(alice_surface *surface, int x, int y, int width, int height, uint32_t color) {
    int64_t left, right, top, bottom, row, first, last;

    if (!surface || !surface->pixels || width <= 0 || height <= 0)
        return;

    left   = x;
    right  = (int64_t)x + width - 1;
    top    = y;
    bottom = (int64_t)y + height - 1;

    alice_span(surface, left, right, top, color);
    alice_span(surface, left, right, bottom, color);

    first = top + 1 < 0 ? 0 : top + 1;
    last  = bottom - 1 >= surface->height ? (int64_t)surface->height - 1 : bottom - 1;
    for (row = first; row <= last; ++row) {
        alice_span(surface, left, left, row, color);
        alice_span(surface, right, right, row, color);
    }
}

static int64_t alice_isqrt(int64_t n) {
    uint64_t value, result, bit;
    if (n <= 0) return 0;
    value = (uint64_t)n;
    result = 0;
    bit = (uint64_t)1 << 62;
    while (bit > value) bit >>= 2;
    while (bit) {
        if (value >= result + bit) {
            value -= result + bit;
            result = (result >> 1) + bit;
        } else {
            result >>= 1;
        }
        bit >>= 2;
    }
    return (int64_t)result;
}

static bool alice_circle_range(
    const alice_surface *surface, int center_x, int center_y, int radius,
    int64_t *limit, int64_t *max_offset, int64_t *first, int64_t *last
) {
    int64_t height = surface->height, below, lo, hi;
    int64_t extent = radius > 0 ? (int64_t)radius - 1 : 0;

    if ((int64_t)center_x + extent < 0 || (int64_t)center_x - extent >= surface->width)
        return false;

    *limit      = (int64_t)radius * ((int64_t)radius - 1);
    *max_offset = extent;

    if (center_y < 0)
        lo = -(int64_t)center_y;
    else if (center_y >= height)
        lo = (int64_t)center_y - height + 1;
    else
        lo = 0;

    below = height - 1 - (int64_t)center_y;
    hi = center_y > below ? center_y : below;
    if (hi > extent) hi = extent;

    if (lo > hi)
        return false;

    *first = lo;
    *last  = hi;
    return true;
}

void alice_draw_circle(alice_surface *surface, int center_x, int center_y, int radius, uint32_t color) {
    int64_t offset, reach, limit, max_offset, first, last, left, right;

    if (!surface
    ||  !surface->pixels
    ||  radius < 0
    ||  (color >> 24) == 0
    ) return;
    if (!alice_circle_range(surface, center_x, center_y, radius, &limit, &max_offset, &first, &last))
        return;

    reach = alice_isqrt(limit - first * first);

    for (offset = first; offset <= last; ++offset) {
        int64_t remaining = limit - offset * offset;
        while (reach * reach > remaining)
            --reach;

        left  = (int64_t)center_x - reach;
        right = (int64_t)center_x + reach;

        alice_span(surface, left, right, (int64_t)center_y - offset, color);
        if (offset != 0)
            alice_span(surface, left, right, (int64_t)center_y + offset, color);
    }
}

void alice_draw_circle_outline(alice_surface *surface, int center_x, int center_y, int radius, uint32_t color) {
    int64_t limit, max_offset, first, last, offset, reach, next_reach;

    if (!surface
    ||  !surface->pixels
    ||  radius < 0
    ||  (color >> 24) == 0
    ) return;
    if (!alice_circle_range(surface, center_x, center_y, radius, &limit, &max_offset, &first, &last))
        return;

    reach = alice_isqrt(limit - first * first);

    for (offset = first; offset <= last; ++offset) {
        int64_t upper_y = (int64_t)center_y - offset;
        int64_t lower_y = (int64_t)center_y + offset;
        int64_t start;

        while (reach * reach > limit - offset * offset)
            --reach;

        if (offset < max_offset) {
            int64_t remaining = limit - (offset + 1) * (offset + 1);
            next_reach = reach;
            while (next_reach * next_reach > remaining) {
                --next_reach;
            }
        } else {
            next_reach = -1;
        }
    
        start = next_reach + 1 < reach ? next_reach + 1 : reach;

        if (start == 0) {
            alice_span(surface, (int64_t)center_x - reach, (int64_t)center_x + reach, upper_y, color);
            if (offset != 0)
                alice_span(surface, (int64_t)center_x - reach, (int64_t)center_x + reach, lower_y, color);
        } else {
            alice_span(surface, (int64_t)center_x + start, (int64_t)center_x + reach, upper_y, color);
            alice_span(surface, (int64_t)center_x - reach, (int64_t)center_x - start, upper_y, color);
            if (offset != 0) {
                alice_span(surface, (int64_t)center_x + start, (int64_t)center_x + reach, lower_y, color);
                alice_span(surface, (int64_t)center_x - reach, (int64_t)center_x - start, lower_y, color);
            }
        }

        reach = next_reach;
        if (reach < 0) break;
    }
}

static bool alice_blit_clip(
    const alice_surface *surface, int x, int y, int width, int height,
    int64_t *first_col, int64_t *last_col, int64_t *first_row, int64_t *last_row
) {
    *first_col = x < 0 ? -(int64_t)x : 0;
    *first_row = y < 0 ? -(int64_t)y : 0;
    *last_col  = (int64_t)width  - 1;
    *last_row  = (int64_t)height - 1;

    if (*last_col > (int64_t)surface->width  - 1 - x)
        *last_col = (int64_t)surface->width  - 1 - x;

    if (*last_row > (int64_t)surface->height - 1 - y)
        *last_row = (int64_t)surface->height - 1 - y;

    return *first_col <= *last_col
        && *first_row <= *last_row;
}

static bool alice_blit_backwards(
    const alice_surface *surface, int x, int y, const uint32_t *pixels, size_t stride,
    int64_t first_col, int64_t first_row
) {
    const char *source
    =   (const char *)pixels
    +   (size_t)first_row * stride
    +   (size_t)first_col * sizeof(uint32_t);

    const char *target
    =   (const char *) (
            surface->pixels
            +   (size_t)(y + first_row)
            *   (size_t)surface->width
            +   (size_t)(x + first_col)
        );
    return (uintptr_t)target > (uintptr_t)source;
}

void alice_blit(alice_surface *surface, int x, int y, const uint32_t *pixels, int width, int height, int pitch) {
    int64_t first_col, last_col, first_row, last_row, row_index;
    size_t stride;
    bool backwards;

    if (!surface || !surface->pixels || !pixels || width <= 0 || height <= 0 || pitch < 0)
        return;
    if (pitch && (size_t)pitch < (size_t)width * sizeof(uint32_t))
        return;
    if (!alice_blit_clip(surface, x, y, width, height, &first_col, &last_col, &first_row, &last_row))
        return;

    stride = pitch ? (size_t)pitch : (size_t)width * sizeof(uint32_t);
    backwards = alice_blit_backwards(surface, x, y, pixels, stride, first_col, first_row);

    for (row_index = first_row; row_index <= last_row; ++row_index) {
        int64_t row = backwards ? last_row - (row_index - first_row) : row_index;

        const uint32_t *source_row = (const uint32_t *)((const char *)pixels + (size_t)row * stride);

        uint32_t *target_row
        =   surface->pixels
        +   (size_t)(y + row)
        *   (size_t)surface->width
        +   (size_t)(x + first_col);

        int64_t col;
        bool opaque = true;

        for (col = first_col; col <= last_col; ++col) {
            if ((source_row[col] >> 24) != 255u) {
                opaque = false;
                break;
            }
        }

        if (opaque) {
            memmove(target_row, source_row + first_col, (size_t)(last_col - first_col + 1) * sizeof(uint32_t));
            continue;
        }

        if (backwards) {
            for (col = last_col; col >= first_col; --col) {
                uint32_t color = source_row[col];
                if ((color >> 24) == 255u)
                    target_row[col - first_col] = color;
                else if ((color >> 24) != 0u)
                    target_row[col - first_col] = alice_blend_pixel(target_row[col - first_col], color);
            }
        } else {
            for (col = first_col; col <= last_col; ++col) {
                uint32_t color = source_row[col];
                if ((color >> 24) == 255u)
                    target_row[col - first_col] = color;
                else if ((color >> 24) != 0u)
                    target_row[col - first_col] = alice_blend_pixel(target_row[col - first_col], color);
            }
        }
    }
}

void alice_blit_keyed(
    alice_surface *surface,
    int x, int y,
    const uint32_t *pixels,
    int width, int height,
    int pitch,
    uint32_t key
) {
    int64_t first_col, last_col, first_row, last_row, count, col;
    size_t stride;
    bool backwards;

    if (!surface || !surface->pixels || !pixels || width <= 0 || height <= 0 || pitch < 0)
        return;
    if (pitch && (size_t)pitch < (size_t)width * sizeof(uint32_t))
        return;
    if (!alice_blit_clip(surface, x, y, width, height, &first_col, &last_col, &first_row, &last_row))
        return;

    key &= 0xFFFFFFu;
    stride = pitch ? (size_t)pitch : (size_t)width * sizeof(uint32_t);
    backwards = alice_blit_backwards(surface, x, y, pixels, stride, first_col, first_row);

    for (count = first_row; count <= last_row; ++count) {
        int64_t row = backwards ? last_row - (count - first_row) : count;
        const uint32_t *source
        =   (const uint32_t *)(
                (const char *)pixels + (size_t)row * stride
            );
        for (col = first_col; col <= last_col; ++col) {
            int64_t c = backwards ? last_col - (col - first_col) : col;
            if ((source[c] & 0xFFFFFFu) != key) {
                size_t target_index = (size_t)(y + row) * (size_t)surface->width + (size_t)(x + c);
                alice_put_pixel(surface, target_index, source[c]);
            }
        }
    }
}

void alice_draw_surface(alice_surface *target, int x, int y, const alice_surface *source) {
    if (!source || !source->pixels)
        return;
    alice_blit(target, x, y, source->pixels, source->width, source->height, source->pitch);
}

void alice_draw_surface_keyed(alice_surface *target, int x, int y, const alice_surface *source, uint32_t key) {
    if (!source || !source->pixels)
        return;
    alice_blit_keyed(target, x, y, source->pixels, source->width, source->height, source->pitch, key);
}

void alice_draw_surface_part(
    alice_surface *target, int x, int y,
    const alice_surface *source, int source_x, int source_y, int width, int height
) {
    int64_t left, top, right, bottom, new_x, new_y;

    if (!source || !source->pixels || width <= 0 || height <= 0)
        return;

    left   = source_x < 0 ? 0 : source_x;
    top    = source_y < 0 ? 0 : source_y;
    right  = (int64_t)source_x + width;
    bottom = (int64_t)source_y + height;
    if (right > source->width)
        right = source->width;
    if (bottom > source->height)
        bottom = source->height;
    if (left >= right || top >= bottom)
        return;

    new_x = (int64_t)x + (left - source_x);
    new_y = (int64_t)y + (top - source_y);
    if (new_x > INT_MAX || new_y > INT_MAX)
        return;

    alice_blit(
        target, (int)new_x, (int)new_y,
        source->pixels + (size_t)top * (size_t)source->width + (size_t)left,
        (int)(right - left), (int)(bottom - top), source->pitch
    );
}

static int64_t alice_stretch_index(int64_t position, int64_t size, bool flip, int64_t source_start, int64_t source_size) {
    if (flip)
        position = size - 1 - position;
    return source_start + position * source_size / size;
}

void alice_draw_surface_stretched(
    alice_surface *target, int x, int y, int width, int height,
    const alice_surface *source, int source_x, int source_y, int source_width, int source_height
) {
    alice_surface *snapshot = NULL;
    int64_t span_w, span_h, first_col, last_col, first_row, last_row, row, col;
    bool flip_x = width < 0, flip_y = height < 0;
    int *columns;

    if (!target || !target->pixels || !source || !source->pixels
    ||  width == 0 || height == 0 || source_width <= 0 || source_height <= 0)
        return;

    span_w = flip_x ? -(int64_t)width : width;
    span_h = flip_y ? -(int64_t)height : height;

    first_col = x < 0 ? 0 : x;
    first_row = y < 0 ? 0 : y;
    last_col  = (int64_t)x + span_w - 1;
    last_row  = (int64_t)y + span_h - 1;
    if (last_col >= target->width)
        last_col = (int64_t)target->width - 1;
    if (last_row >= target->height)
        last_row = (int64_t)target->height - 1;
    if (first_col > last_col || first_row > last_row)
        return;

    if (source == target) {
        snapshot = alice_surface_clone(source);
        if (!snapshot)
            return;
        source = snapshot;
    }

    columns = (int *)ALICE_MALLOC((size_t)(last_col - first_col + 1) * sizeof(int));
    if (columns) {
        for (col = first_col; col <= last_col; ++col) {
            int64_t source_col = alice_stretch_index(col - x, span_w, flip_x, source_x, source_width);
            columns[col - first_col] = source_col >= 0 && source_col < source->width ? (int)source_col : -1;
        }
    }

    for (row = first_row; row <= last_row; ++row) {
        int64_t source_row = alice_stretch_index(row - y, span_h, flip_y, source_y, source_height);
        const uint32_t *in;

        if (source_row < 0 || source_row >= source->height)
            continue;
        in  = source->pixels + (size_t)source_row * (size_t)source->width;

        for (col = first_col; col <= last_col; ++col) {
            int64_t source_col = columns
                ? columns[col - first_col]
                : alice_stretch_index(col - x, span_w, flip_x, source_x, source_width);
            if (source_col >= 0 && source_col < source->width)
                alice_put_pixel(target, (size_t)row * (size_t)target->width + (size_t)col, in[source_col]);
        }
    }

    ALICE_FREE(columns);
    alice_surface_destroy(snapshot);
}

static FILE *alice_fopen_write(const char *path) {
#if defined(_WIN32)
    FILE *file;
    wchar_t *wide;
    int count = MultiByteToWideChar(CP_UTF8, 0, path, -1, NULL, 0);

    if (count <= 0)
        return fopen(path, "wb");

    wide = (wchar_t *)ALICE_MALLOC((size_t)count * sizeof(wchar_t));
    if (!wide) return NULL;

    MultiByteToWideChar(CP_UTF8, 0, path, -1, wide, count);
    file = _wfopen(wide, L"wb");
    ALICE_FREE(wide);

    return file;
#else
    return fopen(path, "wb");
#endif
}

static void alice_put_u32(unsigned char *out, uint32_t value) {
    out[0] = (unsigned char)(value & 0xFFu);
    out[1] = (unsigned char)((value >> 8) & 0xFFu);
    out[2] = (unsigned char)((value >> 16) & 0xFFu);
    out[3] = (unsigned char)((value >> 24) & 0xFFu);
}

bool alice_save_bmp(const alice_surface *surface, const char *path) {
    unsigned char header[54];
    unsigned char *row;
    size_t stride;
    uint32_t image_size;
    FILE *file;
    bool ok = true;
    int x, y;

    if (!surface || !surface->pixels || !path)
        return false;

    stride = ((size_t)surface->width * 3u + 3u) & ~(size_t)3u;
    image_size = (uint32_t)(stride * (size_t)surface->height);

    memset(header, 0, sizeof(header));
    header[0] = 'B';
    header[1] = 'M';
    alice_put_u32(header + 2, 54u + image_size);        // file size
    alice_put_u32(header + 10, 54u);                    // start of pixels
    alice_put_u32(header + 14, 40u);                    // size of the info header
    alice_put_u32(header + 18, (uint32_t)surface->width);
    alice_put_u32(header + 22, (uint32_t)surface->height);
    header[26] = 1;                                     // planes
    header[28] = 24;                                    // bits per pixel
    alice_put_u32(header + 34, image_size);
    alice_put_u32(header + 38, 2835u);                  // 72 dpi
    alice_put_u32(header + 42, 2835u);

    row = (unsigned char *)ALICE_MALLOC(stride);
    if (!row)
        return false;
    memset(row, 0, stride);

    file = alice_fopen_write(path);
    if (!file) {
        ALICE_FREE(row);
        return false;
    }

    ok = fwrite(header, sizeof(header), 1, file) == 1;
    for (y = surface->height - 1; ok && y >= 0; --y) {
        const uint32_t *source = surface->pixels + (size_t)y * (size_t)surface->width;
        for (x = 0; x < surface->width; ++x) {
            row[x * 3 + 0] = (unsigned char)(source[x] & 0xFFu);
            row[x * 3 + 1] = (unsigned char)((source[x] >> 8) & 0xFFu);
            row[x * 3 + 2] = (unsigned char)((source[x] >> 16) & 0xFFu);
        }
        ok = fwrite(row, stride, 1, file) == 1;
    }

    ALICE_FREE(row);
    if (fclose(file) != 0)
        ok = false;
    return ok;
}

static FILE *alice_fopen_read(const char *path) {
#if defined(_WIN32)
    FILE *file;
    wchar_t *wide;
    int count = MultiByteToWideChar(CP_UTF8, 0, path, -1, NULL, 0);

    if (count <= 0)
        return fopen(path, "rb");

    wide = (wchar_t *)ALICE_MALLOC((size_t)count * sizeof(wchar_t));
    if (!wide) return NULL;

    MultiByteToWideChar(CP_UTF8, 0, path, -1, wide, count);
    file = _wfopen(wide, L"rb");
    ALICE_FREE(wide);

    return file;
#else
    return fopen(path, "rb");
#endif
}

static uint32_t alice_get_u32(const unsigned char *in) {
    return (uint32_t)in[0] | ((uint32_t)in[1] << 8) | ((uint32_t)in[2] << 16) | ((uint32_t)in[3] << 24);
}

static int64_t alice_get_i32(const unsigned char *in) {
    uint32_t raw = alice_get_u32(in);
    return (raw & 0x80000000u) ? -(int64_t)(0x100000000ull - raw) : (int64_t)raw;
}

static alice_surface *alice_read_bmp(FILE *file) {
    unsigned char header[54];
    unsigned char masks[16];
    alice_surface *surface;
    unsigned char *row;
    uint32_t data_offset, info_size, compression;
    int64_t width, height;
    int bits, x, y;
    bool top_down;
    bool any_alpha = false, has_alpha_mask = false;
    bool opaque_only = false;
    size_t stride;

    if (fread(header, sizeof(header), 1, file) != 1 || header[0] != 'B' || header[1] != 'M')
        return NULL;

    data_offset = alice_get_u32(header + 10);
    info_size   = alice_get_u32(header + 14);
    width       = alice_get_i32(header + 18);
    height      = alice_get_i32(header + 22);
    bits        = (int)header[28] | ((int)header[29] << 8);
    compression = alice_get_u32(header + 30);

    if (info_size < 40u || (header[26] | (header[27] << 8)) != 1)
        return NULL;

    top_down = height < 0;
    if (top_down)
        height = -height;
    if (width <= 0 || height <= 0 || width > ALICE_MAX_WINDOW_SIDE || height > ALICE_MAX_WINDOW_SIDE)
        return NULL;

    if (bits != 24 && bits != 32)
        return NULL;

    if (compression == 3u || compression == 6u) {
        if (bits != 32 || fseek(file, 54, SEEK_SET) != 0 || fread(masks, 12, 1, file) != 1)
            return NULL;
        if (alice_get_u32(masks) != 0x00FF0000u
        ||  alice_get_u32(masks + 4) != 0x0000FF00u
        ||  alice_get_u32(masks + 8) != 0x000000FFu
        )   return NULL;
        if (info_size >= 56u && fread(masks + 12, 4, 1, file) == 1)
            has_alpha_mask = alice_get_u32(masks + 12) == 0xFF000000u;
        opaque_only = !has_alpha_mask;
    } else if (compression != 0u) {
        return NULL;
    }

    if (fseek(file, (long)data_offset, SEEK_SET) != 0)
        return NULL;

    surface = alice_surface_create((int)width, (int)height);
    if (!surface)
        return NULL;

    stride = bits == 24 ? (((size_t)width * 3u + 3u) & ~(size_t)3u) : (size_t)width * 4u;
    row = (unsigned char *)ALICE_MALLOC(stride);
    if (!row) {
        alice_surface_destroy(surface);
        return NULL;
    }

    for (y = 0; y < (int)height; ++y) {
        uint32_t *out = surface->pixels + (size_t)(top_down ? y : (int)height - 1 - y) * (size_t)width;

        if (fread(row, stride, 1, file) != 1) {
            ALICE_FREE(row);
            alice_surface_destroy(surface);
            return NULL;
        }
        for (x = 0; x < (int)width; ++x) {
            if (bits == 24) {
                out[x] = 0xFF000000u | ((uint32_t)row[x * 3 + 2] << 16)
                       | ((uint32_t)row[x * 3 + 1] << 8) | (uint32_t)row[x * 3];
            } else {
                uint32_t alpha = row[x * 4 + 3];
                if (alpha) any_alpha = true;
                out[x] = (alpha << 24) | ((uint32_t)row[x * 4 + 2] << 16)
                       | ((uint32_t)row[x * 4 + 1] << 8) | (uint32_t)row[x * 4];
            }
        }
    }
    ALICE_FREE(row);

    if (bits == 32 && (opaque_only || (!has_alpha_mask && !any_alpha))) {
        size_t index, count = (size_t)width * (size_t)height;
        for (index = 0; index < count; ++index) {
            surface->pixels[index] |= 0xFF000000u;
        }
    }
    return surface;
}

alice_surface *alice_load_bmp(const char *path) {
    alice_surface *surface;
    FILE *file;

    if (!path)
        return NULL;
    file = alice_fopen_read(path);
    if (!file)
        return NULL;

    surface = alice_read_bmp(file);
    fclose(file);
    return surface;
}

////////////////////////////////////////////////////////////
//   Time   ////////////////////////////////////////
////////////////////////////////////////////

uint64_t alice_time_ns(void) {
#if defined(_WIN32)
    static LARGE_INTEGER frequency;
    LARGE_INTEGER count;
    uint64_t ticks, per_second;

    if (frequency.QuadPart == 0)
        QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&count);
    ticks = (uint64_t)count.QuadPart;
    per_second = (uint64_t)frequency.QuadPart;
    return (ticks / per_second) * 1000000000u + (ticks % per_second) * 1000000000u / per_second;
#else
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (uint64_t)now.tv_sec * 1000000000u + (uint64_t)now.tv_nsec;
#endif
}

uint64_t alice_time(void) {
    return alice_time_ns() / 1000000u;
}

void alice_sleep(uint32_t milliseconds) {
#if defined(ALICE_BACKEND_EMSCRIPTEN) && defined(ALICE_WEB_ASYNC)
    emscripten_sleep(milliseconds);
#elif defined(ALICE_BACKEND_EMSCRIPTEN)
    uint64_t end = alice_time_ns() + (uint64_t)milliseconds * 1000000u;
    while (alice_time_ns() < end) ;
#elif defined(_WIN32)
    static ALICE_THREAD_LOCAL HANDLE timer;
    static ALICE_THREAD_LOCAL bool timer_unavailable;

    if (!timer && !timer_unavailable) {
        timer = CreateWaitableTimerExW(
            NULL, NULL, 0x00000002 /* HIGH_RESOLUTION */,
            TIMER_ALL_ACCESS
        );
        if (!timer)
            timer_unavailable = true;
    }

    if (timer) {
        LARGE_INTEGER due;
        due.QuadPart = -(LONGLONG)milliseconds * 10000;
        if (SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE)) {
            WaitForSingleObject(timer, INFINITE);
            return;
        }
    }
    Sleep(milliseconds);
#else
    struct timespec req;
    req.tv_sec  = (time_t)(milliseconds / 1000u);
    req.tv_nsec = (long)(milliseconds % 1000u) * 1000000L;
    while (nanosleep(&req, &req) != 0 && errno == EINTR) ;
#endif
}

#if defined(ALICE_BACKEND_EMSCRIPTEN) && !defined(ALICE_WEB_ASYNC)
void alice_wait_until_ns(uint64_t time_ns) {
    (void)time_ns;
}
#else

static void alice_cpu_relax(void) {
#if defined(_WIN32)
    YieldProcessor();
#elif defined(__GNUC__) && (defined(__i386__) || defined(__x86_64__))
    __asm__ __volatile__("pause");
#elif defined(__GNUC__) && defined(__aarch64__)
    __asm__ __volatile__("yield");
#endif
}

void alice_wait_until_ns(uint64_t time_ns) {
    for (;;) {
        uint64_t now = alice_time_ns();
        uint64_t left;

        if (now >= time_ns)
            return;
        left = time_ns - now;

        if (left > ALICE_WAIT_SPIN_NS 
        &&  left - ALICE_WAIT_SPIN_NS >= 1000000u
        ) {
            uint64_t milliseconds = (left - ALICE_WAIT_SPIN_NS) / 1000000u;
            alice_sleep(milliseconds > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)milliseconds);
        } else {
            alice_cpu_relax();
        }
    }
}
#endif

void alice_wait_until(uint64_t time_ms) {
    alice_wait_until_ns(time_ms > UINT64_MAX / 1000000u ? UINT64_MAX : time_ms * 1000000u);
}

static uint32_t alice_timer_period;

#if defined(_WIN32)
typedef UINT (WINAPI *alice_time_period_fn)(UINT);
static alice_time_period_fn alice_win_begin_period;
static alice_time_period_fn alice_win_end_period;

static bool alice_win_load_winmm(void) {
    if (!alice_win_begin_period || !alice_win_end_period) {
        HMODULE module = LoadLibraryW(L"winmm.dll");
        if (!module) return false;

        alice_win_begin_period = (alice_time_period_fn)(void (*)(void))GetProcAddress(module, "timeBeginPeriod");
        alice_win_end_period   = (alice_time_period_fn)(void (*)(void))GetProcAddress(module, "timeEndPeriod");
        
        if (!alice_win_begin_period || !alice_win_end_period) {
            alice_win_begin_period = alice_win_end_period = NULL;
            return false;
        }
    }
    return true;
}
#endif

bool alice_begin_timer_period(uint32_t milliseconds) {
    if (milliseconds == 0)
        return false;

    alice_end_timer_period();

#if defined(_WIN32)
    if (!alice_win_load_winmm() || alice_win_begin_period((UINT)milliseconds) != 0)
        return false;
#endif
    alice_timer_period = milliseconds;
    return true;
}

void alice_end_timer_period(void) {
#if defined(_WIN32)
    if (alice_timer_period && alice_win_end_period)
        alice_win_end_period((UINT)alice_timer_period);
#endif
    alice_timer_period = 0;
}

double alice_frame_wait(alice_frame_timer *timer, double fps) {
    uint64_t now, after;
    double dt;

    if (!timer)
        return 0.0;

    now = alice_time_ns();
    if (!timer->started) {
        timer->started = true;
        timer->next_ns = now;
        timer->last_ns = now;
    }

    if (fps > 0.0) {
        double period = 1000000000.0 / fps;
        if (period > 1.0e18)
            period = 1.0e18;
        timer->next_ns += (uint64_t)period;
        if (now >= timer->next_ns)
            timer->next_ns = now;
        else
            alice_wait_until_ns(timer->next_ns);
    }

    after = alice_time_ns();
    dt = (double)(after - timer->last_ns) * 1.0e-9;
    timer->last_ns = after;
    return dt;
}

#endif /* ALICE_IMPLEMENTATION */