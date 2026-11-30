#include "internal.hpp"

#include <atomic>

namespace pf {
namespace {

struct ClockState {
    uint64_t freq  = 1;
    uint64_t start = 0;
    mutable std::atomic<uint64_t> prev_ns{0};

    ClockState() {
        LARGE_INTEGER f{};
        LARGE_INTEGER s{};
        QueryPerformanceFrequency(&f);
        QueryPerformanceCounter(&s);
        freq  = (f.QuadPart > 0) ? static_cast<uint64_t>(f.QuadPart) : 1ULL;
        start = static_cast<uint64_t>(s.QuadPart);
    }
};

const ClockState& clock_state() {
    static const ClockState state{};
    return state;
}

struct TimerResolutionGuard {
    bool active = false;

    TimerResolutionGuard() {
        active = (timeBeginPeriod(1) == TIMERR_NOERROR);
    }

    ~TimerResolutionGuard() {
        if (active) {
            timeEndPeriod(1);
        }
    }
};

void ensure_timer_resolution() {
    static const TimerResolutionGuard guard{};
    (void)guard;
}

} // namespace

uint64_t clock_time_ns() {
    const ClockState& st = clock_state();
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    const uint64_t cur     = static_cast<uint64_t>(now.QuadPart);
    const uint64_t elapsed = (cur >= st.start) ? (cur - st.start) : 0ULL;

    const uint64_t sec = elapsed / st.freq;
    const uint64_t rem = elapsed % st.freq;
    const uint64_t ns  = sec * 1'000'000'000ULL + (rem * 1'000'000'000ULL) / st.freq;

    uint64_t prev = st.prev_ns.load(std::memory_order_relaxed);
    while (ns > prev &&
           !st.prev_ns.compare_exchange_weak(
               prev, ns, std::memory_order_relaxed, std::memory_order_relaxed)) {
    }
    return (ns >= prev) ? ns : prev;
}

double clock_time_sec() {
    return static_cast<double>(clock_time_ns()) * 1e-9;
}

void clock_sleep_ms(uint32_t ms) {
    if (ms == 0) {
        Sleep(0);
        return;
    }
    ensure_timer_resolution();
    const uint64_t target_ns = clock_time_ns() + static_cast<uint64_t>(ms) * 1'000'000ULL;
    if (ms > 2) {
        Sleep(static_cast<DWORD>(ms - 2));
    }
    while (clock_time_ns() < target_ns) {
        YieldProcessor();
    }
}

} // namespace pf
