#include "C8.h"

#include <fstream>
#include <iosfwd>

namespace app {
    C8::C8()
        : Ri(0), pc(RAM_START_ADDRESS), opcode(0), stack_pointer(0), timer_delay(0), timer_snd(0), keypad(), video(),
          ram(), rng(std::random_device{}()) {
        std::copy(fontset.begin(), fontset.begin(), ram.begin()+FONTSET_START_ADDRESS);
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
        static std::uniform_int_distribution<uint8_t> dist(0,0xFF);
        return dist(rng);
    }

} // app
