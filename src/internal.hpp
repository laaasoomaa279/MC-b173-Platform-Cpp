#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <mmsystem.h>
#include <GL/gl.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "platform.h"

#ifndef WM_DPICHANGED
#define WM_DPICHANGED 0x02E0
#endif

// WGL extension constants (defined locally to avoid third-party headers)
#ifndef WGL_DRAW_TO_WINDOW_ARB
#define WGL_DRAW_TO_WINDOW_ARB              0x2001
#define WGL_ACCELERATION_ARB                0x2003
#define WGL_SUPPORT_OPENGL_ARB              0x2010
#define WGL_DOUBLE_BUFFER_ARB               0x2011
#define WGL_PIXEL_TYPE_ARB                  0x2013
#define WGL_COLOR_BITS_ARB                  0x2014
#define WGL_ALPHA_BITS_ARB                  0x201B
#define WGL_DEPTH_BITS_ARB                  0x2022
#define WGL_STENCIL_BITS_ARB                0x2023
#define WGL_FULL_ACCELERATION_ARB           0x2027
#define WGL_TYPE_RGBA_ARB                   0x202B
#endif

#ifndef WGL_CONTEXT_MAJOR_VERSION_ARB
#define WGL_CONTEXT_MAJOR_VERSION_ARB       0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB       0x2092
#define WGL_CONTEXT_FLAGS_ARB               0x2094
#define WGL_CONTEXT_PROFILE_MASK_ARB        0x9126
#define WGL_CONTEXT_DEBUG_BIT_ARB           0x0001
#define WGL_CONTEXT_FORWARD_COMPATIBLE_BIT_ARB 0x0002
#define WGL_CONTEXT_CORE_PROFILE_BIT_ARB    0x00000001
#endif

using PFNWGLCHOOSEPIXELFORMATARBPROC = BOOL(WINAPI*)(
    HDC, const int*, const FLOAT*, UINT, int*, UINT*);
using PFNWGLCREATECONTEXTATTRIBSARBPROC = HGLRC(WINAPI*)(
    HDC, HGLRC, const int*);
using PFNWGLSWAPINTERVALEXTPROC = BOOL(WINAPI*)(int);

struct pf_window {
    static constexpr size_t kCharQueueCap = 256;

    HWND  hwnd        = nullptr;
    HDC   hdc         = nullptr;
    HGLRC hglrc       = nullptr;
    HICON custom_icon = nullptr;

    int32_t width         = 0;
    int32_t height        = 0;
    bool    should_close  = false;
    bool    is_focused    = false;
    bool    is_minimized  = false;
    bool    is_fullscreen = false;
    bool    vsync         = false;
    bool    resizable     = true;

    WINDOWPLACEMENT saved_placement{};
    DWORD           saved_style    = 0;
    DWORD           saved_ex_style = 0;

    std::array<bool, PF_KEY_COUNT>   key_down{};
    std::array<bool, PF_KEY_COUNT>   key_pressed{};
    std::array<bool, PF_KEY_COUNT>   key_released{};

    std::array<bool, PF_MOUSE_COUNT> mouse_down{};
    std::array<bool, PF_MOUSE_COUNT> mouse_pressed{};
    std::array<bool, PF_MOUSE_COUNT> mouse_released{};

    double mouse_x      = 0.0;
    double mouse_y      = 0.0;
    double mouse_dx     = 0.0;
    double mouse_dy     = 0.0;
    double scroll_delta = 0.0;

    bool cursor_locked = false;
    bool cursor_hidden = false;
    int  capture_count = 0;

    std::array<uint32_t, kCharQueueCap> char_queue{};
    size_t   char_head      = 0;
    size_t   char_tail      = 0;
    uint16_t high_surrogate = 0;
};

namespace pf {

// Error reporting (src/api.cpp)
void        clear_error();
void        set_error(std::string_view message);
void        set_win32_error(std::string_view context);
const char* last_error();

// UTF-8 / UTF-16 utilities (src/window.cpp)
std::wstring utf8_to_wide(std::string_view utf8);
std::string  wide_to_utf8(std::wstring_view wide);

// Window lifecycle (src/window.cpp)
pf_window* window_create(const pf_window_config* config);
void       window_destroy(pf_window* win);
void       window_poll_events(pf_window* win);
void       window_swap_buffers(pf_window* win);
void       window_set_title(pf_window* win, const char* utf8_title);
void       window_set_icon(pf_window* win, const uint8_t* rgba, int32_t width, int32_t height);
void       window_set_fullscreen(pf_window* win, bool fullscreen);

// OpenGL / WGL (src/opengl.cpp)
bool  gl_create_context(pf_window* win, bool debug_context, bool vsync);
void  gl_destroy_context(pf_window* win);
void  gl_set_vsync(pf_window* win, bool vsync);
void* gl_get_proc(const char* name);

// Input & clipboard (src/input.cpp)
void        input_register_raw_mouse(HWND hwnd);
void        input_begin_frame(pf_window* win);
void        input_clear_state(pf_window* win);
void        input_handle_key(pf_window* win, WPARAM wparam, LPARAM lparam, bool down);
void        input_handle_mouse_button(pf_window* win, pf_mouse_btn btn, bool down);
void        input_handle_mouse_move(pf_window* win, LPARAM lparam);
void        input_handle_raw_input(pf_window* win, LPARAM lparam);
void        input_handle_wheel(pf_window* win, WPARAM wparam);
void        input_handle_char(pf_window* win, WPARAM wparam);
void        input_lock_cursor(pf_window* win, bool locked);
void        input_update_cursor_clip(pf_window* win);
uint32_t    input_pop_char(pf_window* win);
const char* input_key_name(pf_key key);
const char* input_get_clipboard();
void        input_set_clipboard(const char* utf8_text);

// Clock (src/clock.cpp)
uint64_t clock_time_ns();
double   clock_time_sec();
void     clock_sleep_ms(uint32_t ms);

// Audio (src/audio.cpp)
bool audio_start(uint32_t sample_rate, uint32_t buffer_frames, pf_audio_callback callback, void* user_data);
void audio_stop();
bool audio_is_running();

} // namespace pf
