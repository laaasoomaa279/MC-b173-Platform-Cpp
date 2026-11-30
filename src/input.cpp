#include "internal.hpp"

#include <algorithm>
#include <cstring>

namespace pf {
namespace {

pf_key map_scancode(uint32_t scancode, bool extended) {
    if (extended) {
        switch (scancode) {
            case 0x1C: return PF_KEY_KP_ENTER;
            case 0x1D: return PF_KEY_RCTRL;
            case 0x35: return PF_KEY_KP_DIVIDE;
            case 0x38: return PF_KEY_RALT;
            case 0x47: return PF_KEY_HOME;
            case 0x48: return PF_KEY_UP;
            case 0x49: return PF_KEY_PAGEUP;
            case 0x4B: return PF_KEY_LEFT;
            case 0x4D: return PF_KEY_RIGHT;
            case 0x4F: return PF_KEY_END;
            case 0x50: return PF_KEY_DOWN;
            case 0x51: return PF_KEY_PAGEDOWN;
            case 0x52: return PF_KEY_INSERT;
            case 0x53: return PF_KEY_DEL;
            default:   return PF_KEY_UNKNOWN;
        }
    }

    switch (scancode) {
        case 0x01: return PF_KEY_ESC;
        case 0x02: return PF_KEY_1;
        case 0x03: return PF_KEY_2;
        case 0x04: return PF_KEY_3;
        case 0x05: return PF_KEY_4;
        case 0x06: return PF_KEY_5;
        case 0x07: return PF_KEY_6;
        case 0x08: return PF_KEY_7;
        case 0x09: return PF_KEY_8;
        case 0x0A: return PF_KEY_9;
        case 0x0B: return PF_KEY_0;
        case 0x0C: return PF_KEY_MINUS;
        case 0x0D: return PF_KEY_EQUALS;
        case 0x0E: return PF_KEY_BACKSPACE;
        case 0x0F: return PF_KEY_TAB;
        case 0x10: return PF_KEY_Q;
        case 0x11: return PF_KEY_W;
        case 0x12: return PF_KEY_E;
        case 0x13: return PF_KEY_R;
        case 0x14: return PF_KEY_T;
        case 0x15: return PF_KEY_Y;
        case 0x16: return PF_KEY_U;
        case 0x17: return PF_KEY_I;
        case 0x18: return PF_KEY_O;
        case 0x19: return PF_KEY_P;
        case 0x1A: return PF_KEY_LBRACKET;
        case 0x1B: return PF_KEY_RBRACKET;
        case 0x1C: return PF_KEY_ENTER;
        case 0x1D: return PF_KEY_LCTRL;
        case 0x1E: return PF_KEY_A;
        case 0x1F: return PF_KEY_S;
        case 0x20: return PF_KEY_D;
        case 0x21: return PF_KEY_F;
        case 0x22: return PF_KEY_G;
        case 0x23: return PF_KEY_H;
        case 0x24: return PF_KEY_J;
        case 0x25: return PF_KEY_K;
        case 0x26: return PF_KEY_L;
        case 0x27: return PF_KEY_SEMICOLON;
        case 0x28: return PF_KEY_APOSTROPHE;
        case 0x29: return PF_KEY_GRAVE;
        case 0x2A: return PF_KEY_LSHIFT;
        case 0x2B: return PF_KEY_BACKSLASH;
        case 0x2C: return PF_KEY_Z;
        case 0x2D: return PF_KEY_X;
        case 0x2E: return PF_KEY_C;
        case 0x2F: return PF_KEY_V;
        case 0x30: return PF_KEY_B;
        case 0x31: return PF_KEY_N;
        case 0x32: return PF_KEY_M;
        case 0x33: return PF_KEY_COMMA;
        case 0x34: return PF_KEY_PERIOD;
        case 0x35: return PF_KEY_SLASH;
        case 0x36: return PF_KEY_RSHIFT;
        case 0x37: return PF_KEY_KP_MULTIPLY;
        case 0x38: return PF_KEY_LALT;
        case 0x39: return PF_KEY_SPACE;
        case 0x3A: return PF_KEY_CAPSLOCK;
        case 0x3B: return PF_KEY_F1;
        case 0x3C: return PF_KEY_F2;
        case 0x3D: return PF_KEY_F3;
        case 0x3E: return PF_KEY_F4;
        case 0x3F: return PF_KEY_F5;
        case 0x40: return PF_KEY_F6;
        case 0x41: return PF_KEY_F7;
        case 0x42: return PF_KEY_F8;
        case 0x43: return PF_KEY_F9;
        case 0x44: return PF_KEY_F10;
        case 0x47: return PF_KEY_KP_7;
        case 0x48: return PF_KEY_KP_8;
        case 0x49: return PF_KEY_KP_9;
        case 0x4A: return PF_KEY_KP_SUBTRACT;
        case 0x4B: return PF_KEY_KP_4;
        case 0x4C: return PF_KEY_KP_5;
        case 0x4D: return PF_KEY_KP_6;
        case 0x4E: return PF_KEY_KP_ADD;
        case 0x4F: return PF_KEY_KP_1;
        case 0x50: return PF_KEY_KP_2;
        case 0x51: return PF_KEY_KP_3;
        case 0x52: return PF_KEY_KP_0;
        case 0x53: return PF_KEY_KP_DECIMAL;
        case 0x57: return PF_KEY_F11;
        case 0x58: return PF_KEY_F12;
        default:   return PF_KEY_UNKNOWN;
    }
}

void push_char(pf_window* win, uint32_t cp) {
    const size_t next_tail = (win->char_tail + 1) % pf_window::kCharQueueCap;
    if (next_tail == win->char_head) {
        win->char_head = (win->char_head + 1) % pf_window::kCharQueueCap;
    }
    win->char_queue[win->char_tail] = cp;
    win->char_tail = next_tail;
}

} // namespace

void input_register_raw_mouse(HWND hwnd) {
    RAWINPUTDEVICE rid{};
    rid.usUsagePage = 0x01; // Generic Desktop Controls
    rid.usUsage     = 0x02; // Mouse
    rid.dwFlags     = 0;    // Foreground only
    rid.hwndTarget  = hwnd;
    RegisterRawInputDevices(&rid, 1, sizeof(rid));
}

void input_begin_frame(pf_window* win) {
    win->key_pressed.fill(false);
    win->key_released.fill(false);
    win->mouse_pressed.fill(false);
    win->mouse_released.fill(false);
    win->mouse_dx     = 0.0;
    win->mouse_dy     = 0.0;
    win->scroll_delta = 0.0;
}

void input_clear_state(pf_window* win) {
    win->key_down.fill(false);
    win->mouse_down.fill(false);
    win->high_surrogate = 0;
}

void input_handle_key(pf_window* win, WPARAM /*wparam*/, LPARAM lparam, bool down) {
    const uint32_t scancode = static_cast<uint32_t>((lparam >> 16) & 0xFF);
    const bool extended     = (lparam & (1 << 24)) != 0;
    const pf_key key        = map_scancode(scancode, extended);
    if (key == PF_KEY_UNKNOWN || static_cast<uint32_t>(key) >= static_cast<uint32_t>(PF_KEY_COUNT)) return;

    if (down) {
        if (!win->key_down[key]) {
            win->key_pressed[key] = true;
        }
        win->key_down[key] = true;
    } else {
        if (win->key_down[key]) {
            win->key_released[key] = true;
        }
        win->key_down[key] = false;
    }
}

void input_handle_mouse_button(pf_window* win, pf_mouse_btn btn, bool down) {
    if (static_cast<uint32_t>(btn) >= static_cast<uint32_t>(PF_MOUSE_COUNT)) return;
    if (down) {
        if (!win->mouse_down[btn]) {
            win->mouse_pressed[btn] = true;
        }
        win->mouse_down[btn] = true;
    } else {
        if (win->mouse_down[btn]) {
            win->mouse_released[btn] = true;
        }
        win->mouse_down[btn] = false;
    }
}

void input_handle_mouse_move(pf_window* win, LPARAM lparam) {
    const double x = static_cast<double>(static_cast<int16_t>(LOWORD(lparam)));
    const double y = static_cast<double>(static_cast<int16_t>(HIWORD(lparam)));
    const double max_x = static_cast<double>(std::max<int32_t>(0, win->width));
    const double max_y = static_cast<double>(std::max<int32_t>(0, win->height));
    win->mouse_x = std::clamp(x, 0.0, max_x);
    win->mouse_y = std::clamp(y, 0.0, max_y);
}

void input_handle_raw_input(pf_window* win, LPARAM lparam) {
    UINT size = 0;
    if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lparam), RID_INPUT,
                        nullptr, &size, sizeof(RAWINPUTHEADER)) != 0 || size == 0) {
        return;
    }
    if (size > sizeof(RAWINPUT)) return;

    RAWINPUT raw{};
    if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lparam), RID_INPUT,
                        &raw, &size, sizeof(RAWINPUTHEADER)) != size) {
        return;
    }
    if (raw.header.dwType == RIM_TYPEMOUSE &&
        (raw.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) == 0) {
        win->mouse_dx += static_cast<double>(raw.data.mouse.lLastX);
        win->mouse_dy += static_cast<double>(raw.data.mouse.lLastY);
    }
}

