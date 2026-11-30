# MC-b173-Platform-Cpp

We create an independent platform abstraction layer, with no external library dependencies. Designed for **Win32** + **OpenGL 3.3 Core**. By **C++20**. This layer is exposed via a pure C **ABI** (defined in the file `b173_platform.h`)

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

## 2. Verification & Screenshots

| High-Resolution Clock & Audio Tests (`test_clock.exe`) | OpenGL 3.3 Core Window & Custom Icon (`test_sandbox.exe`) |
| :---: | :---: |
| ![Clock and Audio Test](Screenshots/pic1.jpeg) | ![OpenGL 3.3 Window](Screenshots/pic2.jpeg) |

**Live Input, VSync & PCM Audio Event Stream (`test_sandbox.exe`):**

![Input and Audio Stream](Screenshots/pic3.jpeg)

## 3. Module Structure

The codebase contains **8 focused, single-responsibility files** (1 public C header and 7 internal C++20 implementation files):

```text
MC-b173-Platform-Cpp/
├── include/
│   └── platform.h
├── src/
│   ├── internal.hpp
│   ├── window.cpp
│   ├── opengl.cpp
│   ├── input.cpp
│   ├── clock.cpp
│   ├── audio.cpp
│   └── api.cpp
├── tests/
│   ├── test_clock.cpp
│   ├── test_c_abi.c
│   └── test_sandbox.cpp
├── CMakeLists.txt
└── README.md