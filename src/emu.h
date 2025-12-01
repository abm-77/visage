#pragma once

#include <chrono>
#include <cstring>
#include <fstream>
#include <random>
#include <string>

#include "metadata.h"
#include "types.h"

static constexpr u8 FONTSET_DATA[] = {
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
static constexpr u32 FONTSET_SIZE = sizeof(FONTSET_DATA) / sizeof(u8);

class C8Emu {
public:
  typedef void (C8Emu::*C8Func)();

  static constexpr u32 START_ADDRESS = 0x200;
  static constexpr u32 FONTSET_START_ADDRESS = 0x50;
  static constexpr u32 MEMORY_SIZE = kilobytes(4);
  static constexpr u32 SCREEN_WIDTH = metadata::DEFAULT_WIDTH;
  static constexpr u32 SCREEN_HEIGHT = metadata::DEFAULT_HEIGHT;
  static constexpr u32 SCREEN_SIZE = SCREEN_WIDTH * SCREEN_HEIGHT * sizeof(u32);
  static constexpr f32 CYCLE_DELAY = metadata::DEFAULT_CYCLE_DELAY;

public:
  C8Emu() {
    std::memset(memory, 0, kilobytes(4));

    pc = START_ADDRESS;

    std::memcpy(&memory[FONTSET_START_ADDRESS], FONTSET_DATA, FONTSET_SIZE);

    randomByte = std::uniform_int_distribution<u8>(0, 255u);

    initFunctionTable();
  }

  /*
   * CLS
   * */
  void OP_00E0() { std::memset(screen, 0, SCREEN_SIZE); }

  /*
   * RET
   * */
  void OP_00EE() {
    sp -= 1;
    pc = callStack[sp];
  }

  /* JMP addr
   *
   * Jumps to address nnn
   * */
  void OP_1nnn() { pc = opcode & 0x0FFFu; }

  /* Call addr
   *
   * Call function at addr nnn
   * */
  void OP_2nnn() {
    callStack[sp] = pc;
    sp += 1;
    pc = opcode & 0x0FFFu;
  }

  /*
   * SE Vx, byte
   *
   * Skips next instruction if V[x] == kk
   * */
  void OP_3xkk() {
    auto x = (opcode & 0x0F00u) >> 8u;
    auto val = opcode & 0x00FFu;
    if (V[x] == val)
      pc += 2;
  }

  /* SNE Vx, byte
   *
   * Skips next instruction if V[x] != kk
   * */
  void OP_4xkk() {
    auto x = (opcode & 0x0F00u) >> 8u;
    auto val = opcode & 0x00FFu;
    if (V[x] != val)
      pc += 2;
  }

  /*
   * SE Vx, Vy
   *
   * Skips next instruction if V[x] == Vy
   * */
  void OP_5xy0() {
    auto x = (opcode & 0x0F00u) >> 8u;
    auto y = (opcode & 0x00F0u) >> 4u;
    if (V[x] == V[y])
      pc += 2;
  }

  /*
   * LD Vx, byte
   *
   * V[x] = kk
   * */
  void OP_6xkk() {
    auto x = (opcode & 0x0F00u) >> 8u;
    auto val = opcode & 0x00FFu;
    V[x] = val;
  }

  /*
   * ADD Vx, byte
   *
   * V[x] += kk
   * */
  void OP_7xkk() {
    auto x = (opcode & 0x0F00u) >> 8u;
    auto val = opcode & 0x00FFu;
    V[x] += val;
  }

  /*
   * LD Vx, Vy
   *
   * V[x] = Vy
   * */
  void OP_8xy0() {
    auto x = (opcode & 0x0F00u) >> 8u;
    auto y = (opcode & 0x00F0u) >> 4u;
    V[x] = V[y];
  }

  /*
   * OR Vx, Vy
   *
   * V[x] |= Vy
   * */
  void OP_8xy1() {
    auto x = (opcode & 0x0F00u) >> 8u;
    auto y = (opcode & 0x00F0u) >> 4u;
    V[x] |= V[y];
  }

  /*
   * AND Vx, Vy
   *
   * V[x] &= Vy
   * */
  void OP_8xy2() {
    auto x = (opcode & 0x0F00u) >> 8u;
    auto y = (opcode & 0x00F0u) >> 4u;
    V[x] &= V[y];
  }

  /*
   * XOR Vx, Vy
   *
   * V[x] ^= Vy
   * */
  void OP_8xy3() {
    auto x = (opcode & 0x0F00u) >> 8u;
    auto y = (opcode & 0x00F0u) >> 4u;
    V[x] ^= V[y];
  }

  /*
   * ADD Vx, Vy
   *
   * Vx and Vy are added together. If the result overflows u8, VF = 1, otherwise
   * VF = 0. Lower 8 bits of result are stored in V[x].
   * */
  void OP_8xy4() {
    auto x = (opcode & 0x0F00u) >> 8u;
    auto y = (opcode & 0x00F0u) >> 4u;
    auto sum = V[x] + V[y];
    V[0xF] = static_cast<u8>(sum > 255);
    V[x] = sum & (0xFFu);
  }

  /*
   * SUB Vx, Vy
   *
   * Vx -= Vy, VF = NOT borrowed
   * */
  void OP_8xy5() {
    auto x = (opcode & 0x0F00u) >> 8u;
    auto y = (opcode & 0x00F0u) >> 4u;
    V[0xF] = static_cast<u8>(V[x] > V[y]);
    V[x] -= V[y];
  }

  /*
   * SHR Vx
   *
   * V[x] >>= 1
   * If LSB of V[x] == 1, VF = 1, else VF = 0
   * */
  void OP_8xy6() {
    auto x = (opcode & 0x0F00u) >> 8u;
    V[0xF] = V[x] & 0x1;
    V[x] >>= 1;
  }

  /*
   * SUBN Vx, Vy
   *
   * Vx = Vy - Vx, VF = NOT borrowed
   * */
  void OP_8xy7() {
    auto x = (opcode & 0x0F00u) >> 8u;
    auto y = (opcode & 0x00F0u) >> 4u;
    V[0xF] = static_cast<u8>(V[y] > V[x]);
    V[x] = V[y] - V[x];
  }

  /*
   * SHL Vx
   *
   * V[x] <<= 1
   * If MSB of V[x] == 1, VF = 1, else VF = 0
   * */
  void OP_8xyE() {
    auto x = (opcode & 0x0F00u) >> 8u;
    V[0xF] = (V[x] & 0x80u) >> 7u;
    V[x] <<= 1;
  }

  /* SNE Vx, Vy
   *
   * Skips next instruction if V[x] != V[y]
   * */
  void OP_9xy0() {
    auto x = (opcode & 0x0F00u) >> 8u;
    auto y = (opcode & 0x00F0u) >> 4u;
    if (V[x] != V[y])
      pc += 2;
  }

  /*
   * LD I, addr
   *
   * I = nnn
   * */
  void OP_Annn() { I = opcode & 0x0FFFu; }

  /*
   * JP V0, addr
   *
   * Jump to location nnn + V0
   * */
  void OP_Bnnn() {
    auto base = opcode & 0x0FFFu;
    pc = base + V[0];
  }

  /*
   * RND Vx, byte
   *
   * V[x] = randomn_byte(0, 255) & kk
   * */
  void OP_Cxkk() {
    auto x = (opcode & 0x0F00u) >> 8u;
    auto val = opcode & 0x00FFu;
    V[x] = randomByte(rng) & val;
  }

  /*
   * DRW Vx, Vy, nibble
   *
   * Display n-byte sprite starting at memory locatoin I at (Vx, Vy), set VF =
   * collision
   *
   * The interpreter reads n bytes from memory, starting at the address stored
   * in I. These bytes are then displayed as sprites on screen at coordinates
   * (Vx, Vy). Sprites are XORed onto the existing screen. If this causes any
   * pixels to be erased, VF is set to 1, otherwise it is set to 0. If the
   * sprite is positioned so part of it is outside the coordinates of the
   * display, it wraps around to the opposite side of the screen.
   * */
  void OP_Dxyn() {
    auto x = (opcode & 0x0F00u) >> 8u;
    auto y = (opcode & 0x00F0u) >> 4u;
    auto height = opcode & 0x000Fu;
    auto screenX = V[x] % SCREEN_WIDTH;
    auto screenY = V[y] % SCREEN_HEIGHT;

    V[0xF] = 0;

    for (auto row = 0u; row < height; row++) {
      auto byte = memory[I + row];
      for (auto col = 0u; col < 8u; col++) {
        auto spritePx = byte & (0x80u >> col);
        auto *screenPx =
            &screen[(screenY + row) * SCREEN_WIDTH + (screenX + col)];
        if (spritePx) {
          if (*screenPx == 0xFFFFFFFFu)
            V[0xF] = 1;
          *screenPx ^= 0xFFFFFFFFu;
        }
      }
    }
  }

  /*
   * SKP Vx
   *
   * Skip next instruction if key with value V[x] is pressed
   * */
  void OP_Ex9E() {
    auto x = (opcode & 0x0F00u) >> 8u;
    if (input[V[x]])
      pc += 2;
  }

  /*
   * SKNP Vx
   *
   * Skip next instruction if key with value V[x] is NOT pressed
   * */
  void OP_ExA1() {
    auto x = (opcode & 0x0F00u) >> 8u;
    if (!input[V[x]])
      pc += 2;
  }

  /*
   * LD Vx, DT
   *
   * Set V[x] = delayTimer
   * */
  void OP_Fx07() {
    auto x = (opcode & 0x0F00u) >> 8u;
    V[x] = delayTimer;
  }

  /*
   * LD Vx, K
   *
   * Wait for a key press, store value into V[x].
   * All execution stops until key is pressed.
   * */
  void OP_Fx0A() {
    auto x = (opcode & 0x0F00u) >> 8u;
    auto keyPressed = false;
    for (i32 i = 0; i < 16; i++) {
      if (input[i]) {
        V[x] = i;
        keyPressed = true;
        break;
      }
    }

    if (!keyPressed)
      pc -= 2;
  }

  /*
   * LD DT, Vx
   *
   * delayTimer = V[x]
   * */
  void OP_Fx15() {
    auto x = (opcode & 0x0F00u) >> 8u;
    delayTimer = V[x];
  }

  /*
   * LD ST, Vx
   *
   * soundTimer = V[x]
   * */
  void OP_Fx18() {
    auto x = (opcode & 0x0F00u) >> 8u;
    soundTimer = V[x];
  }

  /*
   * ADD I, Vx
   *
   * I += V[x]
   * */
  void OP_Fx1E() {
    auto x = (opcode & 0x0F00u) >> 8u;
    I += V[x];
  }

  /*
   * LD F, Vx
   *
   * I = locaton of spirte for digit Vx
   * */
  void OP_Fx29() {
    auto x = (opcode & 0x0F00u) >> 8u;
    I = FONTSET_START_ADDRESS + (V[x] * 5);
  }

  /*
   * LD B, Vx
   *
   * Store BCD rep of Vx in memory locations I, I+1, and I+2.
   * hundreds @ I, tens at I+1, and ones at I+2.
   * */
  void OP_Fx33() {
    auto x = (opcode & 0x0F00u) >> 8u;
    auto val = V[x];
    memory[I + 2] = val % 10;
    val /= 10;
    memory[I + 1] = val % 10;
    val /= 10;
    memory[I + 0] = val % 10;
  }

  /*
   * LD [I], Vx
   *
   * Store registers V0 through V[x] to memory starting at location I
   * */
  void OP_Fx55() {
    auto Vx = (opcode & 0x0F00u) >> 8u;
    std::memcpy(&memory[I], V, Vx + 1);
  }

  /*
   * LD Vx, [I]
   *
   * Reads registers V0 through V[x] to registers from memory starting at
   * location I
   * */
  void OP_Fx65() {
    auto Vx = (opcode & 0x0F00u) >> 8u;
    std::memcpy(V, &memory[I], Vx + 1);
  }

  /*
   * NOP
   * */
  void OP_NOP() {}

  void initFunctionTable() {
    table[0x0] = &C8Emu::Table0;
    table[0x1] = &C8Emu::OP_1nnn;
    table[0x2] = &C8Emu::OP_2nnn;
    table[0x3] = &C8Emu::OP_3xkk;
    table[0x4] = &C8Emu::OP_4xkk;
    table[0x5] = &C8Emu::OP_5xy0;
    table[0x6] = &C8Emu::OP_6xkk;
    table[0x7] = &C8Emu::OP_7xkk;
    table[0x8] = &C8Emu::Table8;
    table[0x9] = &C8Emu::OP_9xy0;
    table[0xA] = &C8Emu::OP_Annn;
    table[0xB] = &C8Emu::OP_Bnnn;
    table[0xC] = &C8Emu::OP_Cxkk;
    table[0xD] = &C8Emu::OP_Dxyn;
    table[0xE] = &C8Emu::TableE;
    table[0xF] = &C8Emu::TableF;

    for (size_t i = 0; i <= 0xE; i++) {
      table0[i] = &C8Emu::OP_NOP;
      table8[i] = &C8Emu::OP_NOP;
      tableE[i] = &C8Emu::OP_NOP;
    }

    table0[0x0] = &C8Emu::OP_00E0;
    table0[0xE] = &C8Emu::OP_00EE;

    table8[0x0] = &C8Emu::OP_8xy0;
    table8[0x1] = &C8Emu::OP_8xy1;
    table8[0x2] = &C8Emu::OP_8xy2;
    table8[0x3] = &C8Emu::OP_8xy3;
    table8[0x4] = &C8Emu::OP_8xy4;
    table8[0x5] = &C8Emu::OP_8xy5;
    table8[0x6] = &C8Emu::OP_8xy6;
    table8[0x7] = &C8Emu::OP_8xy7;
    table8[0xE] = &C8Emu::OP_8xyE;

    tableE[0x1] = &C8Emu::OP_ExA1;
    tableE[0xE] = &C8Emu::OP_Ex9E;

    for (size_t i = 0; i <= 0x65; i++) {
      tableF[i] = &C8Emu::OP_NOP;
    }

    tableF[0x07] = &C8Emu::OP_Fx07;
    tableF[0x0A] = &C8Emu::OP_Fx0A;
    tableF[0x15] = &C8Emu::OP_Fx15;
    tableF[0x18] = &C8Emu::OP_Fx18;
    tableF[0x1E] = &C8Emu::OP_Fx1E;
    tableF[0x29] = &C8Emu::OP_Fx29;
    tableF[0x33] = &C8Emu::OP_Fx33;
    tableF[0x55] = &C8Emu::OP_Fx55;
    tableF[0x65] = &C8Emu::OP_Fx65;
  }

  void Table0() { ((*this).*(table0[opcode & 0x000Fu]))(); }
  void Table8() { ((*this).*(table8[opcode & 0x000Fu]))(); }
  void TableE() { ((*this).*(tableE[opcode & 0x000Fu]))(); }
  void TableF() { ((*this).*(tableF[opcode & 0x00FFu]))(); }

  bool loadROM(std::string_view filename) {
    std::ifstream file(filename.data(), std::ios::binary | std::ios::ate);

    if (file.is_open()) {
      std::streampos size = file.tellg();
      char *buffer = new char[size];

      file.seekg(0, std::ios::beg);
      file.read(buffer, size);
      file.close();

      std::memcpy(&memory[START_ADDRESS], buffer, size);

      delete[] buffer;
      return true;
    }
    return false;
  }

  void cycle() {
    opcode = (memory[pc] << 8u) | memory[pc + 1];

    pc += 2;

    ((*this).*(table[(opcode & 0xF000u) >> 12u]))();

    if (delayTimer > 0)
      delayTimer--;

    if (soundTimer > 0)
      soundTimer--;
  }

  u32 *getScreenBuffer() { return screen; }

  u8 *getInput() { return input; }

private:
  // Registers: V0 - Vf
  u8 V[16];

  /*
   * Address Space: 0x000 to 0xFFF
   *
   * 0x000-0x1FF: originally reserved for C8 interpreter, but we won't use it
   * except for:
   *
   * 0x050-0x0A0: storage space for 16-bit built-in characters
   * 0x200-0xFFF: instructions from the ROM start at 0x200, anything leftover is
   * free to use
   *
   * */
  u8 memory[MEMORY_SIZE];

  /*
   * Special register used to store memory addresses used in operations.
   */
  u16 I;

  /*
   * Program Counter
   *
   * Instructions in C8 are (always) 2 bytes long, so we need to fetch and
   * combine the values at PC and PC+1, then increment the PC by 2 (bytes).
   * */
  u16 pc;

  /*
   * Call Stack
   * */
  u16 callStack[16];

  /*
   * Stack Pointer
   * */
  u8 sp;

  /*
   * Delay timer
   *
   * If the timer is 0, it stays at 0. If it's greater than zero, it decrements
   * by 1 at a rate of 60Hz.
   * */
  u8 delayTimer;

  /*
   * Sound timer
   *
   * If the timer is 0, it stays at 0. If it's greater than zero, it decrements
   * by 1 at a rate of 60Hz. Plays a buzz while non-zero.
   * */
  u8 soundTimer;

  /*
   * Input
   *
   * Mapping:
   * Keypad       Keyboard
   * +-+-+-+-+    +-+-+-+-+
   * |1|2|3|C|    |1|2|3|4|
   * +-+-+-+-+    +-+-+-+-+
   * |4|5|6|D|    |Q|W|E|R|
   * +-+-+-+-+ => +-+-+-+-+
   * |7|8|9|E|    |A|S|D|F|
   * +-+-+-+-+    +-+-+-+-+
   * |A|0|B|F|    |Z|X|C|V|
   * +-+-+-+-+    +-+-+-+-+
   * */
  u8 input[16];

  /*
   * Video
   *
   * 0x00000000 = off
   * 0xFFFFFFFF = on
   *
   * Draw XORs pixels in sprite and currently stored screen pixel
   * */
  u32 screen[SCREEN_WIDTH * SCREEN_HEIGHT];

  /*
   * Stores current opcode
   * */
  u16 opcode;

  std::random_device rng;
  std::uniform_int_distribution<u8> randomByte;

  C8Func table[0xF + 1];
  C8Func table0[0xE + 1];
  C8Func table8[0xE + 1];
  C8Func tableE[0xE + 1];
  C8Func tableF[0x65 + 1];
};
