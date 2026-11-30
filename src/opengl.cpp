#include "internal.hpp"

namespace pf {
namespace {

PFNWGLCHOOSEPIXELFORMATARBPROC    g_wglChoosePixelFormatARB    = nullptr;
PFNWGLCREATECONTEXTATTRIBSARBPROC g_wglCreateContextAttribsARB = nullptr;
PFNWGLSWAPINTERVALEXTPROC         g_wglSwapIntervalEXT         = nullptr;

bool is_valid_wgl_proc(void* proc) {
    const auto addr = reinterpret_cast<uintptr_t>(proc);
    return addr != 0 && addr != 1 && addr != 2 && addr != 3 &&
           addr != static_cast<uintptr_t>(-1);
}

bool load_wgl_extensions() {
    if (g_wglChoosePixelFormatARB && g_wglCreateContextAttribsARB) {
        return true;
    }

    HINSTANCE hinst = GetModuleHandleW(nullptr);
    constexpr const wchar_t* kDummyClass = L"MC_b173_WGLDummyClass";

    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(WNDCLASSEXW);
    wc.style         = CS_OWNDC;
    wc.lpfnWndProc   = DefWindowProcW;
    wc.hInstance     = hinst;
    wc.lpszClassName = kDummyClass;
    RegisterClassExW(&wc);

    HWND dummy_hwnd = CreateWindowExW(
        0, kDummyClass, L"", WS_OVERLAPPEDWINDOW,
        0, 0, 1, 1, nullptr, nullptr, hinst, nullptr);
    if (!dummy_hwnd) {
        set_win32_error("Failed to create dummy WGL window");
        return false;
    }

    HDC dummy_dc = GetDC(dummy_hwnd);
    PIXELFORMATDESCRIPTOR pfd{};
    pfd.nSize        = sizeof(PIXELFORMATDESCRIPTOR);
    pfd.nVersion     = 1;
    pfd.dwFlags      = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType   = PFD_TYPE_RGBA;
    pfd.cColorBits   = 32;
    pfd.cAlphaBits   = 8;
    pfd.cDepthBits   = 24;
    pfd.cStencilBits = 8;
    pfd.iLayerType   = PFD_MAIN_PLANE;

    int pf_index = ChoosePixelFormat(dummy_dc, &pfd);
    if (pf_index == 0 || !SetPixelFormat(dummy_dc, pf_index, &pfd)) {
        set_win32_error("Failed to set dummy pixel format");
        ReleaseDC(dummy_hwnd, dummy_dc);
        DestroyWindow(dummy_hwnd);
        return false;
    }

    HGLRC dummy_rc = wglCreateContext(dummy_dc);
    if (!dummy_rc || !wglMakeCurrent(dummy_dc, dummy_rc)) {
        set_win32_error("Failed to create dummy WGL context");
        if (dummy_rc) wglDeleteContext(dummy_rc);
        ReleaseDC(dummy_hwnd, dummy_dc);
        DestroyWindow(dummy_hwnd);
        return false;
    }

    auto load_wgl_fn = [](const char* name) -> void* {
        void* p = reinterpret_cast<void*>(wglGetProcAddress(name));
        return is_valid_wgl_proc(p) ? p : nullptr;
    };

    g_wglChoosePixelFormatARB = reinterpret_cast<PFNWGLCHOOSEPIXELFORMATARBPROC>(
        load_wgl_fn("wglChoosePixelFormatARB"));
    g_wglCreateContextAttribsARB = reinterpret_cast<PFNWGLCREATECONTEXTATTRIBSARBPROC>(
        load_wgl_fn("wglCreateContextAttribsARB"));
    g_wglSwapIntervalEXT = reinterpret_cast<PFNWGLSWAPINTERVALEXTPROC>(
        load_wgl_fn("wglSwapIntervalEXT"));

    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(dummy_rc);
    ReleaseDC(dummy_hwnd, dummy_dc);
    DestroyWindow(dummy_hwnd);

    if (!g_wglChoosePixelFormatARB || !g_wglCreateContextAttribsARB) {
        set_error("Required WGL ARB extensions (wglChoosePixelFormatARB / wglCreateContextAttribsARB) unavailable");
        return false;
    }
    return true;
}

} // namespace

bool gl_create_context(pf_window* win, bool debug_context, bool vsync) {
    if (!win || !win->hdc) {
        set_error("gl_create_context: invalid window or HDC");
        return false;
    }

    if (!load_wgl_extensions()) {
        return false;
    }

    const int pixel_attribs[] = {
        WGL_DRAW_TO_WINDOW_ARB, GL_TRUE,
        WGL_SUPPORT_OPENGL_ARB, GL_TRUE,
        WGL_DOUBLE_BUFFER_ARB,  GL_TRUE,
        WGL_ACCELERATION_ARB,   WGL_FULL_ACCELERATION_ARB,
        WGL_PIXEL_TYPE_ARB,     WGL_TYPE_RGBA_ARB,
        WGL_COLOR_BITS_ARB,     24,
        WGL_ALPHA_BITS_ARB,     8,
        WGL_DEPTH_BITS_ARB,     24,
        WGL_STENCIL_BITS_ARB,   8,
        0
    };

    int pixel_format = 0;
    UINT num_formats = 0;
    if (!g_wglChoosePixelFormatARB(win->hdc, pixel_attribs, nullptr, 1, &pixel_format, &num_formats) ||
        num_formats == 0) {
        set_win32_error("wglChoosePixelFormatARB failed");
        return false;
    }

    PIXELFORMATDESCRIPTOR pfd{};
    DescribePixelFormat(win->hdc, pixel_format, sizeof(pfd), &pfd);
    if (!SetPixelFormat(win->hdc, pixel_format, &pfd)) {
        set_win32_error("SetPixelFormat failed on main window");
        return false;
    }

    int context_flags = WGL_CONTEXT_FORWARD_COMPATIBLE_BIT_ARB;
    if (debug_context) {
        context_flags |= WGL_CONTEXT_DEBUG_BIT_ARB;
    }

    const int context_attribs[] = {
        WGL_CONTEXT_MAJOR_VERSION_ARB, 3,
        WGL_CONTEXT_MINOR_VERSION_ARB, 3,
        WGL_CONTEXT_PROFILE_MASK_ARB,  WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
        WGL_CONTEXT_FLAGS_ARB,         context_flags,
        0
    };

    win->hglrc = g_wglCreateContextAttribsARB(win->hdc, nullptr, context_attribs);
    if (!win->hglrc) {
        set_win32_error("wglCreateContextAttribsARB (OpenGL 3.3 Core) failed");
        return false;
    }

    if (!wglMakeCurrent(win->hdc, win->hglrc)) {
        set_win32_error("wglMakeCurrent failed");
        wglDeleteContext(win->hglrc);
        win->hglrc = nullptr;
        return false;
    }

    gl_set_vsync(win, vsync);
    return true;
}

void gl_destroy_context(pf_window* win) {
    if (!win || !win->hglrc) return;
    if (wglGetCurrentContext() == win->hglrc) {
        wglMakeCurrent(nullptr, nullptr);
    }
    wglDeleteContext(win->hglrc);
    win->hglrc = nullptr;
}

void gl_set_vsync(pf_window* win, bool vsync) {
    if (!win) return;
    win->vsync = vsync;
    if (g_wglSwapIntervalEXT && win->hglrc) {
        g_wglSwapIntervalEXT(vsync ? 1 : 0);
    }
}

void* gl_get_proc(const char* name) {
    if (!name || !name[0]) return nullptr;

    void* proc = reinterpret_cast<void*>(wglGetProcAddress(name));
    if (!is_valid_wgl_proc(proc)) {
        HMODULE gl_mod = GetModuleHandleW(L"opengl32.dll");
        if (!gl_mod) {
            gl_mod = LoadLibraryW(L"opengl32.dll");
        }
        if (gl_mod) {
            proc = reinterpret_cast<void*>(GetProcAddress(gl_mod, name));
        } else {
            proc = nullptr;
        }
    }
    return proc;
}

} // namespace pf
