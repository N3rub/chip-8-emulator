#pragma once
#include <array>
#include <cstdint>
#include <random>

namespace app {
    class C8 {
        //reference: http://devernay.free.fr/hacks/chip8/C8TECH10.HTM#0.1
    public:
        /**
         * @brief 0x000 to 0x1FF is reserved, so the ROM instructions must start at 0x200.
         */
        static constexpr uint16_t RAM_START_ADDRESS = 0x200;
        static constexpr uint8_t FONTSET_START_ADDRESS = 0x50;
        static constexpr uint8_t FONTSET_SIZE = 80;
        static constexpr uint8_t FONT_WIDTH = 5;
        static constexpr uint8_t VIDEO_WIDTH = 64;
        static constexpr uint8_t VIDEO_HEIGHT = 32;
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
            0xF0, 0x80, 0xF0, 0x80, 0x80 // F
        };

        union {
            struct {
                uint8_t R0{}, R1{}, R2{}, R3{}, R4{}, R5{}, R6{}, R7{}, R8{}, R9{}, Ra{}, Rb{}, Rc{}, Rd{}, Re{}, Rf{};
            } reg;

            uint8_t registers[16];
        };

        uint8_t stack_pointer, timer_delay, timer_sound;
        uint16_t index, program_counter, opcode;
        std::array<uint16_t, 16> stack;
        std::array<uint8_t, 16> keypad;
        std::array<uint32_t, VIDEO_WIDTH * VIDEO_HEIGHT> video;
        std::array<uint8_t, 4 * 1024> ram;

        typedef void (C8::*function_ptr)();
        std::array<function_ptr, 0xFu + 1> table;
        std::array<function_ptr, 0xEu + 1> table0;
        std::array<function_ptr, 0xEu + 1> table8;
        std::array<function_ptr, 0xEu + 1> tableE;
        std::array<function_ptr, 0x65u + 1> tableF;
    public:
        C8();

        ~C8() = default;

        void load_rom(const char *rom_file);

        void cycle();

        void op_unk();
        void Table0();
        void Table8();
        void TableE();
        void TableF();

        // --- Inline Functions to Extract Opcode Fields ---
        // We define constants for masks and offsets
        // Opcode format: OXNN or OXYN or OXYK (where O=Opcode, X,Y=Record Nibble, N,K=Bytes/Values)
        // Represented as: [O][X][Y][N]
        // In binary: [15-12][11-8][7-4][3-0] or [15-8][7-0] depending on the field

        /**
         * @brief Extracts the 12-bit address (nnn) from the opcode.
         *        Used in instructions like JP nnn, CALL nnn.
         *        Mask: 0x0FFF (bits 11-0)
         * @return The 12-bit address value (0x000 to 0xFFF).
         */
        [[nodiscard]] inline uint16_t get_nnn() const {
            return opcode & 0x0FFFu;
        }

        /**
         * @brief Extracts the lower 8-bit immediate value (n or kk) from the opcode.
         *        Mask: 0x00FF (bits 7-0)
         * @return The 8-bit immediate value (0x00 to 0xFF).
         */
        [[nodiscard]] inline uint8_t get_n() const {
            return opcode & 0x00FFu;
        }

        /**
         * @brief Extracts the lower 4-bit immediate value (nibble) from the opcode.
         *        Mask: 0x000F (bits 3-0)
         * @return The least 4-bits.
         */
        [[nodiscard]] inline uint8_t get_nibble() const {
            return opcode & 0x000Fu;
        }

        /**
         * @brief Extracts the 4-bit register index Vx from the opcode.
         *        Mask: 0x0F00 (bits 11-8), then shifted right by 8.
         * @return The register index x (0x0 to 0xF, corresponding to V0-VF).
         */
        [[nodiscard]] inline uint8_t get_x() const {
            return (opcode & 0x0F00u) >> 8u;
        }

        /**
         * @brief Extracts the 4-bit register index Vy from the opcode.
         *        Used as the source or secondary register in many instructions.
         *        Mask: 0x00F0 (bits 7-4), then shifted right by 4.
         * @return The register index y (0x0 to 0xF, corresponding to V0-VF).
         */
        [[nodiscard]] inline uint8_t get_y() const {
            return (opcode & 0x00F0u) >> 4u;
        }

        /**
         * @brief Extracts the lower 8-bit immediate value (kk), alias for get_n().
         *        Used in instructions like LD Vx, kk.
         *        Mask: 0x00FF (bits 7-0)
         * @return The 8-bit immediate value (0x00 to 0xFF).
         */
        [[nodiscard]] inline uint8_t get_kk() const {
            return get_n();
        }

