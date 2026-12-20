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

#include <ObjectivelyMVC/Control.h>
#include <ObjectivelyMVC/Option.h>
#include <ObjectivelyMVC/StackView.h>

/**
 * @file
 * @brief ButtonSelects are Controls that show every one of their Options as a button in a row, one
 * of which is selected.
 */

typedef struct ButtonSelectDelegate ButtonSelectDelegate;

typedef struct ButtonSelect ButtonSelect;
typedef struct ButtonSelectInterface ButtonSelectInterface;

/**
 * @brief The ButtonSelect delegate protocol.
 */
struct ButtonSelectDelegate {

  /**
   * @brief The delegate self-reference.
   */
  ident self;

  /**
   * @brief Called when the user selects an Option.
   * @param buttonSelect The ButtonSelect.
   * @param option The selected Option.
   */
  void (*didSelectOption)(ButtonSelect *buttonSelect, Option *option);
};

/**
 * @brief The ButtonSelect type.
 * @details A ButtonSelect chooses one of a few fixed Options, as a Select does, but shows them all
 * at once, side by side, so that each is a click away and the choices are seen without opening a
 * menu. Suited to two to five short Options, or to a few levels (Off, Low, Medium, High); a long or
 * changing list belongs in a Select. Its Options are styled as `ButtonSelect > StackView > Option`,
 * and the selected one as `Option:selected`.
 * @extends Control
 */
struct ButtonSelect {

  /**
   * @brief The superclass.
   */
  Control control;

  /**
   * @brief The interface type.
   * @protected
   */
  ButtonSelectInterface *interface[0];

  /**
   * @brief The ButtonSelectDelegate.
   */
  ButtonSelectDelegate delegate;

  /**
   * @brief The Options.
   */
  Array *options;

  /**
   * @brief The StackView that lays the Options out in a row.
   */
  StackView *stackView;
};

/**
 * @brief The ButtonSelect interface.
 */
struct ButtonSelectInterface {

  /**
   * @brief The superclass interface.
   */
  ControlInterface controlInterface;

  /**
   * @fn void ButtonSelect::addOption(ButtonSelect *self, const char *title, ident value)
   * @brief Adds an Option with the given title and value, after the others.
   * @param self The ButtonSelect.
   * @param title The title.
   * @param value The value.
   * @memberof ButtonSelect
   */
  void (*addOption)(ButtonSelect *self, const char *title, ident value);

  /**
   * @fn ButtonSelect *ButtonSelect::initWithFrame(ButtonSelect *self, const SDL_Rect *frame)
   * @brief Initializes this ButtonSelect with the specified frame.
   * @param self The ButtonSelect.
   * @param frame The frame.
   * @return The initialized ButtonSelect, or `NULL` on error.
   * @memberof ButtonSelect
   */
  ButtonSelect *(*initWithFrame)(ButtonSelect *self, const SDL_Rect *frame);

  /**
   * @fn Option *ButtonSelect::optionWithValue(const ButtonSelect *self, ident value)
   * @param self The ButtonSelect.
   * @param value The value.
   * @return The first Option with the given value, or `NULL`.
   * @memberof ButtonSelect
   */
  Option *(*optionWithValue)(const ButtonSelect *self, ident value);

  /**
   * @fn void ButtonSelect::removeAllOptions(ButtonSelect *self)
   * @brief Removes every Option.
   * @param self The ButtonSelect.
   * @memberof ButtonSelect
   */
  void (*removeAllOptions)(ButtonSelect *self);

  /**
   * @fn void ButtonSelect::selectOption(ButtonSelect *self, Option *option)
   * @brief Selects the given Option, and deselects the others. `NULL` deselects them all.
   * @param self The ButtonSelect.
   * @param option The Option.
   * @remarks This does not call the delegate, which hears only of the user's selections.
   * @memberof ButtonSelect
   */
  void (*selectOption)(ButtonSelect *self, Option *option);

  /**
   * @fn void ButtonSelect::selectOptionWithValue(ButtonSelect *self, ident value)
   * @brief Selects the first Option with the given value.
   * @param self The ButtonSelect.
   * @param value The value.
   * @memberof ButtonSelect
   */
  void (*selectOptionWithValue)(ButtonSelect *self, ident value);

  /**
   * @fn Option *ButtonSelect::selectedOption(const ButtonSelect *self)
   * @param self The ButtonSelect.
   * @return The selected Option, or `NULL`.
   * @memberof ButtonSelect
   */
  Option *(*selectedOption)(const ButtonSelect *self);
};

/**
 * @fn Class *ButtonSelect::_ButtonSelect(void)
 * @brief The ButtonSelect archetype.
 * @return The ButtonSelect Class.
 * @memberof ButtonSelect
 */
OBJECTIVELYMVC_EXPORT Class *_ButtonSelect(void);
