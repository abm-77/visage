#include <iostream>

#include "emu.h"
#include "platform.h"
#include "types.h"

int main(int argc, char **argv) {
  if (argc != 2) {
    std::cerr << "visage [ROM]\n";
    std::exit(EXIT_FAILURE);
  }
  std::string romFile = argv[1];

  C8Emu emu;
  if (!emu.loadROM(romFile)) {
    std::cerr << "failed to load rom " << romFile << std::endl;
    std::exit(EXIT_FAILURE);
  }

  i32 screenPitch = sizeof(emu.getScreenBuffer()[0]) * C8Emu::SCREEN_WIDTH;
  C8Platform platform(metadata::PROGRAM_NAME,
                      C8Emu::SCREEN_WIDTH * metadata::DEFAULT_VSCALE,
                      C8Emu::SCREEN_HEIGHT * metadata::DEFAULT_VSCALE,
                      C8Emu::SCREEN_WIDTH, C8Emu::SCREEN_HEIGHT);

  auto last = std::chrono::high_resolution_clock::now();
  while (platform.isRunning()) {
    platform.handleInput(emu.getInput());
    auto now = std::chrono::high_resolution_clock::now();
    auto dt = std::chrono::duration<float, std::chrono::milliseconds::period>(
                  now - last)
                  .count();

    if (dt > C8Emu::CYCLE_DELAY) {
      last = now;
      emu.cycle();
      platform.draw(emu.getScreenBuffer(), screenPitch);
    }
  }
  return 0;
}
