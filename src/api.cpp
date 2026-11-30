#include "internal.hpp"

#include <exception>

namespace pf {
namespace {

thread_local std::string g_last_error;

} // namespace

void clear_error() {
    g_last_error.clear();
}

void set_error(std::string_view message) {
    g_last_error.assign(message.data(), message.size());
}

void set_win32_error(std::string_view context) {
    const DWORD err = GetLastError();
    wchar_t* msg_buf = nullptr;
    const DWORD flags = FORMAT_MESSAGE_ALLOCATE_BUFFER |
                        FORMAT_MESSAGE_FROM_SYSTEM |
                        FORMAT_MESSAGE_IGNORE_INSERTS;
    const DWORD len = FormatMessageW(
        flags, nullptr, err, 0, reinterpret_cast<LPWSTR>(&msg_buf), 0, nullptr);

    g_last_error.assign(context.data(), context.size());
    if (len > 0 && msg_buf) {
        std::wstring_view wmsg(msg_buf, len);
        while (!wmsg.empty() && (wmsg.back() == L'\r' || wmsg.back() == L'\n')) {
            wmsg.remove_suffix(1);
        }
        g_last_error += ": ";
        g_last_error += wide_to_utf8(wmsg);
        LocalFree(msg_buf);
    } else if (err != 0) {
        g_last_error += " (Win32 error " + std::to_string(err) + ")";
    }
}

const char* last_error() {
    return g_last_error.c_str();
}

} // namespace pf

