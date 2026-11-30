#include "platform.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#if defined(_WIN32)
#define PF_GL_CALL __stdcall
#else
#define PF_GL_CALL
#endif

namespace {

using PFNGLCLEARCOLOR = void(PF_GL_CALL*)(float, float, float, float);
using PFNGLCLEAR      = void(PF_GL_CALL*)(uint32_t);
using PFNGLVIEWPORT   = void(PF_GL_CALL*)(int32_t, int32_t, int32_t, int32_t);
using PFNGLGETSTRING  = const uint8_t*(PF_GL_CALL*)(uint32_t);

constexpr uint32_t kGLColorBufferBit = 0x00004000u;
constexpr uint32_t kGLVendor         = 0x1F00u;
constexpr uint32_t kGLRenderer       = 0x1F01u;
constexpr uint32_t kGLVersion        = 0x1F02u;

struct ToneState {
    double phase = 0.0;
    double freq  = 440.0;
    double rate  = 44100.0;
};

void tone_callback(float* out_stereo, uint32_t frames, void* user_data) {
    auto* st = static_cast<ToneState*>(user_data);
    constexpr double kTwoPi = 6.28318530717958647692;
    for (uint32_t i = 0; i < frames; ++i) {
        const float sample = static_cast<float>(0.08 * std::sin(st->phase));
        out_stereo[i * 2 + 0] = sample;
        out_stereo[i * 2 + 1] = sample;
        st->phase += kTwoPi * st->freq / st->rate;
        if (st->phase >= kTwoPi) st->phase -= kTwoPi;
    }
}

std::vector<uint8_t> make_test_icon(int32_t size) {
    std::vector<uint8_t> rgba(static_cast<size_t>(size) * static_cast<size_t>(size) * 4u);
    for (int32_t y = 0; y < size; ++y) {
        for (int32_t x = 0; x < size; ++x) {
            const size_t idx = (static_cast<size_t>(y) * size + x) * 4u;
            const bool grass = (y < size / 3);
            rgba[idx + 0] = grass ? 90 : 120;
            rgba[idx + 1] = grass ? 175 : 85;
            rgba[idx + 2] = grass ? 65 : 55;
            rgba[idx + 3] = 255;
        }
    }
    return rgba;
}

void smoke_check(bool cond, const char* expr, int line, int& failures) {
    if (!cond) {
        std::printf("[SMOKE FAIL] line %d: %s\n", line, expr);
        ++failures;
    }
}

#define SMOKE_CHECK(expr) smoke_check((expr), #expr, __LINE__, smoke_failures)

int run_smoke_assertions(pf_window* win) {
    int smoke_failures = 0;

    // Initial input states before polling events
    for (int k = 0; k < static_cast<int>(PF_KEY_COUNT); ++k) {
        const auto key = static_cast<pf_key>(k);
        SMOKE_CHECK(!pf_key_down(win, key));
        SMOKE_CHECK(!pf_key_pressed(win, key));
        SMOKE_CHECK(!pf_key_released(win, key));
    }
    for (int b = 0; b < static_cast<int>(PF_MOUSE_COUNT); ++b) {
        const auto btn = static_cast<pf_mouse_btn>(b);
        SMOKE_CHECK(!pf_mouse_down(win, btn));
        SMOKE_CHECK(!pf_mouse_pressed(win, btn));
        SMOKE_CHECK(!pf_mouse_released(win, btn));
    }

    double mx = -1.0;
    double my = -1.0;
    pf_mouse_pos(win, &mx, &my);
    SMOKE_CHECK(mx == 0.0 && my == 0.0);

    double dx = -1.0;
    double dy = -1.0;
    pf_mouse_delta(win, &dx, &dy);
    SMOKE_CHECK(dx == 0.0 && dy == 0.0);

    SMOKE_CHECK(pf_scroll_delta(win) == 0.0);

    // UTF-8 title, focus query, VSync toggle
    pf_window_set_title(win, "MC-b173 Smoke \xE2\x80\x94 \xD8\xA7\xD9\x84\xD8\xB9\xD8\xB1\xD8\xA8\xD9\x8A\xD8\xA9");
    const bool focused = pf_window_is_focused(win);
    std::printf("Smoke initial focus: %s\n", focused ? "true" : "false");

    pf_window_set_vsync(win, false);
    pf_window_set_vsync(win, true);

    // Fullscreen toggle round-trip
    pf_window_set_fullscreen(win, true);
    SMOKE_CHECK(pf_window_is_fullscreen(win) == true);
    pf_window_set_fullscreen(win, false);
    SMOKE_CHECK(pf_window_is_fullscreen(win) == false);

    // Cursor lock round-trip
    pf_lock_cursor(win, true);
    const bool locked = pf_is_cursor_locked(win);
    std::printf("Smoke cursor locked: %s\n", locked ? "true" : "false");
    pf_lock_cursor(win, false);
    SMOKE_CHECK(!pf_is_cursor_locked(win));

    return smoke_failures;
}

} // namespace

