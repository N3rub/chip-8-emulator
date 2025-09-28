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

        table[0x0u] = &C8::Table0;
        table[0x1u] = &C8::op_1nnn;
        table[0x2u] = &C8::op_2nnn;
        table[0x3u] = &C8::op_3xkk;
        table[0x4u] = &C8::op_4xkk;
        table[0x5u] = &C8::op_5xy0;
        table[0x6u] = &C8::op_6xkk;
        table[0x7u] = &C8::op_7xkk;
        table[0x8u] = &C8::Table8;
        table[0x9u] = &C8::op_9xy0;
        table[0xAu] = &C8::op_Annn;
        table[0xBu] = &C8::op_Bnnn;
        table[0xCu] = &C8::op_Cxkk;
        table[0xDu] = &C8::op_Dxyn;
        table[0xEu] = &C8::TableE;
        table[0xFu] = &C8::TableF;

        for (size_t i = 0; i <= 0xEu; i++)
        {
            table0[i] = &C8::op_unk;
            table8[i] = &C8::op_unk;
            tableE[i] = &C8::op_unk;
        }

        table0[0x0u] = &C8::op_00E0;
        table0[0xEu] = &C8::op_00EE;

        table8[0x0u] = &C8::op_8xy0;
        table8[0x1u] = &C8::op_8xy1;
        table8[0x2u] = &C8::op_8xy2;
        table8[0x3u] = &C8::op_8xy3;
        table8[0x4u] = &C8::op_8xy4;
        table8[0x5u] = &C8::op_8xy5;
        table8[0x6u] = &C8::op_8xy6;
        table8[0x7u] = &C8::op_8xy7;
        table8[0xEu] = &C8::op_8xyE;

        tableE[0x1u] = &C8::op_ExA1;
        tableE[0xEu] = &C8::op_Ex9E;

        for (size_t i = 0; i <= 0x65u; i++)
        {
            tableF[i] = &C8::op_unk;
        }

        tableF[0x07u] = &C8::op_Fx07;
        tableF[0x0Au] = &C8::op_Fx0A;
        tableF[0x15u] = &C8::op_Fx15;
        tableF[0x18u] = &C8::op_Fx18;
        tableF[0x1Eu] = &C8::op_Fx1E;
        tableF[0x29u] = &C8::op_Fx29;
        tableF[0x33u] = &C8::op_Fx33;
        tableF[0x55u] = &C8::op_Fx55;
        tableF[0x65u] = &C8::op_Fx65;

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

    void C8::cycle() {
        opcode = (ram[program_counter] << 8) | (ram[program_counter + 1]);
        program_counter += 2;
        // Decode and Execute:
        // 1. Extract the high 4 bits of the opcode to determine the main instruction group (0x0 to 0xF).
        // 2. Use this high nibble as an index into the 'table' array of function pointers.
        // 3. Call the corresponding instruction handler function via the function pointer.
        //    For opcodes like 0x0, 0x8, 0xE, 0xF, this handler might be a secondary dispatch function
        //    (e.g., Table0, Table8, TableE, TableF) which will perform further decoding.
        ((this)->*(table[get_opcode_high()]))();
        if (timer_delay > 0)
            --timer_delay;
        if (timer_sound > 0)
            --timer_sound;
    }

    void C8::op_unk() {}
    // Secondary dispatch for opcodes starting with 0x8 (e.g., 0x8xy0, 0x8xy1, ..., 0x8xyE).
    // 1. Extract the low 4 bits (last nibble) of the opcode.
    // 2. Use this low nibble as an index into the 'table8' array of function pointers.
    // 3. Call the corresponding specific instruction handler function (e.g., OP_8xy0, OP_8xy1, ..., OP_8xyE).

    void C8::Table0() {
        // Secondary dispatch for opcodes starting with 0x0 (e.g., 0x00E0, 0x00EE).
        // 1. Extract the low 4 bits (last nibble) of the opcode.
        // 2. Use this low nibble as an index into the 'table0' array of function pointers.
        // 3. Call the corresponding specific instruction handler function (e.g., OP_00E0, OP_00EE).
        ((this)->*(table0[get_nibble()]))();
    }
    void C8::Table8() {
        // Secondary dispatch for opcodes starting with 0x8 (e.g., 0x8xy0, 0x8xy1, ..., 0x8xyE).
        // 1. Extract the low 4 bits (last nibble) of the opcode.
        // 2. Use this low nibble as an index into the 'table8' array of function pointers.
        // 3. Call the corresponding specific instruction handler function (e.g., OP_8xy0, OP_8xy1, ..., OP_8xyE).
        ((this)->*(table8[get_nibble()]))();
    }
    void C8::TableE() {
        // Secondary dispatch for opcodes starting with 0xE (e.g., 0xEx9E, 0xExA1).
        // 1. Extract the low 4 bits (last nibble) of the opcode.
        // 2. Use this low nibble as an index into the 'tableE' array of function pointers.
        // 3. Call the corresponding specific instruction handler function (e.g., OP_Ex9E, OP_ExA1).
        ((this)->*(tableE[get_nibble()]))();
    }
    void C8::TableF() {
        // Secondary dispatch for opcodes starting with 0xF (e.g., 0xFx07, 0xFx0A, ..., 0xFx65).
        // 1. Extract the lower 8 bits (last byte) of the opcode.
        // 2. Use this byte value as an index into the 'tableF' array of function pointers.
        // 3. Call the corresponding specific instruction handler function (e.g., OP_Fx07, OP_Fx0A, ..., OP_Fx65).
        ((this)->*(tableF[get_nibble()]))();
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
