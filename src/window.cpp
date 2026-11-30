#include "internal.hpp"

#include <cstring>
#include <vector>

namespace pf {
namespace {

constexpr const wchar_t* kWindowClassName = L"MC_b173_PlatformWindowClass";

void enable_dpi_awareness() {
    static bool initialized = false;
    if (initialized) return;
    initialized = true;

    using SetProcessDpiAwarenessContextFn = BOOL(WINAPI*)(HANDLE);
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32) {
        auto fn = reinterpret_cast<SetProcessDpiAwarenessContextFn>(
            reinterpret_cast<void*>(GetProcAddress(user32, "SetProcessDpiAwarenessContext")));
        // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 == ((DPI_AWARENESS_CONTEXT)-4)
        if (fn && fn(reinterpret_cast<HANDLE>(static_cast<intptr_t>(-4)))) {
            return;
        }
    }
    SetProcessDPIAware();
}

void handle_mouse_btn(pf_window* win, pf_mouse_btn btn, bool down) {
    if (static_cast<uint32_t>(btn) >= static_cast<uint32_t>(PF_MOUSE_COUNT)) {
        return;
    }
    const bool was_down = win->mouse_down[btn];
    input_handle_mouse_button(win, btn, down);
    if (down) {
        if (!was_down) {
            ++win->capture_count;
            if (win->capture_count == 1) {
                SetCapture(win->hwnd);
            }
        }
    } else {
        if (was_down && win->capture_count > 0) {
            --win->capture_count;
            if (win->capture_count == 0 && GetCapture() == win->hwnd) {
                ReleaseCapture();
            }
        }
    }
}

LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    pf_window* win = reinterpret_cast<pf_window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lparam);
        win = static_cast<pf_window*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(win));
        return DefWindowProcW(hwnd, msg, wparam, lparam);
    }

    if (!win) {
        return DefWindowProcW(hwnd, msg, wparam, lparam);
    }

    switch (msg) {
        case WM_CLOSE:
            win->should_close = true;
            return 0;

        case WM_SIZE:
            win->width = static_cast<int32_t>(LOWORD(lparam));
            win->height = static_cast<int32_t>(HIWORD(lparam));
            win->is_minimized = (wparam == SIZE_MINIMIZED) || (IsIconic(hwnd) != FALSE);
            if (win->cursor_locked && !win->is_minimized) {
                input_update_cursor_clip(win);
            }
            return 0;

        case WM_MOVE:
            if (win->cursor_locked && !win->is_minimized) {
                input_update_cursor_clip(win);
            }
            return 0;

        case WM_SETFOCUS:
            win->is_focused = true;
            return 0;

        case WM_KILLFOCUS:
            win->is_focused = false;
            if (win->cursor_locked) {
                input_lock_cursor(win, false);
            }
            win->capture_count = 0;
            if (GetCapture() == hwnd) {
                ReleaseCapture();
            }
            input_clear_state(win);
            return 0;

        case WM_CAPTURECHANGED:
            win->capture_count = 0;
            input_clear_state(win);
            return 0;

        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
            input_handle_key(win, wparam, lparam, true);
            if (msg == WM_SYSKEYDOWN && wparam == VK_F4) {
                return DefWindowProcW(hwnd, msg, wparam, lparam);
            }
            return 0;

        case WM_KEYUP:
        case WM_SYSKEYUP:
            input_handle_key(win, wparam, lparam, false);
            return 0;

        case WM_CHAR:
            input_handle_char(win, wparam);
            return 0;

        case WM_SYSCHAR:
            return 0;

        case WM_DPICHANGED: {
            const RECT* suggested = reinterpret_cast<const RECT*>(lparam);
            SetWindowPos(
                hwnd, nullptr,
                suggested->left, suggested->top,
                suggested->right - suggested->left,
                suggested->bottom - suggested->top,
                SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }

        case WM_LBUTTONDOWN: handle_mouse_btn(win, PF_MOUSE_LEFT, true);   return 0;
        case WM_LBUTTONUP:   handle_mouse_btn(win, PF_MOUSE_LEFT, false);  return 0;
        case WM_RBUTTONDOWN: handle_mouse_btn(win, PF_MOUSE_RIGHT, true);  return 0;
        case WM_RBUTTONUP:   handle_mouse_btn(win, PF_MOUSE_RIGHT, false); return 0;
        case WM_MBUTTONDOWN: handle_mouse_btn(win, PF_MOUSE_MIDDLE, true); return 0;
        case WM_MBUTTONUP:   handle_mouse_btn(win, PF_MOUSE_MIDDLE, false); return 0;

        case WM_XBUTTONDOWN:
        case WM_XBUTTONUP: {
            const pf_mouse_btn btn = (GET_XBUTTON_WPARAM(wparam) == XBUTTON1)
                ? PF_MOUSE_X1 : PF_MOUSE_X2;
            handle_mouse_btn(win, btn, msg == WM_XBUTTONDOWN);
            return TRUE;
        }

        case WM_MOUSEMOVE:
            input_handle_mouse_move(win, lparam);
            return 0;

        case WM_MOUSEWHEEL:
            input_handle_wheel(win, wparam);
            return 0;

        case WM_INPUT:
            input_handle_raw_input(win, lparam);
            return DefWindowProcW(hwnd, msg, wparam, lparam);

        case WM_ERASEBKGND:
            return 1;

        default:
            return DefWindowProcW(hwnd, msg, wparam, lparam);
    }
}

