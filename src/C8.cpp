#include "C8.h"

#include <cstring>
#include <fstream>
#include <iosfwd>

namespace app {
    C8::C8()
        : program_counter(RAM_START_ADDRESS), index(0), opcode(0), stack_pointer(0), timer_delay(0), timer_sound(0),
          keypad(), rng(std::random_device{}()) {
        std::copy(fontset.begin(), fontset.begin(), ram.begin() + FONTSET_START_ADDRESS);
        stack.fill(0);
        std::fill_n(registers, 16, 0);
        video.fill(0);
    }


    void C8::load_rom(const char *rom_file) {
        //open file and reach till the end, so the pointer will match with the size
        if (std::ifstream file(rom_file, std::ios::binary | std::ios::ate); file.is_open()) {
            const std::streampos file_size = file.tellg();
            // allocate enough memory
            auto *buffer = new uint8_t[file_size];
            // go to the start, read and close
            file.seekg(0, std::ios::beg);
            file.read(reinterpret_cast<std::istream::char_type *>(buffer), file_size);
            file.close();
            for (uint32_t i = 0; i < file_size;) {
                ram[RAM_START_ADDRESS + i] = buffer[i];
            }
            delete[] buffer;
        }
    }

    uint8_t C8::getRndByte() {
        // Create distribution locally when needed
        static std::uniform_int_distribution<uint8_t> dist(0, 0xFFu);
        return dist(rng);
    }

    //
    // INSTRUCTIONS
    //

    void C8::op_00E0() {
        video.fill(0);
    }

    void C8::op_00EE() {
        --stack_pointer;
        program_counter = stack[stack_pointer];
    }

    void C8::op_1nnn() {
        const uint16_t address = opcode & 0x0FFFu; // the lower 12-bit of the instruction
        program_counter = address;
    }

    void C8::op_2nnn() {
        const uint16_t address = opcode & 0x0FFFu;
        stack[program_counter] = program_counter;
        ++stack_pointer;
        program_counter = address;
    }

    void C8::op_3xkk() {
        const uint8_t Vx = get_x();
        const uint8_t byte = get_kk();
        if (registers[Vx] == byte) {
            program_counter += 2;
        }
    }

    void C8::op_4xkk() {
        const uint8_t Vx = get_x();
        const uint8_t byte = get_kk();
        if (registers[Vx] == byte) {
            program_counter += 2;
        }
    }

    void C8::op_5xy0() {
        const uint8_t Vx = get_x();
        const uint8_t Vy = get_y();
        if (registers[Vx] == registers[Vy]) {
            program_counter += 2;
        }
    }

    void C8::op_6xkk() {
        const uint8_t Vx = get_x();
        const uint8_t byte = get_kk();
        registers[Vx] = byte;
    }

    void C8::op_7xkk() {
        const uint8_t Vx = get_x();
        const uint8_t byte = get_kk();
        registers[Vx] += byte;
    }

    void C8::op_8xy0() {
        const uint8_t Vx = get_x();
        const uint8_t Vy = get_y();
        registers[Vx] = registers[Vy];
    }

    void C8::op_8xy1() {
        const uint8_t Vx = get_x();
        const uint8_t Vy = get_y();
        registers[Vx] |= registers[Vy];
    }

    void C8::op_8xy2() {
        const uint8_t Vx = get_x();
        const uint8_t Vy = get_y();
        registers[Vx] &= registers[Vy];
    }

    void C8::op_8xy3() {
        const uint8_t Vx = get_x();
        const uint8_t Vy = get_y();
        registers[Vx] ^= registers[Vy];
    }

    void C8::op_8xy4() {
        const uint8_t Vx = get_x();
        const uint8_t Vy = get_y();
        const uint16_t sum = registers[Vx] + registers[Vy];
        reg.Rf = sum > 0xFFu;
        registers[Vx] = sum & 0xFFu;
    }

    void C8::op_8xy5() {
        const uint8_t Vx = get_x();
        const uint8_t Vy = get_y();
        reg.Rf = registers[Vx] > registers[Vy];
        registers[Vx] -= registers[Vy];
    }

    void C8::op_8xy6() {
        const uint8_t Vx = get_x();
        reg.Rf = registers[Vx] & 0x1u;
        registers[Vx] >>= 1;
    }

    void C8::op_8xy7() {
        const uint8_t Vx = get_x();
        const uint8_t Vy = get_y();
        reg.Rf = registers[Vx] < registers[Vy];
        registers[Vx] = registers[Vy] - registers[Vx];
    }

