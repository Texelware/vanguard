# Vanguard Engine

**Vanguard** is an early-stage C++ Game Engine designed for high-performance real-time applications. It features a modular architecture separating core engine logic from platform-specific implementations.

## 📁 Project Structure

*   `engine/`: The core library containing the engine logic, logging, and platform abstraction layers.
*   `editor/`: The standalone application acting as the sandbox/editor environment using the Vanguard engine.
*   `third_party/`: External dependencies (GLFW, spdlog, etc.).

## 🛠 Prerequisites

To build Vanguard, you need the following tools installed:

1.  **C++ Compiler**:
    *   Windows: Visual Studio 2022 (MSVC)
    *   Linux: GCC or Clang
    *   macOS: Apple Clang (Xcode)
2.  **CMake**: Version 3.16 or higher.
3.  **Git**: For version control.

## 🚀 Getting Started

### 1. Clone the Repository
Since this project uses submodules for dependencies, make sure to clone recursively:

```bash
git clone --recursive https://github.com/Texelware/vanguard.git
cd vanguard
```

If you have already cloned it without submodules, run:
```bash
git submodule update --init --recursive
```

### 2. Build the Project
Vanguard uses standard CMake build workflows.

**Windows (PowerShell):**
```powershell
# Generate project files (Visual Studio solution by default)
cmake -B build

# Build the project
cmake --build build --config Debug
```

**Linux / macOS:**
```bash
# Generate Makefiles
cmake -B build

# Build
cmake --build build
```

### 3. Run the Editor
After a successful build, the executable will be located in the build directory.

**Windows:**
```powershell
.\build\editor\Debug\VanguardEditor.exe
```

**Linux / macOS:**
```bash
./build/editor/VanguardEditor
```

## 🏗 Architecture Highlights

*   **Platform Abstraction**: Uses a PIMPL-style windowing abstraction to support multiple platforms (currently Windows/GLFW).
*   **Logging System**: Integrated **spdlog** for high-performance, color-coded async logging.
    *   `VANGUARD`: Core engine logs.
    *   `APP`: Client application logs.

## 🤝 Contributing
1.  Fork the repository.
2.  Create your feature branch (`git checkout -b feature/NewFeature`).
3.  Commit your changes.
4.  Push to the branch.
5.  Open a Pull Request.

---
**Texelware** - 2026
