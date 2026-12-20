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
#include <string.h>

#include "ButtonSelect.h"

#define _Class _ButtonSelect

#pragma mark - Object

/**
 * @see Object::dealloc(Object *)
 */
static void dealloc(Object *self) {

  ButtonSelect *this = (ButtonSelect *) self;

  memset(&this->delegate, 0, sizeof(this->delegate));

  release(this->options);
  release(this->stackView);

  super(Object, self, dealloc);
}

#pragma mark - View

/**
 * @see View::init(View *)
 */
static View *init(View *self) {
  return (View *) $((ButtonSelect *) self, initWithFrame, NULL);
}

#pragma mark - Control

/**
 * @brief The Option that the last mouse press fell on, which a release on it selects. There is one
 * pointer, so one press at a time; it is only ever compared, never dereferenced.
 */
static const Option *pressed;

/**
 * @brief Selects the Option as the user chose it, and tells the delegate and the View's observers.
 */
static void choose(ButtonSelect *self, Option *option) {

  if (option == NULL || option->isSelected) {
    return;
  }

  $(self, selectOption, option);

  if (self->delegate.didSelectOption) {
    self->delegate.didSelectOption(self, option);
  }

  $((View *) self, emitViewEvent, ViewEventChange, NULL);
}

/**
 * @return The Option that received the event, or `NULL`.
 */
static Option *optionForEvent(const ButtonSelect *self, const SDL_Event *event) {

  const Array *options = self->options;
  for (size_t i = 0; i < options->count; i++) {

    Option *option = $(options, objectAtIndex, i);
    if ($((View *) option, didReceiveEvent, event)) {
      return option;
    }
  }

  return NULL;
}

/**
 * @see Control::captureEvent(Control *, const SDL_Event *)
 */
static bool captureEvent(Control *self, const SDL_Event *event) {

  ButtonSelect *this = (ButtonSelect *) self;

  switch (event->type) {
    case SDL_EVENT_MOUSE_BUTTON_DOWN: {
      const Option *option = optionForEvent(this, event);
      if (option) {
        pressed = option;
        return true;
      }
      pressed = NULL;
    }
      break;

    case SDL_EVENT_MOUSE_BUTTON_UP: {
      Option *option = optionForEvent(this, event);
      const bool wasPressed = option && option == pressed;
      pressed = NULL;

      // a release selects only the Option that its press fell on
      if (wasPressed) {
        choose(this, option);
        return true;
      }
    }
      break;

    case SDL_EVENT_KEY_DOWN:
      switch (event->key.key) {
        case SDLK_LEFT:
        case SDLK_RIGHT: {
          const Array *options = this->options;
          if (options->count == 0) {
            break;
          }

          const Option *selected = $(this, selectedOption);
          ssize_t index = selected ? $(options, indexOfObject, (ident) selected) : -1;

          if (event->key.key == SDLK_LEFT) {
            index = index > 0 ? index - 1 : 0;
          } else {
            index = min(index + 1, (ssize_t) options->count - 1);
          }

          choose(this, $(options, objectAtIndex, index));
          return true;
        }
      }
      break;
  }

  return super(Control, self, captureEvent, event);
}

#pragma mark - ButtonSelect

/**
 * @fn void ButtonSelect::addOption(ButtonSelect *self, const char *title, ident value)
 * @memberof ButtonSelect
 */
static void addOption(ButtonSelect *self, const char *title, ident value) {

  Option *option = $(alloc(Option), initWithTitle, title, value);
  assert(option);

  $(self->options, addObject, option);
  $((View *) self->stackView, addSubview, (View *) option);

  release(option);
}

/**
 * @fn ButtonSelect *ButtonSelect::initWithFrame(ButtonSelect *self, const SDL_Rect *frame)
 * @memberof ButtonSelect
 */
static ButtonSelect *initWithFrame(ButtonSelect *self, const SDL_Rect *frame) {

  self = (ButtonSelect *) super(Control, self, initWithFrame, frame);
  if (self) {

    self->options = $$(Array, arrayWithCapacity, 8);
    assert(self->options);

    self->stackView = $(alloc(StackView), initWithFrame, NULL);
    assert(self->stackView);

    $((View *) self, addSubview, (View *) self->stackView);
  }

  return self;
}

/**
 * @fn Option *ButtonSelect::optionWithValue(const ButtonSelect *self, ident value)
 * @memberof ButtonSelect
 */
static Option *optionWithValue(const ButtonSelect *self, ident value) {

  const Array *options = self->options;
  for (size_t i = 0; i < options->count; i++) {

    Option *option = $(options, objectAtIndex, i);
    if (option->value == value) {
      return option;
    }
  }

  return NULL;
}

/**
 * @fn void ButtonSelect::removeAllOptions(ButtonSelect *self)
 * @memberof ButtonSelect
 */
static void removeAllOptions(ButtonSelect *self) {

  $((View *) self->stackView, removeAllSubviews);
  $(self->options, removeAllObjects);
}

/**
 * @fn void ButtonSelect::selectOption(ButtonSelect *self, Option *option)
 * @memberof ButtonSelect
 */
static void selectOption(ButtonSelect *self, Option *option) {

  const Array *options = self->options;
  for (size_t i = 0; i < options->count; i++) {

    Option *that = $(options, objectAtIndex, i);
    $(that, setSelected, that == option);
  }
}

/**
 * @fn void ButtonSelect::selectOptionWithValue(ButtonSelect *self, ident value)
 * @memberof ButtonSelect
 */
static void selectOptionWithValue(ButtonSelect *self, ident value) {

  Option *option = $(self, optionWithValue, value);

  $(self, selectOption, option);
}

/**
 * @fn Option *ButtonSelect::selectedOption(const ButtonSelect *self)
 * @memberof ButtonSelect
 */
static Option *selectedOption(const ButtonSelect *self) {

  const Array *options = self->options;
  for (size_t i = 0; i < options->count; i++) {

    Option *option = $(options, objectAtIndex, i);
    if (option->isSelected) {
      return option;
    }
  }

  return NULL;
}

#pragma mark - Class lifecycle

/**
 * @see Class::initialize(Class *)
 */
static void initialize(Class *clazz) {

  ((ObjectInterface *) clazz->interface)->dealloc = dealloc;

  ((ViewInterface *) clazz->interface)->init = init;

  ((ControlInterface *) clazz->interface)->captureEvent = captureEvent;

  ((ButtonSelectInterface *) clazz->interface)->addOption = addOption;
  ((ButtonSelectInterface *) clazz->interface)->initWithFrame = initWithFrame;
  ((ButtonSelectInterface *) clazz->interface)->optionWithValue = optionWithValue;
  ((ButtonSelectInterface *) clazz->interface)->removeAllOptions = removeAllOptions;
  ((ButtonSelectInterface *) clazz->interface)->selectOption = selectOption;
  ((ButtonSelectInterface *) clazz->interface)->selectOptionWithValue = selectOptionWithValue;
  ((ButtonSelectInterface *) clazz->interface)->selectedOption = selectedOption;
}

/**
 * @fn Class *ButtonSelect::_ButtonSelect(void)
 * @memberof ButtonSelect
 */
Class *_ButtonSelect(void) {
  static Class *clazz;
  static Once once;

  do_once(&once, {
    clazz = _initialize(&(const ClassDef) {
      .name = "ButtonSelect",
      .superclass = _Control(),
      .instanceSize = sizeof(ButtonSelect),
      .interfaceSize = sizeof(ButtonSelectInterface),
      .initialize = initialize,
    });
  });

  return clazz;
}

#undef _Class
