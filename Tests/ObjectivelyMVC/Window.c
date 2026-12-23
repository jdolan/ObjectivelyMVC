/*
 * ObjectivelyMVC: Object oriented MVC framework for SDL3 and C.
 * Copyright (C) 2014 Jay Dolan <jay@jaydolan.com>
 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any damages
 * arising from the use of this software.
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 * 1. The origin of this software must not be misrepresented; you must not
 * claim that you wrote the original software. If you use this software
 * in a product, an acknowledgment in the product documentation would be
 * appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 * misrepresented as being the original software.
 */

#include <check.h>
#include <stdlib.h>

#include "ObjectivelyMVC.h"

static SDL_Window *window;

static void setup(void) {
  SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
  ck_assert(SDL_Init(SDL_INIT_VIDEO));

  window = SDL_CreateWindow("Window", 1800, 1200, 0);
  ck_assert_ptr_nonnull(window);
}

static void teardown(void) {
  SDL_DestroyWindow(window);
  SDL_Quit();
}

/**
 * @brief A window whose content scale was never set has the coordinates that SDL gives it, as does no window at all.
 */
START_TEST(contentScaleDefaultsToOne) {

  ck_assert_float_eq(1.f, MVC_ContentScale(window));
  ck_assert_float_eq(1.f, MVC_ContentScale(NULL));
  ck_assert_float_eq(SDL_GetWindowPixelDensity(window), MVC_PixelDensity(window));

  const SDL_Size size = MVC_WindowSize(window);
  ck_assert_int_eq(1800, size.w);
  ck_assert_int_eq(1200, size.h);

} END_TEST

/**
 * @brief At a content scale of 1.5, a window is two thirds as many points across, each of half as many pixels again.
 */
START_TEST(contentScaleTakesPointsToTheWindow) {

  MVC_SetContentScale(window, 1.5f);
  ck_assert_float_eq(1.5f, MVC_ContentScale(window));

  const SDL_Size size = MVC_WindowSize(window);
  ck_assert_int_eq(1200, size.w);
  ck_assert_int_eq(800, size.h);

  const float density = SDL_GetWindowPixelDensity(window);
  ck_assert_float_eq_tol(1.5f * density, MVC_PixelDensity(window), .001f);

  // the whole of the window, in points, is the whole of it in pixels
  const SDL_Rect points = MakeRect(0, 0, size.w, size.h);
  const SDL_Rect all = MVC_TransformToWindow(window, &points);
  ck_assert_int_eq((int) (1800 * density), all.w);
  ck_assert_int_eq((int) (1200 * density), all.h);

} END_TEST

int main(int argc, char **argv) {

  TCase *tcase = tcase_create("Window");
  tcase_add_checked_fixture(tcase, setup, teardown);
  tcase_add_test(tcase, contentScaleDefaultsToOne);
  tcase_add_test(tcase, contentScaleTakesPointsToTheWindow);

  Suite *suite = suite_create("Window");
  suite_add_tcase(suite, tcase);

  SRunner *runner = srunner_create(suite);

  srunner_run_all(runner, CK_VERBOSE);
  int failed = srunner_ntests_failed(runner);

  srunner_free(runner);

  return failed;
}