bool register_window_class(HINSTANCE hinst) {
    static bool registered = false;
    if (registered) return true;

    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(WNDCLASSEXW);
    wc.style         = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = window_proc;
    wc.hInstance     = hinst;
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kWindowClassName;

    if (!RegisterClassExW(&wc)) {
        set_win32_error("RegisterClassExW failed");
        return false;
    }
    registered = true;
    return true;
}

} // namespace

std::wstring utf8_to_wide(std::string_view utf8) {
    if (utf8.empty()) return {};
    int needed = MultiByteToWideChar(
        CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    if (needed <= 0) return {};
    std::wstring wide(static_cast<size_t>(needed), L'\0');
    MultiByteToWideChar(
        CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), wide.data(), needed);
    return wide;
}

std::string wide_to_utf8(std::wstring_view wide) {
    if (wide.empty()) return {};
    int needed = WideCharToMultiByte(
        CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
    if (needed <= 0) return {};
    std::string utf8(static_cast<size_t>(needed), '\0');
    WideCharToMultiByte(
        CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), utf8.data(), needed, nullptr, nullptr);
    return utf8;
}

pf_window* window_create(const pf_window_config* config) {
    clear_error();
    if (!config) {
        set_error("pf_window_create: config is null");
        return nullptr;
    }
    if (config->width <= 0 || config->height <= 0) {
        set_error("pf_window_create: width and height must be positive");
        return nullptr;
    }

    enable_dpi_awareness();
    HINSTANCE hinst = GetModuleHandleW(nullptr);
    if (!register_window_class(hinst)) {
        return nullptr;
    }

    auto* win = new pf_window{};
    win->width     = config->width;
    win->height    = config->height;
    win->resizable = config->resizable;

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    if (config->resizable) {
        style |= WS_THICKFRAME | WS_MAXIMIZEBOX;
    }
    DWORD ex_style = WS_EX_APPWINDOW;

    RECT rc{ 0, 0, config->width, config->height };
    using AdjustWindowRectExForDpiFn = BOOL(WINAPI*)(LPRECT, DWORD, BOOL, DWORD, UINT);
    using GetDpiForSystemFn          = UINT(WINAPI*)();
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    AdjustWindowRectExForDpiFn adjust_dpi_fn = nullptr;
    GetDpiForSystemFn          get_dpi_fn    = nullptr;
    if (user32) {
        adjust_dpi_fn = reinterpret_cast<AdjustWindowRectExForDpiFn>(
            reinterpret_cast<void*>(GetProcAddress(user32, "AdjustWindowRectExForDpi")));
        get_dpi_fn = reinterpret_cast<GetDpiForSystemFn>(
            reinterpret_cast<void*>(GetProcAddress(user32, "GetDpiForSystem")));
    }
    const UINT dpi = (adjust_dpi_fn && get_dpi_fn) ? get_dpi_fn() : 0;
    if (dpi == 0 || !adjust_dpi_fn(&rc, style, FALSE, ex_style, dpi)) {
        AdjustWindowRectEx(&rc, style, FALSE, ex_style);
    }

    std::wstring title = utf8_to_wide(config->title ? config->title : "MC-b173");
    win->hwnd = CreateWindowExW(
        ex_style, kWindowClassName, title.c_str(), style,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rc.right - rc.left, rc.bottom - rc.top,
        nullptr, nullptr, hinst, win);

    if (!win->hwnd) {
        set_win32_error("CreateWindowExW failed");
        delete win;
        return nullptr;
    }

    win->hdc = GetDC(win->hwnd);
    if (!win->hdc) {
        set_win32_error("GetDC failed");
        DestroyWindow(win->hwnd);
        delete win;
        return nullptr;
    }

    if (!gl_create_context(win, config->debug_context, config->vsync)) {
        ReleaseDC(win->hwnd, win->hdc);
        DestroyWindow(win->hwnd);
        delete win;
        return nullptr;
    }

    input_register_raw_mouse(win->hwnd);

    ShowWindow(win->hwnd, SW_SHOW);
    UpdateWindow(win->hwnd);
    win->is_focused   = (GetForegroundWindow() == win->hwnd);
    win->is_minimized = (IsIconic(win->hwnd) != FALSE);

    if (config->fullscreen) {
        window_set_fullscreen(win, true);
    }

    return win;
}

