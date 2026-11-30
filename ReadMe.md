# MC-b173-Platform-Cpp

Independent platform abstraction layer, with no external library dependencies. Designed for **Win32** + **OpenGL 3.3 Core**. By **C++20**. This layer is exposed via a pure C **ABI** (defined in the file `b173_platform.h`).
This repository serves as the foundational hardware and OS boundary for a modular reconstruction of **Minecraft Beta 1.7.3**
Its purpose is to encapsulate all Windows-specific headers, context initialization, and hardware I/O behind a simple and deterministic C interface, ensuring that each high-level driver module remains entirely independent of the OS

## 1. To understand

This Module is an isolated and closed module, it doesn't contain **game logic**, **OpenGL rendering pipelines**, or **third-party libraries** , that means no GLFW, SDL, GLAD, or OpenAL

### What is Inside (`src/`)
* **Window Lifecycle:** Win32 window creation, per-monitor DPI awareness, borderless fullscreen toggling, focus tracking, and clean shutdown.
* **OpenGL 3.3 Core Context:** WGL dummy-window bootstrapper, modern pixel format selection, VSync control (`wglSwapIntervalEXT`), and raw extension loading via `wglGetProcAddress` / `opengl32.dll`.
* **Hardware Input:** High-precision Raw Input (`WM_INPUT`) mouse deltas, cursor locking and clipping, layout-independent physical keyboard scancodes, and a UTF-32 character queue (`WM_CHAR`) for text entry.
* **Monotonic High-Resolution Clock:** `QueryPerformanceCounter` timing paired with `timeBeginPeriod(1)` precision sleep for stable 20 TPS tick pacing.
* **PCM Audio Output:** Asynchronous double-buffered stereo audio streaming via native Windows `waveOut`, driven by a user-supplied callback.

### What is Excluded
* ANYTHING RELATED TO RENDER/GAME/PHYSICS/.. AND DOESN'T HELP IN PLATFORM-ONLY FEATURES

## 2. Module Structure

The codebase contains **8 focused, single-responsibility files** (1 public C header and 7 internal C++20 implementation files):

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