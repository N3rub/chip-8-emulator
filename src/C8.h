#pragma once
#include <array>
#include <cstdint>
#include <random>

namespace app {
    class C8 {
    public:
        /**
         * @brief 0x000 to 0x1FF is reserved, so the ROM instructions must start at 0x200.
         */
        static constexpr uint16_t RAM_START_ADDRESS = 0x200;
        static constexpr uint8_t FONTSET_START_ADDRESS = 0x50;
        static constexpr uint8_t FONTSET_SIZE = 80;
        static constexpr std::array<uint8_t, FONTSET_SIZE> fontset = {
            0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
            0x20, 0x60, 0x20, 0x20, 0x70, // 1
            0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
            0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
            0x90, 0x90, 0xF0, 0x10, 0x10, // 4
            0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
            0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
            0xF0, 0x10, 0x20, 0x40, 0x40, // 7
            0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
            0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
            0xF0, 0x90, 0xF0, 0x90, 0x90, // A
            0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
            0xF0, 0x80, 0x80, 0x80, 0xF0, // C
            0xE0, 0x90, 0x90, 0x90, 0xE0, // D
            0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
            0xF0, 0x80, 0xF0, 0x80, 0x80  // F
        };

        union {
            struct {
                uint8_t R0{}, R1{}, R2{}, R3{}, R4{}, R5{}, R6{}, R7{}, R8{}, R9{}, Ra{}, Rb{}, Rc{}, Rd{}, Re{}, Rf{};
            };

            uint8_t registers[16];
        };

        uint16_t Ri, pc, opcode;
        uint8_t stack_pointer, timer_delay, timer_snd;
        std::array<uint8_t, 16> keypad;
        std::array<uint32_t, 64 * 32> video;
        std::array<uint8_t, 4 * 1024> ram;

    public:
        C8();

        ~C8() = default;

        void load_rom(const char *rom_file);

    private:
        std::mt19937 rng;

    private:
        uint8_t getRndByte();
    };
} // app
