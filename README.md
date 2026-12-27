# TinyVulkan

A minimal Windows x64 Vulkan application that opens a 1920x1080 window and draws a colored triangle. Shader bytecode is generated from the GLSL sources and embedded in the executable. Based on [TinyPE](https://github.com/Masfo/TinyPE).

> **Not for production use.** This size-focused proof of concept disables security features and omits normal runtime and Vulkan error handling.

## Requirements

- Windows x64 and MSVC
- CMake 3.5 or later and Ninja
- Vulkan SDK with Vulkan headers/libraries and `glslangValidator` on `PATH`
- A Vulkan 1.3-capable GPU and driver


| File| Size|
| --- | ---: |
| `bin/tinyvulkan64.exe` | 6608 bytes |

<img width="1445" height="838" alt="image" src="https://github.com/user-attachments/assets/46fb4548-521f-4ce5-b70e-6331ae527291" />

