/*
 * ObjectivelyMVC: Object oriented MVC framework for SDL3 and C.
 * Copyright (C) 2014 Jay Dolan <jay@jaydolan.com>
 *
 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 * claim that you wrote the original software. If you use this software
 * in a product, an acknowledgment in the product documentation would be
 * appreciated but is not required.
 *
 * 2. Altered source versions must be plainly marked as such, and must not be
 * misrepresented as being the original software.
 *
 * 3. This notice may not be removed or altered from any source distribution.
 */

#include <assert.h>
#include <math.h>

#include "Window.h"

/**
 * @brief The window property that holds its content scale.
 */
#define MVC_CONTENT_SCALE "contentScale"

void MVC_SetContentScale(SDL_Window *window, float scale) {

  assert(scale > 0.f);

  SDL_SetFloatProperty(SDL_GetWindowProperties(window), MVC_CONTENT_SCALE, scale);
}

float MVC_ContentScale(SDL_Window *window) {
  return window ? SDL_GetFloatProperty(SDL_GetWindowProperties(window), MVC_CONTENT_SCALE, 1.f) : 1.f;
}

float MVC_PixelDensity(SDL_Window *window) {
  return SDL_GetWindowPixelDensity(window) * MVC_ContentScale(window);
}

SDL_Size MVC_WindowSize(SDL_Window *window) {

  int w = 0, h = 0;
  SDL_GetWindowSize(window, &w, &h);

  const float scale = MVC_ContentScale(window);

  return MakeSize((int) SDL_roundf(w / scale), (int) SDL_roundf(h / scale));
}

SDL_Point MVC_MousePosition(SDL_Window *window) {

  float x, y;
  SDL_GetMouseState(&x, &y);

  const float scale = MVC_ContentScale(window);

  return MakePoint(x / scale, y / scale);
}

SDL_Rect MVC_TransformToWindow(SDL_Window *window, const SDL_Rect *rect) {

  assert(rect);

  const float pixelDensity = MVC_PixelDensity(window);

  // SDL_gpu uses top-left origin (same as SDL), so no Y-flip is required.
  const float x = SDL_roundf(rect->x * pixelDensity);
  const float y = SDL_roundf(rect->y * pixelDensity);
  const float w = SDL_roundf(rect->w * pixelDensity);
  const float h = SDL_roundf(rect->h * pixelDensity);

  return (SDL_Rect) {
    .x = (int) x,
    .y = (int) y,
    .w = (int) w,
    .h = (int) h,
  };
}
