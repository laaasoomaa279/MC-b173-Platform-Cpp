#ifndef PLATFORM_H
#define PLATFORM_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
We made this header file that serves as the boundary between the operating system/hardware and the rest of the "MC b173" 
Everything located within the src/ directory is written in C++20 and encapsulates APIs such as Win32, WGL, Raw Input, QPC, and waveOut, while this header provides a simple, straightforward C interface
So... Header like <windows.h> or STL containers do not leak into higher-level modules such as world generation, physics, rendering, or gameplay mechanics
This prevents macro collisions and ensures that compile times remain as near-instantaneous as possible
Also...
Prefix pf_ is short for "Platform"
Just to prevent symbol collisions with Win32 APIs like CreateWindow and GetMessage without forcing verbose, repetitive names like b173_platform_input_set_cursor_locked
Action-oriented verbs: `create`/`destroy` for opaque handles allocated in dynamic memory:
    -`down` for a sustained press state, versus `pressed` for single-frame edge triggers
    -`delta` for relative displacement per frame
    -`pop` for destructive reading of a queue
    -...
*/

typedef struct pf_window pf_window;

typedef enum {
    PF_KEY_UNKNOWN = 0,

    // Letters (physical layout-independent scancodes, full A-Z for rebinding)
    PF_KEY_A, PF_KEY_B, PF_KEY_C, PF_KEY_D, PF_KEY_E, PF_KEY_F, PF_KEY_G,
    PF_KEY_H, PF_KEY_I, PF_KEY_J, PF_KEY_K, PF_KEY_L, PF_KEY_M, PF_KEY_N,
    PF_KEY_O, PF_KEY_P, PF_KEY_Q, PF_KEY_R, PF_KEY_S, PF_KEY_T, PF_KEY_U,
    PF_KEY_V, PF_KEY_W, PF_KEY_X, PF_KEY_Y, PF_KEY_Z,

    // Top-row digits
    PF_KEY_0, PF_KEY_1, PF_KEY_2, PF_KEY_3, PF_KEY_4,
    PF_KEY_5, PF_KEY_6, PF_KEY_7, PF_KEY_8, PF_KEY_9,

    // Function keys (F1 HUD, F2 screenshot, F3 debug, F5 camera, F8 smooth, F11 fullscreen)
    PF_KEY_F1, PF_KEY_F2, PF_KEY_F3, PF_KEY_F4, PF_KEY_F5, PF_KEY_F6,
    PF_KEY_F7, PF_KEY_F8, PF_KEY_F9, PF_KEY_F10, PF_KEY_F11, PF_KEY_F12,

    // Modifiers, control, navigation & editing
    PF_KEY_SPACE, PF_KEY_LSHIFT, PF_KEY_RSHIFT, PF_KEY_LCTRL, PF_KEY_RCTRL,
    PF_KEY_LALT, PF_KEY_RALT, PF_KEY_CAPSLOCK,
    PF_KEY_ESC, PF_KEY_ENTER, PF_KEY_BACKSPACE, PF_KEY_TAB, PF_KEY_INSERT, PF_KEY_DEL,
    PF_KEY_HOME, PF_KEY_END, PF_KEY_PAGEUP, PF_KEY_PAGEDOWN,
    PF_KEY_UP, PF_KEY_DOWN, PF_KEY_LEFT, PF_KEY_RIGHT,

    // Standard ANSI punctuation / symbols
    PF_KEY_GRAVE, PF_KEY_MINUS, PF_KEY_EQUALS,
    PF_KEY_LBRACKET, PF_KEY_RBRACKET, PF_KEY_BACKSLASH,
    PF_KEY_SEMICOLON, PF_KEY_APOSTROPHE,
    PF_KEY_COMMA, PF_KEY_PERIOD, PF_KEY_SLASH,

    // Numpad
    PF_KEY_KP_0, PF_KEY_KP_1, PF_KEY_KP_2, PF_KEY_KP_3, PF_KEY_KP_4,
    PF_KEY_KP_5, PF_KEY_KP_6, PF_KEY_KP_7, PF_KEY_KP_8, PF_KEY_KP_9,
    PF_KEY_KP_ADD, PF_KEY_KP_SUBTRACT, PF_KEY_KP_MULTIPLY, PF_KEY_KP_DIVIDE,
    PF_KEY_KP_DECIMAL, PF_KEY_KP_ENTER,

    PF_KEY_COUNT
} pf_key;

typedef enum {
    PF_MOUSE_LEFT   = 0,
    PF_MOUSE_RIGHT  = 1,
    PF_MOUSE_MIDDLE = 2,
    PF_MOUSE_X1     = 3,
    PF_MOUSE_X2     = 4,
    PF_MOUSE_COUNT
} pf_mouse_btn;

typedef struct {
    const char* title;
    int32_t     width;
    int32_t     height;
    bool        vsync;
    bool        resizable;
    bool        fullscreen;
    bool        debug_context;
} pf_window_config;

typedef void (*pf_audio_callback)(float* out_stereo, uint32_t frames, void* user_data);
const char* pf_last_error(void);

pf_window*  pf_window_create(const pf_window_config* config);
void        pf_window_destroy(pf_window* win);

bool        pf_window_should_close(const pf_window* win);
void        pf_window_request_close(pf_window* win);
bool        pf_window_is_focused(const pf_window* win);
bool        pf_window_is_minimized(const pf_window* win);
bool        pf_window_is_fullscreen(const pf_window* win);

void        pf_window_poll_events(pf_window* win);
void        pf_window_swap_buffers(pf_window* win);

void        pf_window_get_size(const pf_window* win, int32_t* width, int32_t* height);
void        pf_window_set_title(pf_window* win, const char* utf8_title);
void        pf_window_set_icon(pf_window* win, const uint8_t* rgba, int32_t width, int32_t height);
void        pf_window_set_fullscreen(pf_window* win, bool fullscreen);
void        pf_window_set_vsync(pf_window* win, bool vsync);

void*       pf_gl_proc(const char* name);

bool        pf_key_down(const pf_window* win, pf_key key);
bool        pf_key_pressed(const pf_window* win, pf_key key);
bool        pf_key_released(const pf_window* win, pf_key key);
const char* pf_key_name(pf_key key);

bool        pf_mouse_down(const pf_window* win, pf_mouse_btn btn);
bool        pf_mouse_pressed(const pf_window* win, pf_mouse_btn btn);
bool        pf_mouse_released(const pf_window* win, pf_mouse_btn btn);

void        pf_mouse_pos(const pf_window* win, double* x, double* y);
void        pf_mouse_delta(const pf_window* win, double* dx, double* dy);
double      pf_scroll_delta(const pf_window* win);

void        pf_lock_cursor(pf_window* win, bool locked);
bool        pf_is_cursor_locked(const pf_window* win);

uint32_t    pf_pop_char(pf_window* win);

const char* pf_get_clipboard(void);
void        pf_set_clipboard(const char* utf8_text);

uint64_t    pf_time_ns(void);
double      pf_time_sec(void);
void        pf_sleep_ms(uint32_t ms);

bool        pf_audio_start(uint32_t sample_rate, uint32_t buffer_frames, pf_audio_callback callback, void* user_data);
void        pf_audio_stop(void);
bool        pf_audio_is_running(void);

#ifdef __cplusplus
}
#endif
#endif // PLATFORM_H