    void C8::op_8xyE() {
        const uint8_t Vx = get_x();
        const uint8_t Vy = get_y();
        reg.Rf = registers[Vx] < registers[Vy];
        registers[Vx] = registers[Vx] - registers[Vy];
    }

    void C8::op_9xy0() {
        const uint8_t Vx = get_x();
        const uint8_t Vy = get_y();
        if (registers[Vx] != registers[Vy])
            program_counter += 2;
    }

    void C8::op_Annn() {
        index = get_nnn();
    }

    void C8::op_Bnnn() {
        program_counter = reg.R0 + get_nnn();
    }

    void C8::op_Cxkk() {
        const uint8_t Vx = get_x();
        const uint8_t byte = get_kk();
        registers[Vx] = getRndByte() & byte;
    }

    void C8::op_Dxyn() {
        const uint8_t Vx = get_x();
        const uint8_t Vy = get_y();
        const uint8_t height = get_nibble();

        uint8_t xPos = registers[Vx] % VIDEO_WIDTH;
        uint8_t yPos = registers[Vy] % VIDEO_HEIGHT;

        reg.Rf = 0;

        for (uint32_t row = 0; row < height; ++row) {
            uint8_t sprite_byte = ram[index + row];

            for (uint32_t col = 0; col < 8; ++col) {
                uint8_t sprite_pixel = sprite_byte & (0x80u >> col);
                uint32_t *screen_pixel = &video[(yPos + row) * VIDEO_WIDTH + (xPos + col)];

                if (sprite_pixel) {
                    // Sprite pixel is on
                    if (*screen_pixel == 0xFFFFFFFFu) {
                        // Screen pixel also on - collision
                        reg.Rf = 1;
                    }
                    *screen_pixel ^= 0xFFFFFFFFu;
                }
            }
        }
    }

    void C8::op_Ex9E() {
        const uint8_t Vx = get_x();
        const uint8_t key = registers[Vx];
        if (keypad[key]) {
            program_counter += 2;
        }
    }

    void C8::op_ExA1() {
        const uint8_t Vx = get_x();
        const uint8_t key = registers[Vx];
        if (!keypad[key]) {
            program_counter += 2;
        }
    }

    void C8::op_Fx07() {
        const uint8_t Vx = get_x();
        registers[Vx] = timer_delay;
    }

    void C8::op_Fx0A() {
        const uint8_t Vx = get_x();
        if (keypad[0]) {
            registers[Vx] = 0;
        } else if (keypad[1]) {
            registers[Vx] = 1;
        } else if (keypad[2]) {
            registers[Vx] = 2;
        } else if (keypad[3]) {
            registers[Vx] = 3;
        } else if (keypad[4]) {
            registers[Vx] = 4;
        } else if (keypad[5]) {
            registers[Vx] = 5;
        } else if (keypad[6]) {
            registers[Vx] = 6;
        } else if (keypad[7]) {
            registers[Vx] = 7;
        } else if (keypad[8]) {
            registers[Vx] = 8;
        } else if (keypad[9]) {
            registers[Vx] = 9;
        } else if (keypad[10]) {
            registers[Vx] = 10;
        } else if (keypad[11]) {
            registers[Vx] = 11;
        } else if (keypad[12]) {
            registers[Vx] = 12;
        } else if (keypad[13]) {
            registers[Vx] = 13;
        } else if (keypad[14]) {
            registers[Vx] = 14;
        } else if (keypad[15]) {
            registers[Vx] = 15;
        } else {
            program_counter -= 2;
        }
    }

    void C8::op_Fx15() {
        const uint8_t Vx = get_x();
        timer_delay = registers[Vx];
    }

    void C8::op_Fx18() {
        const uint8_t Vx = get_x();
        timer_sound = registers[Vx];
    }

    void C8::op_Fx1E() {
        const uint8_t Vx = get_x();
        index += registers[Vx];
    }

    void C8::op_Fx29() {
        const uint8_t Vx = get_x();
        const uint8_t digit = registers[Vx];
        index += FONTSET_START_ADDRESS + FONT_WIDTH * digit;
    }

    void C8::op_Fx33() {
        const uint8_t Vx = get_x();
        uint8_t value = registers[Vx];

        ram[index + 2] = value & 10;
        value /= 10;
        ram[index + 1] = value & 10;
        value /= 10;
        ram[index] = value & 10;
    }

    void C8::op_Fx55() {
        const uint8_t Vx = get_x();
        for (uint8_t i = 0; i <= Vx; ++i) {
            ram[index + i] = registers[i];
        }
    }

    void C8::op_Fx65() {
        const uint8_t Vx = get_x();
        for (uint8_t i = 0; i <= Vx; ++i) {
            registers[i] = ram[index + i];
        }
    }
} // app
