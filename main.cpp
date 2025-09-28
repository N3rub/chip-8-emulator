#include <chrono>
#include <iostream>

#include "src/C8.h"
#include "src/Platform.h"

int main(int argc, char** argv) {
    if (argc != 4) {
        std::cerr << "Usage: " << argv[0] << " <Scale> <Delay> <ROM>\n";
        std::exit(EXIT_FAILURE);
    }

    int videoScale = std::stoi(argv[1]);
    int cycleDelay = std::stoi(argv[2]);
    char const* romFilename = argv[3];

    app::Platform platform("CHIP-8 Emulator", app::C8::VIDEO_WIDTH * videoScale, app::C8::VIDEO_HEIGHT * videoScale, app::C8::VIDEO_WIDTH, app::C8::VIDEO_HEIGHT);

    app::C8 C8;
    C8.load_rom(romFilename);

    int videoPitch = sizeof(C8.video[0]) * app::C8::VIDEO_WIDTH;

    auto lastCycleTime = std::chrono::high_resolution_clock::now();
    bool quit = false;

    while (!quit)
    {
        quit = platform.ProcessInput(C8.keypad.data());

        auto currentTime = std::chrono::high_resolution_clock::now();
        float dt = std::chrono::duration<float, std::chrono::milliseconds::period>(currentTime - lastCycleTime).count();

        if (dt > cycleDelay)
        {
            lastCycleTime = currentTime;
            C8.cycle();
            platform.Update(C8.video.data(), videoPitch);
        }
    }


    return 0;
}
