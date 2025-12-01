#pragma once

#include "types.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_render.h>

#include <string_view>
#include <unordered_map>

class C8Platform {
public:
  C8Platform() = delete;

  C8Platform(std::string_view title, i32 windowWidth, i32 windowHeight,
             i32 textureWidth, i32 textureHeight) {

    SDL_Init(SDL_INIT_VIDEO);
    window = SDL_CreateWindow(title.data(), windowWidth, windowHeight, 0);
    renderer = SDL_CreateRenderer(window, nullptr);
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                                SDL_TEXTUREACCESS_STREAMING, textureWidth,
                                textureHeight);
    running = true;
  }

  ~C8Platform() {
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
  }

  void draw(void const *buffer, i32 pitch) {
    SDL_UpdateTexture(texture, nullptr, buffer, pitch);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, texture, nullptr, nullptr);
    SDL_RenderPresent(renderer);
  }

  void handleInput(uint8_t *keys) {
    static const std::unordered_map<SDL_Keycode, int> keyMap = {
        {SDLK_X, 0x0}, {SDLK_1, 0x1}, {SDLK_2, 0x2}, {SDLK_3, 0x3},
        {SDLK_Q, 0x4}, {SDLK_W, 0x5}, {SDLK_E, 0x6}, {SDLK_A, 0x7},
        {SDLK_S, 0x8}, {SDLK_D, 0x9}, {SDLK_Z, 0xA}, {SDLK_C, 0xB},
        {SDLK_4, 0xC}, {SDLK_R, 0xD}, {SDLK_F, 0xE}, {SDLK_V, 0xF}};

    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      switch (event.type) {
      case SDL_EVENT_QUIT:
        running = false;

      case SDL_EVENT_KEY_DOWN: {
        if (event.key.key == SDLK_ESCAPE)
          running = false;

        auto it = keyMap.find(event.key.key);
        if (it != keyMap.end())
          keys[it->second] = 1;
      } break;

      case SDL_EVENT_KEY_UP: {
        auto it = keyMap.find(event.key.key);
        if (it != keyMap.end())
          keys[it->second] = 0;
      } break;
      }
    }
  }

  bool isRunning() { return running; }

private:
  SDL_Window *window;
  SDL_Texture *texture;
  SDL_Renderer *renderer;
  bool running;
};
