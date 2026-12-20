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

#include "ToggleSwitch.h"

#define _Class _ToggleSwitch

#pragma mark - Object

/**
 * @see Object::dealloc(Object *)
 */
static void dealloc(Object *self) {

  ToggleSwitch *this = (ToggleSwitch *) self;

  release(this->knob);

  super(Object, self, dealloc);
}

#pragma mark - View

/**
 * @see View::init(View *)
 */
static View *init(View *self) {
  return (View *) $((ToggleSwitch *) self, initWithFrame, NULL);
}

#pragma mark - ToggleSwitch

/**
 * @fn ToggleSwitch *ToggleSwitch::initWithFrame(ToggleSwitch *self, const SDL_Rect *frame)
 * @memberof ToggleSwitch
 */
static ToggleSwitch *initWithFrame(ToggleSwitch *self, const SDL_Rect *frame) {

  self = (ToggleSwitch *) super(Checkbox, self, initWithFrame, frame);
  if (self) {

    self->knob = $(alloc(View), initWithFrame, NULL);
    assert(self->knob);

    $(self->knob, addClassName, "knob");

    $((View *) self->checkbox.check, removeFromSuperview);
    $((View *) self->checkbox.box, addSubview, self->knob);
  }

  return self;
}

#pragma mark - Class lifecycle

/**
 * @see Class::initialize(Class *)
 */
static void initialize(Class *clazz) {

  ((ObjectInterface *) clazz->interface)->dealloc = dealloc;

  ((ViewInterface *) clazz->interface)->init = init;

  ((ToggleSwitchInterface *) clazz->interface)->initWithFrame = initWithFrame;
}

/**
 * @fn Class *ToggleSwitch::_ToggleSwitch(void)
 * @memberof ToggleSwitch
 */
Class *_ToggleSwitch(void) {
  static Class *clazz;
  static Once once;

  do_once(&once, {
    clazz = _initialize(&(const ClassDef) {
      .name = "ToggleSwitch",
      .superclass = _Checkbox(),
      .instanceSize = sizeof(ToggleSwitch),
      .interfaceSize = sizeof(ToggleSwitchInterface),
      .initialize = initialize,
    });
  });

  return clazz;
}

#undef _Class
