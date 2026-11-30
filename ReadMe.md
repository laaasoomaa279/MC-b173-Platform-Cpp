# MC-b173-Platform-Cpp

Independent platform abstraction layer, with no external library dependencies. Designed for **Win32** + **OpenGL 3.3 Core**. By **C++20**. This layer is exposed via a pure C **ABI** (defined in the file `b173_platform.h`).
As foundational hardware boundary for a modular reconstruction project of **MC b1.7.3**

---

## 1. To understand:

This repository is an isolated and closed module, it doesn't contain **game logic**, **OpenGL rendering pipelines**, or **third-party libraries** , that means no GLFW, SDL, GLAD, or OpenAL

### What is Inside (`src/`)
* **Window Lifecycle:** Win32 window creation, DPI awareness, Borderless Fullscreen toggling (`Alt+Enter` / `F11`), and focus state tracking (`WM_KILLFOCUS`)
* **OpenGL 3.3 Core Context:** WGL dummy-window bootstrapper, pixel format selection, VSync control, and raw extension loading via `b173_gl_get_proc_address`
* **Hardware Input:** High-precision Raw Input (`WM_INPUT`) mouse deltas, cursor locking/clipping (`ClipCursor`), layout-independent physical keyboard scancodes, and a UTF-32 character queue (`WM_CHAR`) for text input
* **Monotonic High-Resolution Clock:** `QueryPerformanceCounter` timing paired with `timeBeginPeriod(1)` precision sleep
* **PCM Audio Output:** Asynchronous double-buffered stereo audio streaming (`44.1 kHz`) via native Windows `winmm` (`waveOut`) driven by a user-supplied callback

### What is Excluded
* ANYTHING RELATED TO RENDER/GAME/PHYSICS/.. AND DOESN'T HELP IN PLATFORM-ONLY FEATURES

---

## 2. Module Structure

The codebase contains **8 small, single-responsibility source files** :

```text
MC-b173-Platform-Cpp/
├── include/
│   └── b173_platform.h
├── src/
│   ├── platform_internal.hpp
│   ├── win32_window.cpp
│   ├── win32_gl.cpp
│   ├── win32_input.cpp
│   ├── win32_timer.cpp
│   ├── win32_audio.cpp
│   └── platform_api.cpp
├── tests/
│   ├── test_timer.cpp
│   └── test_sandbox.cpp
├── CMakeLists.txt
└── README.md