extern "C" {

const char* pf_last_error(void) {
    return pf::last_error();
}

pf_window* pf_window_create(const pf_window_config* config) {
    try {
        return pf::window_create(config);
    } catch (const std::exception& e) {
        pf::set_error(e.what());
        return nullptr;
    } catch (...) {
        pf::set_error("Unhandled C++ exception");
        return nullptr;
    }
}

void pf_window_destroy(pf_window* win) {
    pf::window_destroy(win);
}

bool pf_window_should_close(const pf_window* win) {
    return win ? win->should_close : true;
}

void pf_window_request_close(pf_window* win) {
    if (win) win->should_close = true;
}

bool pf_window_is_focused(const pf_window* win) {
    return win ? win->is_focused : false;
}

bool pf_window_is_minimized(const pf_window* win) {
    return win ? win->is_minimized : false;
}

bool pf_window_is_fullscreen(const pf_window* win) {
    return win ? win->is_fullscreen : false;
}

void pf_window_poll_events(pf_window* win) {
    pf::window_poll_events(win);
}

void pf_window_swap_buffers(pf_window* win) {
    pf::window_swap_buffers(win);
}

void pf_window_get_size(const pf_window* win, int32_t* width, int32_t* height) {
    if (width)  *width  = win ? win->width  : 0;
    if (height) *height = win ? win->height : 0;
}

void pf_window_set_title(pf_window* win, const char* utf8_title) {
    try {
        pf::window_set_title(win, utf8_title);
    } catch (const std::exception& e) {
        pf::set_error(e.what());
        return;
    } catch (...) {
        pf::set_error("Unhandled C++ exception");
        return;
    }
}

void pf_window_set_icon(pf_window* win, const uint8_t* rgba, int32_t width, int32_t height) {
    try {
        pf::window_set_icon(win, rgba, width, height);
    } catch (const std::exception& e) {
        pf::set_error(e.what());
        return;
    } catch (...) {
        pf::set_error("Unhandled C++ exception");
        return;
    }
}

void pf_window_set_fullscreen(pf_window* win, bool fullscreen) {
    try {
        pf::window_set_fullscreen(win, fullscreen);
    } catch (const std::exception& e) {
        pf::set_error(e.what());
        return;
    } catch (...) {
        pf::set_error("Unhandled C++ exception");
        return;
    }
}

void pf_window_set_vsync(pf_window* win, bool vsync) {
    pf::gl_set_vsync(win, vsync);
}

void* pf_gl_proc(const char* name) {
    return pf::gl_get_proc(name);
}

bool pf_key_down(const pf_window* win, pf_key key) {
    if (!win || static_cast<uint32_t>(key) >= static_cast<uint32_t>(PF_KEY_COUNT)) return false;
    return win->key_down[static_cast<size_t>(key)];
}

bool pf_key_pressed(const pf_window* win, pf_key key) {
    if (!win || static_cast<uint32_t>(key) >= static_cast<uint32_t>(PF_KEY_COUNT)) return false;
    return win->key_pressed[static_cast<size_t>(key)];
}

bool pf_key_released(const pf_window* win, pf_key key) {
    if (!win || static_cast<uint32_t>(key) >= static_cast<uint32_t>(PF_KEY_COUNT)) return false;
    return win->key_released[static_cast<size_t>(key)];
}

const char* pf_key_name(pf_key key) {
    return pf::input_key_name(key);
}

bool pf_mouse_down(const pf_window* win, pf_mouse_btn btn) {
    if (!win || static_cast<uint32_t>(btn) >= static_cast<uint32_t>(PF_MOUSE_COUNT)) return false;
    return win->mouse_down[static_cast<size_t>(btn)];
}

bool pf_mouse_pressed(const pf_window* win, pf_mouse_btn btn) {
    if (!win || static_cast<uint32_t>(btn) >= static_cast<uint32_t>(PF_MOUSE_COUNT)) return false;
    return win->mouse_pressed[static_cast<size_t>(btn)];
}

bool pf_mouse_released(const pf_window* win, pf_mouse_btn btn) {
    if (!win || static_cast<uint32_t>(btn) >= static_cast<uint32_t>(PF_MOUSE_COUNT)) return false;
    return win->mouse_released[static_cast<size_t>(btn)];
}

void pf_mouse_pos(const pf_window* win, double* x, double* y) {
    if (x) *x = win ? win->mouse_x : 0.0;
    if (y) *y = win ? win->mouse_y : 0.0;
}

void pf_mouse_delta(const pf_window* win, double* dx, double* dy) {
    if (dx) *dx = win ? win->mouse_dx : 0.0;
    if (dy) *dy = win ? win->mouse_dy : 0.0;
}

double pf_scroll_delta(const pf_window* win) {
    return win ? win->scroll_delta : 0.0;
}

void pf_lock_cursor(pf_window* win, bool locked) {
    pf::input_lock_cursor(win, locked);
}

bool pf_is_cursor_locked(const pf_window* win) {
    return win ? win->cursor_locked : false;
}

uint32_t pf_pop_char(pf_window* win) {
    return pf::input_pop_char(win);
}

const char* pf_get_clipboard(void) {
    try {
        return pf::input_get_clipboard();
    } catch (const std::exception& e) {
        pf::set_error(e.what());
        return "";
    } catch (...) {
        pf::set_error("Unhandled C++ exception");
        return "";
    }
}

void pf_set_clipboard(const char* utf8_text) {
    try {
        pf::input_set_clipboard(utf8_text);
    } catch (const std::exception& e) {
        pf::set_error(e.what());
        return;
    } catch (...) {
        pf::set_error("Unhandled C++ exception");
        return;
    }
}

uint64_t pf_time_ns(void) {
    return pf::clock_time_ns();
}

double pf_time_sec(void) {
    return pf::clock_time_sec();
}

void pf_sleep_ms(uint32_t ms) {
    pf::clock_sleep_ms(ms);
}

bool pf_audio_start(uint32_t sample_rate, uint32_t buffer_frames,
                    pf_audio_callback callback, void* user_data) {
    try {
        return pf::audio_start(sample_rate, buffer_frames, callback, user_data);
    } catch (const std::exception& e) {
        pf::set_error(e.what());
        return false;
    } catch (...) {
        pf::set_error("Unhandled C++ exception");
        return false;
    }
}

void pf_audio_stop(void) {
    pf::audio_stop();
}

bool pf_audio_is_running(void) {
    return pf::audio_is_running();
}

} // extern "C"