void window_destroy(pf_window* win) {
    if (!win) return;
    if (win->cursor_locked) {
        input_lock_cursor(win, false);
    }
    gl_destroy_context(win);
    if (win->hwnd && win->hdc) {
        ReleaseDC(win->hwnd, win->hdc);
    }
    if (win->hwnd) {
        DestroyWindow(win->hwnd);
    }
    if (win->custom_icon) {
        DestroyIcon(win->custom_icon);
    }
    delete win;
}

void window_poll_events(pf_window* win) {
    if (!win) return;
    input_begin_frame(win);

    MSG msg{};
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            win->should_close = true;
            break;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

void window_swap_buffers(pf_window* win) {
    if (win && win->hdc) {
        SwapBuffers(win->hdc);
    }
}

void window_set_title(pf_window* win, const char* utf8_title) {
    if (!win || !win->hwnd) return;
    std::wstring wide = utf8_to_wide(utf8_title ? utf8_title : "");
    SetWindowTextW(win->hwnd, wide.c_str());
}

void window_set_icon(pf_window* win, const uint8_t* rgba, int32_t width, int32_t height) {
    if (!win || !win->hwnd || !rgba || width <= 0 || height <= 0) return;

    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth       = width;
    bmi.bmiHeader.biHeight      = -height; // top-down DIB
    bmi.bmiHeader.biPlanes      = 1;
    bmi.bmiHeader.biBitCount    = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* bits = nullptr;
    HBITMAP color_bmp = CreateDIBSection(win->hdc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!color_bmp || !bits) {
        set_win32_error("CreateDIBSection failed for window icon");
        return;
    }

    auto* dst = static_cast<uint8_t*>(bits);
    const size_t pixel_count = static_cast<size_t>(width) * static_cast<size_t>(height);
    for (size_t i = 0; i < pixel_count; ++i) {
        dst[i * 4 + 0] = rgba[i * 4 + 2]; // B
        dst[i * 4 + 1] = rgba[i * 4 + 1]; // G
        dst[i * 4 + 2] = rgba[i * 4 + 0]; // R
        dst[i * 4 + 3] = rgba[i * 4 + 3]; // A
    }

    std::vector<uint8_t> mask(
        static_cast<size_t>((width + 15) / 16 * 2) * static_cast<size_t>(height), 0);
    HBITMAP mask_bmp = CreateBitmap(width, height, 1, 1, mask.data());
    ICONINFO ii{};
    ii.fIcon    = TRUE;
    ii.hbmMask  = mask_bmp;
    ii.hbmColor = color_bmp;

    HICON icon = CreateIconIndirect(&ii);
    DeleteObject(color_bmp);
    if (mask_bmp) DeleteObject(mask_bmp);

    if (!icon) {
        set_win32_error("CreateIconIndirect failed");
        return;
    }

    SendMessageW(win->hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(icon));
    SendMessageW(win->hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(icon));
    if (win->custom_icon) {
        DestroyIcon(win->custom_icon);
    }
    win->custom_icon = icon;
}

void window_set_fullscreen(pf_window* win, bool fullscreen) {
    if (!win || !win->hwnd || win->is_fullscreen == fullscreen) return;

    if (fullscreen) {
        win->saved_placement.length = sizeof(WINDOWPLACEMENT);
        GetWindowPlacement(win->hwnd, &win->saved_placement);
        win->saved_style    = static_cast<DWORD>(GetWindowLongPtrW(win->hwnd, GWL_STYLE));
        win->saved_ex_style = static_cast<DWORD>(GetWindowLongPtrW(win->hwnd, GWL_EXSTYLE));

        MONITORINFO mi{};
        mi.cbSize = sizeof(MONITORINFO);
        GetMonitorInfoW(MonitorFromWindow(win->hwnd, MONITOR_DEFAULTTOPRIMARY), &mi);

        const DWORD stripped_style = WS_OVERLAPPEDWINDOW | WS_MAXIMIZE | WS_MINIMIZE;
        SetWindowLongPtrW(win->hwnd, GWL_STYLE,
            static_cast<LONG_PTR>((win->saved_style & ~stripped_style) | WS_POPUP | WS_VISIBLE));
        SetWindowPos(
            win->hwnd, HWND_TOP,
            mi.rcMonitor.left, mi.rcMonitor.top,
            mi.rcMonitor.right - mi.rcMonitor.left,
            mi.rcMonitor.bottom - mi.rcMonitor.top,
            SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    } else {
        SetWindowLongPtrW(win->hwnd, GWL_STYLE, static_cast<LONG_PTR>(win->saved_style));
        SetWindowLongPtrW(win->hwnd, GWL_EXSTYLE, static_cast<LONG_PTR>(win->saved_ex_style));
        SetWindowPlacement(win->hwnd, &win->saved_placement);
        SetWindowPos(
            win->hwnd, nullptr, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }

    win->is_fullscreen = fullscreen;
    RECT rc{};
    GetClientRect(win->hwnd, &rc);
    win->width  = rc.right - rc.left;
    win->height = rc.bottom - rc.top;
    if (win->cursor_locked) {
        input_update_cursor_clip(win);
    }
}

} // namespace pf
