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

#pragma once

#include <ObjectivelyMVC/Types.h>

/**
 * @brief Sets the content scale of the window: how many of its own coordinates each point of its Views spans.
 * @details A desktop's scale is already in a window's coordinates on macOS and Wayland, which are points, and the
 *   pixel density takes them to pixels. On Windows and X11 they are pixels, whatever scale the user has chosen, so
 *   Views that are to honor it need it here. The default is 1.
 * @param window The window.
 * @param scale The content scale, which MUST be greater than 0.
 * @remarks Views resolve fonts and images by the scale. If it changes while they are shown, the WindowController
 *   MUST then respond to `SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED`, which has them resolve them again.
 */
OBJECTIVELYMVC_EXPORT void MVC_SetContentScale(SDL_Window *window, float scale);

/**
 * @param window The window, or `NULL`.
 * @return The content scale of the window, or 1 if none was set.
 */
OBJECTIVELYMVC_EXPORT float MVC_ContentScale(SDL_Window *window);

/**
 * @param window The window.
 * @return The pixels that a point of the window's Views spans, by its content scale and its own pixel density.
 */
OBJECTIVELYMVC_EXPORT float MVC_PixelDensity(SDL_Window *window);

/**
 * @param window The window.
 * @return The size of the window, in points of its Views.
 */
OBJECTIVELYMVC_EXPORT SDL_Size MVC_WindowSize(SDL_Window *window);

/**
 * @param window The window.
 * @return The position of the mouse in the window, in points of its Views.
 */
OBJECTIVELYMVC_EXPORT SDL_Point MVC_MousePosition(SDL_Window *window);

/**
 * @brief Transforms the specified rectangle to normalized device coordinates in `window`.
 * @param window The window.
 * @param rect A rectangle defined in object space.
 * @return The transformed rectangle.
 */
OBJECTIVELYMVC_EXPORT SDL_Rect MVC_TransformToWindow(SDL_Window *window, const SDL_Rect *rect);