void input_handle_wheel(pf_window* win, WPARAM wparam) {
    const int16_t delta = static_cast<int16_t>(HIWORD(wparam));
    win->scroll_delta += static_cast<double>(delta) / static_cast<double>(WHEEL_DELTA);
}

void input_handle_char(pf_window* win, WPARAM wparam) {
    const uint16_t unit = static_cast<uint16_t>(wparam & 0xFFFF);
    if (unit >= 0xD800 && unit <= 0xDBFF) {
        win->high_surrogate = unit;
        return;
    }
    if (unit >= 0xDC00 && unit <= 0xDFFF) {
        if (win->high_surrogate != 0) {
            const uint32_t cp = 0x10000U +
                ((static_cast<uint32_t>(win->high_surrogate - 0xD800) << 10) |
                 static_cast<uint32_t>(unit - 0xDC00));
            win->high_surrogate = 0;
            push_char(win, cp);
        }
        return;
    }
    win->high_surrogate = 0;
    const uint32_t cp = static_cast<uint32_t>(unit);
    if (cp < 0x20 || cp == 0x7F) return;
    push_char(win, cp);
}

uint32_t input_pop_char(pf_window* win) {
    if (!win || win->char_head == win->char_tail) return 0;
    const uint32_t cp = win->char_queue[win->char_head];
    win->char_head = (win->char_head + 1) % pf_window::kCharQueueCap;
    return cp;
}

