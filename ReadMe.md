# MC-b173-Platform-Cpp

A self-contained, zero-dependency **Win32 & OpenGL 3.3 Core** platform abstraction layer built in **C++20** and exposed through a **pure C ABI (`b173_platform.h`)**. Designed as the foundational hardware boundary for a modular recreation of **Minecraft Beta 1.7.3**.

---

## 1. Architectural Philosophy & Strict Boundaries

This repository is an isolated, closed module. It contains **zero game logic**, **zero OpenGL rendering pipelines**, and **zero third-party libraries** (no GLFW, SDL, GLAD, or OpenAL).

### What Lives Inside (`src/`)
* **Window Lifecycle:** Native Win32 window creation, DPI awareness, Borderless Fullscreen toggling (`Alt+Enter` / `F11`), and focus state tracking (`WM_KILLFOCUS`).
* **OpenGL 3.3 Core Context:** WGL dummy-window bootstrapper, pixel format selection, VSync control, and raw extension loading via `b173_gl_get_proc_address`.
* **Raw Hardware Input:** High-precision Raw Input (`WM_INPUT`) mouse deltas, cursor locking/clipping (`ClipCursor`), layout-independent physical keyboard scancodes, and a UTF-32 character queue (`WM_CHAR`) for text input.
* **Monotonic High-Resolution Clock:** `QueryPerformanceCounter` timing paired with `timeBeginPeriod(1)` precision sleep.
* **Raw PCM Audio Output:** Asynchronous double-buffered stereo audio streaming (`44.1 kHz`) via native Windows `winmm` (`waveOut`) driven by a user-supplied callback.

### What Is Strictly Excluded
* Shaders, VAOs/VBOs, cameras, or mesh generation (belongs to `b173-render`).
* PNG decoding, `.ogg` Vorbis decoding, or `.jar` extraction (belongs to `b173-assets`).
* Any exposure of `<windows.h>` types (`HWND`, `HDC`, `HGLRC`) in the public header.

---

## 2. Module Layout

The codebase is intentionally capped at **8 small, single-responsibility source files** so the entire module can be audited in one sitting:

```text
MC-b173-Platform-Cpp/
├── include/
│   └── b173_platform.h         # Locked Pure C ABI public contract (Opaque pointers & PODs)
├── src/
│   ├── platform_internal.hpp   # Private Win32 state structs (HWND, HDC, HGLRC, input buffers)
│   ├── win32_window.cpp        # Window registration, WndProc, fullscreen & focus handling
│   ├── win32_gl.cpp            # WGL dummy context bootstrap, 3.3 Core context & proc loader
│   ├── win32_input.cpp         # Raw mouse delta, cursor confinement, scancodes & char queue
│   ├── win32_timer.cpp         # QPC monotonic clock & 1ms-resolution sleep
│   ├── win32_audio.cpp         # Background PCM audio thread & waveOut ring buffer
│   └── platform_api.cpp        # C ABI implementation binding public API to internal state
├── tests/
│   ├── test_timer.cpp          # Automated monotonicity & sleep-precision verification
│   └── test_sandbox.cpp        # Interactive visual/audio hardware verification sandbox
├── CMakeLists.txt
└── README.md