#include "internal.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>
#include <thread>
#include <vector>

namespace pf {
namespace {

constexpr size_t kBufferCount = 3;
constexpr uint16_t kChannels  = 2;

struct AudioEngine {
    std::mutex        lifecycle_mtx;
    std::atomic<bool> running{ false };
    std::thread       worker;

    HWAVEOUT          hwo    = nullptr;
    HANDLE            event  = nullptr;
    pf_audio_callback cb     = nullptr;
    void*             user   = nullptr;
    uint32_t          frames = 0;

    std::array<WAVEHDR, kBufferCount>            headers{};
    std::array<std::vector<int16_t>, kBufferCount> pcm_buffers{};
    std::vector<float>                           float_buffer;

    bool fill_and_submit(size_t idx) {
        std::fill(float_buffer.begin(), float_buffer.end(), 0.0f);
        if (cb) {
            cb(float_buffer.data(), frames, user);
        }

        auto& pcm = pcm_buffers[idx];
        const size_t sample_count = static_cast<size_t>(frames) * kChannels;
        for (size_t i = 0; i < sample_count; ++i) {
            float s = float_buffer[i];
            if (!std::isfinite(s)) {
                s = 0.0f;
            }
            s = std::clamp(s, -1.0f, 1.0f);
            pcm[i] = static_cast<int16_t>(std::lround(s * 32767.0f));
        }

        const MMRESULT res = waveOutWrite(hwo, &headers[idx], sizeof(WAVEHDR));
        return res == MMSYSERR_NOERROR;
    }

    void thread_loop() {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);

        for (size_t i = 0; i < kBufferCount; ++i) {
            if (!fill_and_submit(i)) {
                running.store(false, std::memory_order_release);
                return;
            }
        }

        while (running.load(std::memory_order_acquire)) {
            WaitForSingleObject(event, 100);
            if (!running.load(std::memory_order_acquire)) break;

            for (size_t i = 0; i < kBufferCount; ++i) {
                if ((headers[i].dwFlags & WHDR_DONE) != 0) {
                    if (!fill_and_submit(i)) {
                        running.store(false, std::memory_order_release);
                        break;
                    }
                }
            }
        }
    }

    void stop_locked() {
        if (!hwo && !event && !worker.joinable()) {
            running.store(false, std::memory_order_release);
            return;
        }

        running.store(false, std::memory_order_release);
        if (event) {
            SetEvent(event);
        }
        if (worker.joinable()) {
            worker.join();
        }
        if (hwo) {
            waveOutReset(hwo);
            for (size_t i = 0; i < kBufferCount; ++i) {
                if (headers[i].dwFlags & WHDR_PREPARED) {
                    waveOutUnprepareHeader(hwo, &headers[i], sizeof(WAVEHDR));
                }
            }
            waveOutClose(hwo);
            hwo = nullptr;
        }
        headers.fill(WAVEHDR{});
        if (event) {
            CloseHandle(event);
            event = nullptr;
        }
        cb     = nullptr;
        user   = nullptr;
        frames = 0;
    }

    ~AudioEngine() {
        running.store(false, std::memory_order_release);
        if (worker.joinable()) {
            worker.detach();
        }
    }
};

AudioEngine& audio_engine() {
    static AudioEngine engine{};
    return engine;
}

} // namespace

bool audio_start(uint32_t sample_rate, uint32_t buffer_frames,
                 pf_audio_callback callback, void* user_data) {
    clear_error();
    if (sample_rate == 0 || sample_rate > 384000 ||
        buffer_frames == 0 ||
        buffer_frames > (UINT32_MAX / (kChannels * sizeof(int16_t))) ||
        !callback) {
        set_error("pf_audio_start: invalid sample_rate, buffer_frames, or null callback");
        return false;
    }

    auto& eng = audio_engine();
    std::lock_guard<std::mutex> lock(eng.lifecycle_mtx);
    eng.stop_locked();

    eng.event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!eng.event) {
        set_win32_error("CreateEventW failed for audio");
        return false;
    }

    WAVEFORMATEX wfx{};
    wfx.wFormatTag      = WAVE_FORMAT_PCM;
    wfx.nChannels       = kChannels;
    wfx.nSamplesPerSec  = sample_rate;
    wfx.wBitsPerSample  = 16;
    wfx.nBlockAlign     = static_cast<WORD>(wfx.nChannels * (wfx.wBitsPerSample / 8));
    wfx.nAvgBytesPerSec = wfx.nSamplesPerSec * wfx.nBlockAlign;

    MMRESULT res = waveOutOpen(
        &eng.hwo, WAVE_MAPPER, &wfx,
        reinterpret_cast<DWORD_PTR>(eng.event), 0, CALLBACK_EVENT);
    if (res != MMSYSERR_NOERROR) {
        CloseHandle(eng.event);
        eng.event = nullptr;
        set_error("waveOutOpen failed (MMRESULT " + std::to_string(res) + ")");
        return false;
    }

    eng.cb     = callback;
    eng.user   = user_data;
    eng.frames = buffer_frames;

    try {
        const size_t sample_count = static_cast<size_t>(buffer_frames) * kChannels;
        eng.float_buffer.assign(sample_count, 0.0f);

        for (size_t i = 0; i < kBufferCount; ++i) {
            eng.pcm_buffers[i].assign(sample_count, 0);
            eng.headers[i] = WAVEHDR{};
            eng.headers[i].lpData         = reinterpret_cast<LPSTR>(eng.pcm_buffers[i].data());
            eng.headers[i].dwBufferLength = static_cast<DWORD>(sample_count * sizeof(int16_t));

            if (waveOutPrepareHeader(eng.hwo, &eng.headers[i], sizeof(WAVEHDR)) != MMSYSERR_NOERROR) {
                eng.stop_locked();
                set_error("waveOutPrepareHeader failed");
                return false;
            }
        }

        eng.running.store(true, std::memory_order_release);
        eng.worker = std::thread([&eng]() { eng.thread_loop(); });
    } catch (const std::exception& e) {
        eng.stop_locked();
        set_error(e.what());
        return false;
    } catch (...) {
        eng.stop_locked();
        set_error("Unhandled C++ exception starting audio");
        return false;
    }
    return true;
}

void audio_stop() {
    auto& eng = audio_engine();
    std::lock_guard<std::mutex> lock(eng.lifecycle_mtx);
    eng.stop_locked();
}

bool audio_is_running() {
    return audio_engine().running.load(std::memory_order_acquire);
}

} // namespace pf