void input_update_cursor_clip(pf_window* win) {
    if (!win || !win->hwnd) return;
    RECT rc{};
    GetClientRect(win->hwnd, &rc);
    POINT tl{ rc.left, rc.top };
    POINT br{ rc.right, rc.bottom };
    ClientToScreen(win->hwnd, &tl);
    ClientToScreen(win->hwnd, &br);
    RECT clip{ tl.x, tl.y, br.x, br.y };
    ClipCursor(&clip);
}

void input_lock_cursor(pf_window* win, bool locked) {
    if (!win || !win->hwnd) return;
    if (locked == win->cursor_locked) return;
    if (locked && (!win->is_focused || win->is_minimized)) return;

    win->cursor_locked = locked;
    if (locked) {
        input_update_cursor_clip(win);
        if (!win->cursor_hidden) {
            ShowCursor(FALSE);
            win->cursor_hidden = true;
        }
        POINT center{ win->width / 2, win->height / 2 };
        ClientToScreen(win->hwnd, &center);
        SetCursorPos(center.x, center.y);
    } else {
        ClipCursor(nullptr);
        if (win->cursor_hidden) {
            ShowCursor(TRUE);
            win->cursor_hidden = false;
        }
    }
}

const char* input_key_name(pf_key key) {
    static constexpr std::array<const char*, PF_KEY_COUNT> kNames = {
        "Unknown",
        "A","B","C","D","E","F","G","H","I","J","K","L","M",
        "N","O","P","Q","R","S","T","U","V","W","X","Y","Z",
        "0","1","2","3","4","5","6","7","8","9",
        "F1","F2","F3","F4","F5","F6","F7","F8","F9","F10","F11","F12",
        "Space","LShift","RShift","LCtrl","RCtrl","LAlt","RAlt","CapsLock",
        "Esc","Enter","Backspace","Tab","Insert","Delete",
        "Home","End","PageUp","PageDown","Up","Down","Left","Right",
        "`","-","=","[","]","\\",";","'",",",".","/",
        "KP 0","KP 1","KP 2","KP 3","KP 4","KP 5","KP 6","KP 7","KP 8","KP 9",
        "KP +","KP -","KP *","KP /","KP .","KP Enter"
    };
    if (static_cast<uint32_t>(key) >= static_cast<uint32_t>(PF_KEY_COUNT)) return "Unknown";
    return kNames[static_cast<size_t>(key)];
}

const char* input_get_clipboard() {
    thread_local std::string g_clip_buf;
    g_clip_buf.clear();

    if (!OpenClipboard(nullptr)) return "";
    HANDLE hdata = GetClipboardData(CF_UNICODETEXT);
    if (hdata) {
        const auto* wstr = static_cast<const wchar_t*>(GlobalLock(hdata));
        if (wstr) {
            g_clip_buf = wide_to_utf8(wstr);
            GlobalUnlock(hdata);
        }
    }
    CloseClipboard();
    return g_clip_buf.c_str();
}

void input_set_clipboard(const char* utf8_text) {
    if (!OpenClipboard(nullptr)) return;
    EmptyClipboard();

    std::wstring wide = utf8_to_wide(utf8_text ? utf8_text : "");
    const size_t bytes = (wide.size() + 1) * sizeof(wchar_t);
    HGLOBAL hmem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (hmem) {
        void* dst = GlobalLock(hmem);
        if (dst) {
            std::memcpy(dst, wide.c_str(), bytes);
            GlobalUnlock(hmem);
            if (!SetClipboardData(CF_UNICODETEXT, hmem)) {
                GlobalFree(hmem);
            }
        } else {
            GlobalFree(hmem);
        }
    }
    CloseClipboard();
}

} // namespace pf
