#include "platform.h"

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

namespace {

int g_failures = 0;

void check(bool cond, const char* expr, int line) {
    if (!cond) {
        std::printf("[FAIL] line %d: %s\n", line, expr);
        ++g_failures;
    }
}

#define CHECK(expr) check((expr), #expr, __LINE__)

void silent_audio_cb(float* out_stereo, uint32_t frames, void* user_data) {
    auto* calls = static_cast<std::atomic<uint32_t>*>(user_data);
    if (calls) {
        calls->fetch_add(1, std::memory_order_relaxed);
    }
    std::memset(out_stereo, 0, static_cast<size_t>(frames) * 2 * sizeof(float));
}

void edge_float_audio_cb(float* out_stereo, uint32_t frames, void* user_data) {
    auto* calls = static_cast<std::atomic<uint32_t>*>(user_data);
    if (calls) {
        calls->fetch_add(1, std::memory_order_relaxed);
    }
    for (uint32_t i = 0; i < frames; ++i) {
        float l = 0.0f;
        float r = 0.0f;
        switch (i % 4u) {
            case 0:
                l = NAN;
                r = INFINITY;
                break;
            case 1:
                l = -INFINITY;
                r = 2.5f;
                break;
            case 2:
                l = -2.5f;
                r = NAN;
                break;
            default:
                l = INFINITY;
                r = -INFINITY;
                break;
        }
        out_stereo[static_cast<size_t>(i) * 2u + 0u] = l;
        out_stereo[static_cast<size_t>(i) * 2u + 1u] = r;
    }
}

void test_clock_and_sleep() {
    uint64_t prev_ns = pf_time_ns();
    for (int i = 0; i < 1000; ++i) {
        const uint64_t cur = pf_time_ns();
        CHECK(cur >= prev_ns);
        prev_ns = cur;
    }

    const double   t_s  = pf_time_sec();
    const uint64_t t_ns = pf_time_ns();
    CHECK(t_s >= 0.0);
    CHECK(std::abs(t_s - static_cast<double>(t_ns) * 1e-9) < 0.01);

    const uint64_t before0_ns = pf_time_ns();
    pf_sleep_ms(0);
    const uint64_t after0_ns  = pf_time_ns();
    const double   elapsed0_ms = static_cast<double>(after0_ns - before0_ns) * 1e-6;
    std::printf("pf_sleep_ms(0) elapsed: %.3f ms\n", elapsed0_ms);
    CHECK(elapsed0_ms >= 0.0 && elapsed0_ms <= 50.0);

    const uint64_t before50_ns = pf_time_ns();
    pf_sleep_ms(50);
    const uint64_t after50_ns  = pf_time_ns();
    const double   elapsed50_ms = static_cast<double>(after50_ns - before50_ns) * 1e-6;
    std::printf("pf_sleep_ms(50) elapsed: %.3f ms\n", elapsed50_ms);
    CHECK(elapsed50_ms >= 35.0 && elapsed50_ms <= 150.0);
}

void test_key_names() {
    for (int k = 0; k <= static_cast<int>(PF_KEY_COUNT); ++k) {
        const char* name = pf_key_name(static_cast<pf_key>(k));
        CHECK(name != nullptr && std::strlen(name) > 0);
        if (k == PF_KEY_UNKNOWN || k == PF_KEY_COUNT) {
            CHECK(std::strcmp(name, "Unknown") == 0);
        } else {
            CHECK(std::strcmp(name, "Unknown") != 0);
        }
    }
    CHECK(std::strcmp(pf_key_name(PF_KEY_W), "W") == 0);
    CHECK(std::strcmp(pf_key_name(PF_KEY_SPACE), "Space") == 0);
    CHECK(std::strcmp(pf_key_name(PF_KEY_F11), "F11") == 0);
    CHECK(std::strcmp(pf_key_name(static_cast<pf_key>(-1)), "Unknown") == 0);
}

void test_null_window_safety() {
    CHECK(pf_window_create(nullptr) == nullptr);
    CHECK(std::strlen(pf_last_error()) > 0);
    std::printf("Expected error message: %s\n", pf_last_error());

    pf_window_destroy(nullptr);
    CHECK(pf_window_should_close(nullptr));
    pf_window_request_close(nullptr);
    CHECK(!pf_window_is_focused(nullptr));
    CHECK(!pf_window_is_minimized(nullptr));
    CHECK(!pf_window_is_fullscreen(nullptr));
    pf_window_poll_events(nullptr);
    pf_window_swap_buffers(nullptr);

    int32_t w = -1;
    int32_t h = -1;
    pf_window_get_size(nullptr, &w, &h);
    CHECK(w == 0 && h == 0);
    pf_window_get_size(nullptr, nullptr, nullptr);

    pf_window_set_title(nullptr, "Null Window");
    pf_window_set_title(nullptr, nullptr);
    const uint8_t dummy_rgba[4] = { 255, 255, 255, 255 };
    pf_window_set_icon(nullptr, dummy_rgba, 1, 1);
    pf_window_set_icon(nullptr, nullptr, 0, 0);
    pf_window_set_fullscreen(nullptr, true);
    pf_window_set_fullscreen(nullptr, false);
    pf_window_set_vsync(nullptr, true);
    pf_window_set_vsync(nullptr, false);

    CHECK(!pf_key_down(nullptr, PF_KEY_W));
    CHECK(!pf_key_pressed(nullptr, PF_KEY_W));
    CHECK(!pf_key_released(nullptr, PF_KEY_W));
    CHECK(!pf_key_down(nullptr, static_cast<pf_key>(-1)));

    CHECK(!pf_mouse_down(nullptr, PF_MOUSE_LEFT));
    CHECK(!pf_mouse_pressed(nullptr, PF_MOUSE_LEFT));
    CHECK(!pf_mouse_released(nullptr, PF_MOUSE_LEFT));
    CHECK(!pf_mouse_down(nullptr, static_cast<pf_mouse_btn>(-1)));

    double mx = -1.0;
    double my = -1.0;
    pf_mouse_pos(nullptr, &mx, &my);
    CHECK(mx == 0.0 && my == 0.0);
    pf_mouse_pos(nullptr, nullptr, nullptr);

    double dx = -1.0;
    double dy = -1.0;
    pf_mouse_delta(nullptr, &dx, &dy);
    CHECK(dx == 0.0 && dy == 0.0);
    pf_mouse_delta(nullptr, nullptr, nullptr);

    CHECK(pf_scroll_delta(nullptr) == 0.0);

    pf_lock_cursor(nullptr, true);
    CHECK(!pf_is_cursor_locked(nullptr));
    pf_lock_cursor(nullptr, false);
    CHECK(!pf_is_cursor_locked(nullptr));

    CHECK(pf_pop_char(nullptr) == 0);
}

void test_clipboard_utf8() {
    const char* initial = pf_get_clipboard();
    CHECK(initial != nullptr);
    const std::string saved_clipboard(initial ? initial : "");

    const char* utf8_sample = "MC-b173 UTF-8 \xE2\x80\x94 \xD8\xA7\xD9\x84\xD8\xB9\xD8\xB1\xD8\xA8\xD9\x8A\xD8\xA9 / \xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E";
    pf_set_clipboard(utf8_sample);
    const char* read_back = pf_get_clipboard();
    CHECK(read_back != nullptr);
    if (read_back) {
        CHECK(std::strcmp(read_back, utf8_sample) == 0);
    }

    pf_set_clipboard(saved_clipboard.c_str());
}

void test_audio_stress() {
    std::atomic<uint32_t> audio_callbacks{ 0 };
    CHECK(!pf_audio_is_running());

    // Invalid arguments
    CHECK(!pf_audio_start(0, 512, silent_audio_cb, &audio_callbacks));
    CHECK(!pf_audio_start(44100, 0, silent_audio_cb, &audio_callbacks));
    CHECK(!pf_audio_start(44100, 512, nullptr, &audio_callbacks));
    CHECK(!pf_audio_is_running());

    // Double stop while idle
    pf_audio_stop();
    pf_audio_stop();
    CHECK(!pf_audio_is_running());

    if (pf_audio_start(44100, 512, silent_audio_cb, &audio_callbacks)) {
        CHECK(pf_audio_is_running());
        pf_sleep_ms(60);
        pf_audio_stop();
        pf_audio_stop();
        CHECK(!pf_audio_is_running());
        std::printf("Audio callbacks invoked: %u\n", audio_callbacks.load());
        CHECK(audio_callbacks.load() >= 2);

        // 5x rapid start/stop cycles
        for (int cycle = 0; cycle < 5; ++cycle) {
            std::atomic<uint32_t> cycle_calls{ 0 };
            CHECK(pf_audio_start(44100, 512, silent_audio_cb, &cycle_calls));
            CHECK(pf_audio_is_running());
            pf_audio_stop();
            CHECK(!pf_audio_is_running());
        }

        // Edge float callback (NAN, +INF, -INF, +/-2.5f)
        std::atomic<uint32_t> edge_calls{ 0 };
        CHECK(pf_audio_start(44100, 512, edge_float_audio_cb, &edge_calls));
        CHECK(pf_audio_is_running());
        pf_sleep_ms(40);
        pf_audio_stop();
        CHECK(!pf_audio_is_running());
        CHECK(edge_calls.load() >= 1);
    } else {
        std::printf("Audio device unavailable (skipped): %s\n", pf_last_error());
    }
}

} // namespace

int main() {
    std::printf("=== MC-b173-Platform-Cpp: test_clock ===\n");

    test_clock_and_sleep();
    test_key_names();
    test_null_window_safety();
    test_clipboard_utf8();
    test_audio_stress();

    if (g_failures == 0) {
        std::printf("ALL TESTS PASSED.\n");
        return 0;
    }
    std::printf("FAILED: %d check(s).\n", g_failures);
    return 1;
}