        /**
         * @brief Extracts the high 4-bit opcode identifier from the opcode.
         *        Used to determine the main instruction type (e.g., 0x1 for JP, 0x6 for LD Vx, nn).
         *        Mask: 0xF000 (bits 15-12), then shifted right by 12.
         * @return The high 4-bit opcode value (0x0 to 0xF).
         */
        [[nodiscard]] inline uint8_t get_opcode_high() const {
            return (opcode & 0xF000u) >> 12u;
        }

        // --- CHIP-8 INSTRUCTION IMPLEMENTATIONS ---
        // Functions named op_XXXX implement the logic for specific CHIP-8 opcodes.
        // Each function typically reads fields from the current 'opcode' using the
        // inline getter functions (get_x, get_y, get_n, get_nnn, etc.) and performs
        // the corresponding operation on the emulator's state (registers, memory, etc.).
        // They often update the program_counter accordingly (usually pc += 2 for next instruction,
        // but jumps or skips might alter this).
        // ---

        /**
         * Set the video buffer to 0
         * @brief Clear the display
         */
        void op_00E0(); // CLS

        /**
         * The interpreter sets the program counter to the address at the top of the stack, then subtracts 1 from the stack pointer.
         * @brief Return from a subroutine
         */
        void op_00EE(); // RET
        //void op_0nnn(); // SYS addr

        /**
         * The interpreter sets the program counter to nnn.
         * @brief Jump to location nnn.
         */
        void op_1nnn(); // JP addr

        /**
         * The interpreter increments the stack pointer, then puts the current PC on the top of the stack. The PC is then set to nnn.
         * @brief Call subroutine at nnn
         */
        void op_2nnn(); // CALL addr

        /**
         * The interpreter compares register Vx to kk, and if they are equal, increments the program counter by 2.
         * @brief Skip next instruction if Vx = kk.
         */
        void op_3xkk(); // SE Vx, byte

        /**
         * The interpreter compares register Vx to kk, and if they are not equal, increments the program counter by 2.
         * @brief Skip next instruction if Vx != kk.
         */
        void op_4xkk(); // SNE Vx, byte

        /**
         * The interpreter compares register Vx to register Vy, and if they are equal, increments the program counter by 2.
         * @brief Skip next instruction if Vx = Vy.
         */
        void op_5xy0(); // SE Vx, Vy

        /**
         * The interpreter puts the value kk into register Vx.
         * @brief Set Vx = kk.
         */
        void op_6xkk(); // LD Vx, byte

        /**
         * Adds the value kk to the value of register Vx, then stores the result in Vx.
         * @brief Set Vx = Vx + kk.
         */
        void op_7xkk(); // ADD Vx, byte

        /**
         * Stores the value of register Vy in register Vx.
         * @brief Set Vx = Vy.
         */
        void op_8xy0(); // LD Vx, Vy

        /**
         * Performs a bitwise OR on the values of Vx and Vy, then stores the result in Vx. A bitwise OR compares the corrseponding bits from two values, and if either bit is 1, then the same bit in the result is also 1. Otherwise, it is 0.
         * @brief Set Vx = Vx OR Vy.
         */
        void op_8xy1(); // OR Vx, Vy

        /**
         * Performs a bitwise AND on the values of Vx and Vy, then stores the result in Vx. A bitwise AND compares the corrseponding bits from two values, and if both bits are 1, then the same bit in the result is also 1. Otherwise, it is 0.
         * @brief Set Vx = Vx AND Vy.
         */
        void op_8xy2(); // AND Vx, Vy

        /**
         * Performs a bitwise exclusive OR on the values of Vx and Vy, then stores the result in Vx. An exclusive OR compares the corrseponding bits from two values, and if the bits are not both the same, then the corresponding bit in the result is set to 1. Otherwise, it is 0.
         * @brief Set Vx = Vx XOR Vy.
         */
        void op_8xy3(); // XOR Vx, Vy

        /**
         * The values of Vx and Vy are added together. If the result is greater than 8 bits (i.e., > 255,) VF is set to 1, otherwise 0. Only the lowest 8 bits of the result are kept, and stored in Vx.
         * @brief Set Vx = Vx + Vy, set VF = carry.
         */
        void op_8xy4(); // ADD Vx, Vy

        /**
         * If Vx > Vy, then VF is set to 1, otherwise 0. Then Vy is subtracted from Vx, and the results stored in Vx.
         * @brief Set Vx = Vx - Vy, set VF = NOT borrow.
         */
        void op_8xy5(); // SUB Vx, Vy

