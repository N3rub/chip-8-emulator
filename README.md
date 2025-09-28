# CHIP-8 Emulator

A C++26 implementation of a CHIP-8 interpreter/emulator. This project aims to accurately simulate the behavior of the CHIP-8 virtual machine, allowing users to load and run classic CHIP-8 programs.

## Features

*   **Accurate CHIP-8 Execution:** Implements the core CHIP-8 instruction set and behavior.
*   **SDL2 Rendering:** Uses SDL2 for display and input handling.
*   **Function Pointer Dispatch:** Employs a fast and scalable function pointer table for opcode interpretation.
*   **Keypad Input:** Supports the standard 16-key hexadecimal keypad.
*   **Timers:** Includes delay and sound timer functionality.
*   **Modular Design:** Separates the emulator core (`C8`) from the platform-specific rendering and input (`Platform`).

## Prerequisites

*   A C++ compiler supporting C++26 (e.g., GCC 14+, Clang 17+).
*   CMake (version 4.0 or higher).
*   SDL2 development libraries installed on your system.

### Installing SDL2

*   **Ubuntu/Debian:** `sudo apt install libsdl2-dev`
*   **macOS (with Homebrew):** `brew install sdl2`
*   **Windows:** Use a package manager like vcpkg (`vcpkg install sdl2`) or download the development libraries manually.

## Building

1.  Clone the repository:
    ```bash
    git clone <your-repository-url>
    cd <your-repository-name>
    ```
2.  Create a build directory:
    ```bash
    mkdir build
    cd build
    ```
3.  Configure the project with CMake:
    ```bash
    cmake ..
    ```
4.  Compile the project:
    ```bash
    cmake --build .
    ```
    The executable `chip8` will be created in the `build` directory.

## Usage

1.  Build the project as described above.
2.  Run the executable from the build directory, providing the path to a CHIP-8 ROM file as an argument:
    ```bash
    ./chip8 SCALE DELAY /path/to/your/chip8_rom.ch8
    ```
    (Replace `/path/to/your/chip8_rom.ch8` with the actual path to the ROM file you want to run).

## Controls

Standard CHIP-8 keypad mapping is used. The keys on your keyboard typically map to the following CHIP-8 keys:

| CHIP-8 Key | Keyboard Key |
| :--------: | :----------: |
|    `0`     |      `0`     |
|    `1`     |      `1`     |
|    `2`     |      `2`     |
|    `3`     |      `3`     |
|    `4`     |      `4`     |
|    `5`     |      `5`     |
|    `6`     |      `6`     |
|    `7`     |      `7`     |
|    `8`     |      `8`     |
|    `9`     |      `9`     |
|    `A`     |      `A`     |
|    `B`     |      `B`     |
|    `C`     |      `C`     |
|    `D`     |      `D`     |
|    `E`     |      `E`     |
|    `F`     |      `F`     |

The specific mapping might depend on your `Platform` implementation's key handling logic.

## Project Structure

*   `src/C8.cpp` / `src/C8.h`: Contains the core CHIP-8 emulator logic (`C8` class).
*   `src/Platform.cpp` / `src/Platform.h`: Handles platform-specific rendering (display) and input using SDL2 (`Platform` class).
*   `main.cpp`: The main application entry point.
*   `CMakeLists.txt`: CMake build configuration file.