int main(int argc, char** argv) {
    const bool smoke_mode = (argc > 1 && std::strcmp(argv[1], "--smoke") == 0);

    pf_window_config cfg{};
    cfg.title         = "MC-b173 Platform Sandbox";
    cfg.width         = 854;
    cfg.height        = 480;
    cfg.vsync         = true;
    cfg.resizable     = true;
    cfg.fullscreen    = false;
    cfg.debug_context = true;

    pf_window* win = pf_window_create(&cfg);
    if (!win) {
        std::printf("pf_window_create failed: %s\n", pf_last_error());
        return 1;
    }

    auto glClearColor = reinterpret_cast<PFNGLCLEARCOLOR>(pf_gl_proc("glClearColor"));
    auto glClear      = reinterpret_cast<PFNGLCLEAR>(pf_gl_proc("glClear"));
    auto glViewport   = reinterpret_cast<PFNGLVIEWPORT>(pf_gl_proc("glViewport"));
    auto glGetString  = reinterpret_cast<PFNGLGETSTRING>(pf_gl_proc("glGetString"));

    if (!glClearColor || !glClear || !glViewport || !glGetString) {
        std::printf("Failed to resolve core OpenGL functions via pf_gl_proc\n");
        pf_window_destroy(win);
        return 1;
    }

    std::printf("GL Vendor  : %s\n", reinterpret_cast<const char*>(glGetString(kGLVendor)));
    std::printf("GL Renderer: %s\n", reinterpret_cast<const char*>(glGetString(kGLRenderer)));
    std::printf("GL Version : %s\n", reinterpret_cast<const char*>(glGetString(kGLVersion)));
    std::printf("Controls: [F11] Fullscreen | [V] VSync | [Tab] Lock Cursor | [M] Audio | [Esc] Unlock/Quit\n");

    const auto icon = make_test_icon(32);
    pf_window_set_icon(win, icon.data(), 32, 32);

    int smoke_failures = 0;
    if (smoke_mode) {
        smoke_failures = run_smoke_assertions(win);
    }

    bool vsync_on = cfg.vsync;
    ToneState tone{};
    int frame_count = 0;

    while (!pf_window_should_close(win)) {
        pf_window_poll_events(win);

        if (pf_key_pressed(win, PF_KEY_F11)) {
            pf_window_set_fullscreen(win, !pf_window_is_fullscreen(win));
        }
        if (pf_key_pressed(win, PF_KEY_V)) {
            vsync_on = !vsync_on;
            pf_window_set_vsync(win, vsync_on);
            std::printf("VSync: %s\n", vsync_on ? "ON" : "OFF");
        }
        if (pf_key_pressed(win, PF_KEY_TAB)) {
            pf_lock_cursor(win, !pf_is_cursor_locked(win));
        }
        if (pf_key_pressed(win, PF_KEY_M)) {
            if (pf_audio_is_running()) {
                pf_audio_stop();
                std::printf("Audio: OFF\n");
            } else if (pf_audio_start(44100, 512, tone_callback, &tone)) {
                std::printf("Audio: ON (440 Hz)\n");
            }
        }
        if (pf_key_pressed(win, PF_KEY_ESC)) {
            if (pf_is_cursor_locked(win)) {
                pf_lock_cursor(win, false);
            } else {
                pf_window_request_close(win);
            }
        }

        while (uint32_t cp = pf_pop_char(win)) {
            if (cp >= 32 && cp < 127) {
                std::printf("Char: '%c' (U+%04X)\n", static_cast<char>(cp), cp);
            }
        }

        int32_t w = 0, h = 0;
        pf_window_get_size(win, &w, &h);
        if (w > 0 && h > 0 && !pf_window_is_minimized(win)) {
            const float t = static_cast<float>(pf_time_sec());
            glViewport(0, 0, w, h);
            glClearColor(0.15f + 0.10f * std::sin(t), 0.25f, 0.35f, 1.0f);
            glClear(kGLColorBufferBit);
            pf_window_swap_buffers(win);
        } else {
            pf_sleep_ms(16);
        }

        if (smoke_mode && ++frame_count >= 5) {
            pf_window_request_close(win);
        }
    }

    pf_audio_stop();
    pf_window_destroy(win);
    if (smoke_mode && smoke_failures != 0) {
        std::printf("SMOKE FAILED: %d check(s).\n", smoke_failures);
        return 1;
    }
    return 0;
}
