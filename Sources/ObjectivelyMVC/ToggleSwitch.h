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

#include <ObjectivelyMVC/Checkbox.h>

/**
 * @file
 * @brief ToggleSwitches are Checkboxes drawn as a switch: a track and a knob that slides to its
 * end while the switch is on.
 */

typedef struct ToggleSwitch ToggleSwitch;
typedef struct ToggleSwitchInterface ToggleSwitchInterface;

/**
 * @brief The ToggleSwitch type.
 * @details A ToggleSwitch is a Checkbox in every respect but its look: it toggles on a click, Space
 * or Return, it is on while it is selected (`ControlStateSelected`), and it tells its
 * CheckboxDelegate. Its box is the track, styled as `ToggleSwitch > Control`, and its knob a View
 * of class `knob` within it, which the stylesheet aligns left while off and right while on. It
 * does not show the Checkbox's check.
 * @extends Checkbox
 */
struct ToggleSwitch {

  /**
   * @brief The superclass.
   */
  Checkbox checkbox;

  /**
   * @brief The interface type.
   * @protected
   */
  ToggleSwitchInterface *interface[0];

  /**
   * @brief The knob, within the box.
   */
  View *knob;
};

/**
 * @brief The ToggleSwitch interface.
 */
struct ToggleSwitchInterface {

  /**
   * @brief The superclass interface.
   */
  CheckboxInterface checkboxInterface;

  /**
   * @fn ToggleSwitch *ToggleSwitch::initWithFrame(ToggleSwitch *self, const SDL_Rect *frame)
   * @brief Initializes this ToggleSwitch with the specified frame.
   * @param self The ToggleSwitch.
   * @param frame The frame.
   * @return The initialized ToggleSwitch, or `NULL` on error.
   * @memberof ToggleSwitch
   */
  ToggleSwitch *(*initWithFrame)(ToggleSwitch *self, const SDL_Rect *frame);
};

/**
 * @fn Class *ToggleSwitch::_ToggleSwitch(void)
 * @brief The ToggleSwitch archetype.
 * @return The ToggleSwitch Class.
 * @memberof ToggleSwitch
 */
OBJECTIVELYMVC_EXPORT Class *_ToggleSwitch(void);