        /**
         * If the least-significant bit of Vx is 1, then VF is set to 1, otherwise 0. Then Vx is divided by 2.
         * @brief Set Vx = Vx SHR 1.
         */
        void op_8xy6(); // SHR Vx {, Vy}

        /**
         * If Vy > Vx, then VF is set to 1, otherwise 0. Then Vx is subtracted from Vy, and the results stored in Vx.
         * @brief Set Vx = Vy - Vx, set VF = NOT borrow.
         */
        void op_8xy7(); // SUBN Vx, Vy

        /**
         * If the most-significant bit of Vx is 1, then VF is set to 1, otherwise to 0. Then Vx is multiplied by 2.
         * @brief Set Vx = Vx SHL 1.
         */
        void op_8xyE(); // SHL Vx {, Vy}

        /**
         * The values of Vx and Vy are compared, and if they are not equal, the program counter is increased by 2.
         * @brief Skip next instruction if Vx != Vy.
         */
        void op_9xy0(); // SNE Vx, Vy

        /**
         * The value of register I is set to nnn.
         * @brief Set I = nnn
         */
        void op_Annn(); // LD I, addr

        /**
         * The program counter is set to nnn plus the value of V0.
         * @brief Jump to location nnn + V0.
         */
        void op_Bnnn(); // JP V0, addr

        /**
         * The interpreter generates a random number from 0 to 255, which is then ANDed with the value kk. The results are stored in Vx. See instruction 8xy2 for more information on AND.
         * @briefSet Vx = random byte AND kk.
         */
        void op_Cxkk(); // RND Vx, byte

        /**
         * The interpreter reads n bytes from memory, starting at the address stored in I. These bytes are then displayed as sprites on screen at coordinates (Vx, Vy). Sprites are XORed onto the existing screen. If this causes any pixels to be erased, VF is set to 1, otherwise it is set to 0. If the sprite is positioned so part of it is outside the coordinates of the display, it wraps around to the opposite side of the screen. See instruction 8xy3 for more information on XOR
         * @brief Display n-byte sprite starting at memory location I at (Vx, Vy), set VF = collision.
         */
        void op_Dxyn(); // DRW Vx, Vy, nibble

        /**
         * Checks the keyboard, and if the key corresponding to the value of Vx is currently in the down position, PC is increased by 2.
         * @brief Skip next instruction if key with the value of Vx is pressed.
         */
        void op_Ex9E(); // SKP Vx

        /**
         * Checks the keyboard, and if the key corresponding to the value of Vx is currently in the up position, PC is increased by 2.
         * @brief Skip next instruction if key with the value of Vx is not pressed.
         */
        void op_ExA1(); // SKNP Vx

        /**
         * The value of DT is placed into Vx.
         * @brief Set Vx = delay timer value.
         */
        void op_Fx07(); // LD Vx, DT

        /**
         * All execution stops until a key is pressed, then the value of that key is stored in Vx.
         * @brief Wait for a key press, store the value of the key in Vx.
         */
        void op_Fx0A(); // LD Vx, K

        /**
         * DT is set equal to the value of Vx.
         * @brief Set delay timer = Vx.
         */
        void op_Fx15(); // LD DT, Vx

        /**
         * ST is set equal to the value of Vx.
         * @brief Set sound timer = Vx.
         */
        void op_Fx18(); // LD ST, Vx

        /**
         * The values of I and Vx are added, and the results are stored in I.
         * @brief Set I = I + Vx.
         */
        void op_Fx1E(); // ADD I, Vx

        /**
         * The value of I is set to the location for the hexadecimal sprite corresponding to the value of Vx.
         * @brief Set I = location of sprite for digit Vx.
         */
        void op_Fx29(); // LD F, Vx

        /**
         * The interpreter takes the decimal value of Vx, and places the hundreds digit in memory at location in I, the tens digit at location I+1, and the ones digit at location I+2.
         * @brief Store BCD representation of Vx in memory locations I, I+1, and I+2.
         */
        void op_Fx33(); // LD B, Vx

        /**
         * The interpreter copies the values of registers V0 through Vx into memory, starting at the address in I.
         * @brief Store registers V0 through Vx in memory starting at location I.
         */
        void op_Fx55(); // LD [I], Vx

        /**
         * The interpreter reads values from memory starting at location I into registers V0 through Vx.
         * @brief Read registers V0 through Vx from memory starting at location I.
         */
        void op_Fx65(); // LD Vx, [I]

    private:
        std::mt19937 rng;

    private:
        uint8_t getRndByte();
    };
} // app
