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

#include <check.h>

#include "ObjectivelyMVC.h"

typedef struct {
  Control control;
  int events, changes;
  bool consume, releaseOnEvent;
} EventControl;

static int eventControlDeallocations;

static Class *_EventControl(void);
#define _Class _EventControl

static bool EventControl_captureEvent(Control *self, const SDL_Event *event) {
  EventControl *this = (EventControl *) self;
  this->events++;
  if (this->consume) {
    this->control.state ^= ControlStateHighlighted;
    if (this->releaseOnEvent) {
      release(self);
    }
    return true;
  }
  return super(Control, self, captureEvent, event);
}

static void EventControl_stateDidChange(Control *self) {
  ((EventControl *) self)->changes++;
}

static void EventControl_dealloc(Object *self) {
  eventControlDeallocations++;
  super(Object, self, dealloc);
}

static void EventControl_initialize(Class *clazz) {
  ((ObjectInterface *) clazz->interface)->dealloc = EventControl_dealloc;
  ((ControlInterface *) clazz->interface)->captureEvent = EventControl_captureEvent;
  ((ControlInterface *) clazz->interface)->stateDidChange = EventControl_stateDidChange;
}

static Class *_EventControl(void) {
  static Class *clazz;
  static Once once;
  do_once(&once, {
    clazz = _initialize(&(const ClassDef) {
      .name = "EventControl",
      .superclass = _Control(),
      .instanceSize = sizeof(EventControl),
      .interfaceSize = sizeof(ControlInterface),
      .initialize = EventControl_initialize,
    });
  });
  return clazz;
}

static EventControl *eventControl(void) {
  return (EventControl *) $((Control *) alloc(EventControl), initWithFrame, NULL);
}

#undef _Class

START_TEST(eventConsumptionBubblesAndStops) {
  const SDL_Event event = { .key = { .type = SDL_EVENT_KEY_DOWN, .key = SDLK_RETURN } };
  View *leaf = $(alloc(View), initWithFrame, NULL);
  EventControl *parent = eventControl();
  EventControl *next = eventControl();
  parent->consume = next->consume = true;
  $((View *) parent, addSubview, leaf);
  leaf->nextResponder = (View *) next;

  ck_assert($(leaf, respondToEvent, &event));
  ck_assert_int_eq(1, next->events);
  ck_assert_int_eq(1, next->changes);
  ck_assert_int_eq(0, parent->events);

  leaf->nextResponder = NULL;
  ck_assert($(leaf, respondToEvent, &event));
  ck_assert_int_eq(1, parent->events);

  parent->consume = false;
  ck_assert(!$(leaf, respondToEvent, &event));

  release(leaf);
  release(parent);
  release(next);
} END_TEST

START_TEST(disabledControlSkipsInteractionAndBubbles) {
  const SDL_Event event = { .key = { .type = SDL_EVENT_KEY_DOWN, .key = SDLK_RETURN } };
  EventControl *child = eventControl();
  EventControl *parent = eventControl();
  child->consume = parent->consume = true;
  child->control.state = ControlStateDisabled;
  $((View *) parent, addSubview, (View *) child);

  ck_assert($((View *) child, respondToEvent, &event));
  ck_assert_int_eq(0, child->events);
  ck_assert_int_eq(0, child->changes);
  ck_assert_int_eq(ControlStateDisabled, child->control.state);
  ck_assert_int_eq(1, parent->events);

  release(child);
  release(parent);
} END_TEST

START_TEST(eventCallbackMayReleaseControl) {
  const SDL_Event event = { .key = { .type = SDL_EVENT_KEY_DOWN, .key = SDLK_RETURN } };
  EventControl *control = eventControl();
  control->consume = control->releaseOnEvent = true;
  eventControlDeallocations = 0;

  ck_assert($((View *) control, respondToEvent, &event));
  ck_assert_int_eq(1, eventControlDeallocations);
} END_TEST

START_TEST(draggedPanelKeepsPositionAcrossStyleChanges) {
  Panel *panel = (Panel *) $$(View, viewWithCharacters,
    "{ \"class\": \"Panel\", \"style\": { \"left\": 50, \"top\": 60 } }", NULL);
  Theme *theme = $(alloc(Theme), init);
  View *view = (View *) panel;
  $(view, applyThemeIfNeeded, theme);

  const SDL_Event drag = { .motion = {
    .type = SDL_EVENT_MOUSE_MOTION, .state = SDL_BUTTON_LMASK, .xrel = 7, .yrel = 9
  } };
  ck_assert($(view, respondToEvent, &drag));
  ck_assert_int_eq(57, view->frame.x);
  ck_assert_int_eq(69, view->frame.y);
  $(view, applyThemeIfNeeded, theme);
  ck_assert_int_eq(57, view->frame.x);
  ck_assert_int_eq(69, view->frame.y);

  const SDL_Event stop = { .motion = { .type = SDL_EVENT_MOUSE_MOTION } };
  $(view, respondToEvent, &stop);
  $(view, invalidateStyle);
  $(view, applyThemeIfNeeded, theme);
  ck_assert_int_eq(57, view->frame.x);
  ck_assert_int_eq(69, view->frame.y);

  release(panel);
  release(theme);
} END_TEST

START_TEST(draggedPanelLeavesItsInitialAlignment) {
  Theme *theme = $(alloc(Theme), init);
  View *root = $$(View, viewWithCharacters,
    "{ \"style\": { \"width\": 800, \"height\": 600 }, \"subviews\": ["
    "{ \"class\": \"Panel\", \"identifier\": \"panel\","
    "\"style\": { \"alignment\": \"middle-center\" } }] }", NULL);
  View *panel = $(root, descendantWithIdentifier, "panel");
  $(root, applyThemeIfNeeded, theme);
  $(root, layoutIfNeeded);
  const SDL_Point origin = { panel->frame.x, panel->frame.y };

  const SDL_Event drag = { .motion = {
    .type = SDL_EVENT_MOUSE_MOTION, .state = SDL_BUTTON_LMASK, .xrel = 7, .yrel = 9
  } };
  ck_assert($(panel, respondToEvent, &drag));
  $(root, applyThemeIfNeeded, theme);
  $(root, layoutIfNeeded);
  ck_assert_int_eq(origin.x + 7, panel->frame.x);
  ck_assert_int_eq(origin.y + 9, panel->frame.y);

  release(root);
  release(theme);
} END_TEST

START_TEST(draggingPanelDoesNotRestyleItsContents) {
  Theme *theme = $(alloc(Theme), init);
  Panel *panel = (Panel *) $$(View, viewWithCharacters,
    "{ \"class\": \"Panel\", \"style\": { \"left\": 50, \"top\": 60 } }", NULL);
  View *view = (View *) panel;
  $(view, applyThemeIfNeeded, theme);

  const SDL_Event drag = { .motion = {
    .type = SDL_EVENT_MOUSE_MOTION, .state = SDL_BUTTON_LMASK, .xrel = 7, .yrel = 9
  } };
  ck_assert($(view, respondToEvent, &drag));
  View *contents = (View *) panel->contentView;
  ck_assert(panel->isDragging);
  ck_assert(view->needsApplyStyle);
  ck_assert(view->needsApplyTheme);
  ck_assert(!contents->needsApplyStyle);
  ck_assert(!contents->needsApplyTheme);
  $(view, applyThemeIfNeeded, theme);

  ck_assert($(view, respondToEvent, &drag));
  ck_assert(view->needsApplyStyle);
  ck_assert(view->needsApplyTheme);
  ck_assert(!contents->needsApplyStyle);
  ck_assert(!contents->needsApplyTheme);
  $(view, applyThemeIfNeeded, theme);
  ck_assert_int_eq(64, view->frame.x);
  ck_assert_int_eq(78, view->frame.y);

  const SDL_Event stop = { .motion = { .type = SDL_EVENT_MOUSE_MOTION } };
  $(view, respondToEvent, &stop);
  ck_assert(!panel->isDragging);
  ck_assert(!view->needsApplyStyle);
  ck_assert(!view->needsApplyTheme);
  ck_assert(!contents->needsApplyStyle);
  ck_assert(!contents->needsApplyTheme);

  $(view, invalidateStyle);
  ck_assert(contents->needsApplyStyle);
  ck_assert(contents->needsApplyTheme);

  release(panel);
  release(theme);
} END_TEST

START_TEST(panelResizesAndReleasesItsGesture) {
  Panel *panel = $(alloc(Panel), initWithFrame, &(SDL_Rect) { 0, 0, 100, 80 });
  View *view = (View *) panel;
  Theme *theme = $(alloc(Theme), init);
  $(view, applyThemeIfNeeded, theme);
  $(view, layoutIfNeeded);
  const SDL_Rect handle = $((View *) panel->resizeHandle, renderFrame);
  const SDL_Event down = { .button = {
    .type = SDL_EVENT_MOUSE_BUTTON_DOWN, .button = SDL_BUTTON_LEFT,
    .x = handle.x + 1, .y = handle.y + 1
  } };
  ck_assert($(view, respondToEvent, &down));
  ck_assert(panel->isResizing);
  const SDL_Size before = $(view, size);
  const SDL_Event drag = { .motion = {
    .type = SDL_EVENT_MOUSE_MOTION, .state = SDL_BUTTON_LMASK, .xrel = 7, .yrel = 9
  } };
  ck_assert($(view, respondToEvent, &drag));
  ck_assert_int_eq(before.w + 7, view->frame.w);
  ck_assert_int_eq(before.h + 9, view->frame.h);
  ck_assert(!panel->isDragging);

  const SDL_Event up = { .button = {
    .type = SDL_EVENT_MOUSE_BUTTON_UP, .button = SDL_BUTTON_LEFT
  } };
  ck_assert($(view, respondToEvent, &up));
  ck_assert(!panel->isResizing);
  ck_assert(!panel->isDragging);

  const SDL_Event key = { .key = { .type = SDL_EVENT_KEY_DOWN, .key = SDLK_RETURN } };
  ck_assert(!$(view, respondToEvent, &key));
  release(panel);
  release(theme);
} END_TEST

static int buttonClicks;

static void buttonDidClick(Button *button) {
  buttonClicks++;
}

START_TEST(buttonClicksOnlyOnItsOwnPress) {
  Theme *theme = $(alloc(Theme), init);
  View *root = $$(View, viewWithCharacters,
    "{ \"style\": { \"width\": 800, \"height\": 600 }, \"subviews\": ["
    "{ \"class\": \"Button\", \"identifier\": \"button\" }] }", NULL);
  Button *button = (Button *) $(root, descendantWithIdentifier, "button");
  button->delegate.didClick = buttonDidClick;
  $(root, applyThemeIfNeeded, theme);
  $(root, layoutIfNeeded);

  const SDL_Rect frame = $((View *) button, renderFrame);
  const int x = frame.x + frame.w / 2, y = frame.y + frame.h / 2;

  const SDL_Event down = { .button = {
    .type = SDL_EVENT_MOUSE_BUTTON_DOWN, .button = SDL_BUTTON_LEFT, .clicks = 1, .x = x, .y = y
  } };
  const SDL_Event up = { .button = {
    .type = SDL_EVENT_MOUSE_BUTTON_UP, .button = SDL_BUTTON_LEFT, .clicks = 1, .x = x, .y = y
  } };
  const SDL_Event downElsewhere = { .button = {
    .type = SDL_EVENT_MOUSE_BUTTON_DOWN, .button = SDL_BUTTON_LEFT, .clicks = 1,
    .x = frame.x + frame.w + 50, .y = frame.y + frame.h + 50
  } };

  buttonClicks = 0;

  // a press and a release on the button click it, though the release resigns the key responder,
  // which clears the highlight that the press set
  $((View *) button, respondToEvent, &down);
  $((View *) button, respondToEvent, &up);
  ck_assert_int_eq(1, buttonClicks);

  // a bare release, whose press fell on no view, does not
  $((View *) button, respondToEvent, &up);
  ck_assert_int_eq(1, buttonClicks);

  // nor does a release whose press fell beside the button
  $((View *) button, respondToEvent, &downElsewhere);
  $((View *) button, respondToEvent, &up);
  ck_assert_int_eq(1, buttonClicks);

  release(root);
  release(theme);
} END_TEST

START_TEST(selectMenuKeepsAnchorAcrossThemeAndLayout) {
  Theme *theme = $(alloc(Theme), init);
  View *root = $$(View, viewWithCharacters,
    "{ \"style\": { \"width\": 800, \"height\": 600 }, \"subviews\": ["
    "{ \"class\": \"Panel\", \"identifier\": \"panel\","
    "\"style\": { \"left\": 50, \"top\": 60 }, \"contentView\": {"
    "\"subviews\": [{ \"class\": \"Select\", \"identifier\": \"select\" }] } }] }", NULL);
  Select *select = (Select *) $(root, descendantWithIdentifier, "select");
  View *panel = $(root, descendantWithIdentifier, "panel");
  $(select, addOption, "One", NULL);
  $(select, addOption, "Two", NULL);
  $(root, applyThemeIfNeeded, theme);
  $(root, layoutIfNeeded);
  const SDL_Event drag = { .motion = {
    .type = SDL_EVENT_MOUSE_MOTION, .state = SDL_BUTTON_LMASK, .xrel = 7, .yrel = 9
  } };
  ck_assert($(panel, respondToEvent, &drag));
  const SDL_Event stop = { .motion = { .type = SDL_EVENT_MOUSE_MOTION } };
  $(panel, respondToEvent, &stop);
  $(root, applyThemeIfNeeded, theme);
  $(root, layoutIfNeeded);
  const SDL_Rect frame = $((View *) select, renderFrame);
  const int x = frame.x + select->control.view.padding.left;
  const int y = frame.y + select->control.view.padding.top;

  // a bare release no longer opens a Select, and a press needs a window, which this test has not
  const SDL_Event up = { .button = {
    .type = SDL_EVENT_MOUSE_BUTTON_UP, .button = SDL_BUTTON_LEFT, .x = x + 1, .y = y + 1
  } };
  $((View *) select, respondToEvent, &up);
  ck_assert(!$((Control *) select, isHighlighted));
  const SDL_Event open = { .key = { .type = SDL_EVENT_KEY_DOWN, .key = SDLK_RETURN } };
  ck_assert($((View *) select, respondToEvent, &open));
  $(root, applyThemeIfNeeded, theme);
  $(root, layoutIfNeeded);
  View *menu = (View *) select->stackView;
  ck_assert_ptr_eq(root, menu->superview);
  ck_assert_int_eq(x, menu->frame.x);
  ck_assert_int_eq(y, menu->frame.y);
  ck_assert_int_eq(57, panel->frame.x);
  ck_assert_int_eq(69, panel->frame.y);

  release(root);
  release(theme);
} END_TEST

/**
 * @brief Allocates a leaf View with a fixed, locked size (minSize == maxSize == size).
 */
static View *fixedView(int w, int h) {

  View *view = $(alloc(View), initWithFrame, NULL);

  const SDL_Size size = MakeSize(w, h);

  view->minSize = size;
  view->maxSize = size;

  view->frame.w = w;
  view->frame.h = h;

  return view;
}

START_TEST(fixedSizeLeavesInStackView) {

  StackView *stackView = $(alloc(StackView), initWithFrame, NULL);

  View *a = fixedView(40, 20);
  View *b = fixedView(60, 30);

  $((View *) stackView, addSubview, a);
  $((View *) stackView, addSubview, b);

  $((View *) stackView, layoutIfNeeded);

  ck_assert_int_eq(60, stackView->view.frame.w);
  ck_assert_int_eq(50, stackView->view.frame.h);

  ck_assert_int_eq(0, a->frame.y);
  ck_assert_int_eq(20, b->frame.y);

  release(stackView);

} END_TEST

START_TEST(nestedContainStackViews) {

  StackView *outer = $(alloc(StackView), initWithFrame, NULL);
  outer->axis = StackViewAxisVertical;

  StackView *inner = $(alloc(StackView), initWithFrame, NULL);
  inner->axis = StackViewAxisHorizontal;

  View *innerA = fixedView(10, 15);
  View *innerB = fixedView(20, 25);

  $((View *) inner, addSubview, innerA);
  $((View *) inner, addSubview, innerB);

  View *sibling = fixedView(50, 5);

  $((View *) outer, addSubview, (View *) inner);
  $((View *) outer, addSubview, sibling);

  $((View *) outer, layoutIfNeeded);

  ck_assert_int_eq(30, inner->view.frame.w);
  ck_assert_int_eq(25, inner->view.frame.h);

  ck_assert_int_eq(50, outer->view.frame.w);
  ck_assert_int_eq(30, outer->view.frame.h);

  ck_assert_int_eq(0, inner->view.frame.y);
  ck_assert_int_eq(25, sibling->frame.y);

  release(outer);

} END_TEST

START_TEST(containStackViewWithFillChild) {

  StackView *stackView = $(alloc(StackView), initWithFrame, NULL);

  StackView *fillChild = $(alloc(StackView), initWithFrame, NULL);
  fillChild->view.autoresizingMask |= ViewAutoresizingWidth;

  View *grandchild = fixedView(35, 10);
  $((View *) fillChild, addSubview, grandchild);

  $((View *) stackView, addSubview, (View *) fillChild);

  $((View *) stackView, layoutIfNeeded);

  ck_assert_int_eq(35, stackView->view.frame.w);
  ck_assert_int_eq(35, fillChild->view.frame.w);

  const SDL_Rect frame = fillChild->view.frame;

  $((View *) stackView, setNeedsLayout);
  $((View *) stackView, layoutIfNeeded);

  ck_assert_int_eq(frame.w, fillChild->view.frame.w);
  ck_assert_int_eq(frame.h, fillChild->view.frame.h);
  ck_assert_int_eq(35, stackView->view.frame.w);

  release(stackView);

} END_TEST

START_TEST(containStackViewWithFillAndFixedSiblings) {

  StackView *stackView = $(alloc(StackView), initWithFrame, NULL);

  View *fixedSibling = fixedView(80, 20);

  View *fillSibling = fixedView(30, 10);
  fillSibling->autoresizingMask |= ViewAutoresizingWidth;
  fillSibling->maxSize.w = INT32_MAX;

  $((View *) stackView, addSubview, fixedSibling);
  $((View *) stackView, addSubview, fillSibling);

  $((View *) stackView, layoutIfNeeded);

  ck_assert_int_eq(80, stackView->view.frame.w);
  ck_assert_int_eq(80, fillSibling->frame.w);

  release(stackView);

} END_TEST

START_TEST(stackViewMeasuresFreshNotStale) {

  StackView *stackView = $(alloc(StackView), initWithFrame, NULL);

  View *child = fixedView(10, 10);
  $((View *) stackView, addSubview, child);

  const SDL_Size grown = MakeSize(90, 40);
  child->minSize = grown;
  child->maxSize = grown;
  child->frame.w = grown.w;
  child->frame.h = grown.h;

  $((View *) stackView, layoutIfNeeded);

  ck_assert_int_eq(90, stackView->view.frame.w);
  ck_assert_int_eq(40, stackView->view.frame.h);

  release(stackView);

} END_TEST

START_TEST(standaloneRelayoutDoesNotShrinkFillChild) {

  // Mirrors a selected TableRowView: a Contain|Width StackView (row) whose own intrinsic
  // content is much narrower than the width its Contain parent (table) already forced it to.

  StackView *stackView = $(alloc(StackView), initWithFrame, NULL);

  View *wideSibling = fixedView(200, 10);
  $((View *) stackView, addSubview, wideSibling);

  StackView *row = $(alloc(StackView), initWithFrame, NULL);
  row->view.autoresizingMask |= ViewAutoresizingWidth;

  View *cell = fixedView(50, 10);
  $((View *) row, addSubview, cell);

  $((View *) stackView, addSubview, (View *) row);

  $((View *) stackView, layoutIfNeeded);

  ck_assert_int_eq(200, stackView->view.frame.w);
  ck_assert_int_eq(200, row->view.frame.w);

  // Simulate a style rebind on the row alone (e.g. a `:selected` pseudo-class match), which
  // marks only the row -- not its superview -- needsLayout, per View::_bind's contract.
  $((View *) row, setNeedsLayout);
  $((View *) row, layoutIfNeeded);

  ck_assert_int_eq(200, row->view.frame.w);

  release(stackView);

} END_TEST

START_TEST(fillOnlyChildFillsContainBounds) {

  // Mirrors Slider's `bar`: a plain `fill` (Width|Height) leaf, not itself Contain/Fit, whose
  // parent is a Contain container with no other content to size from (a bare `fill` leaf has no
  // independent intrinsic size of its own, so the parent's floor comes entirely from minSize --
  // exactly how Slider's own width is floored via CSS `min-width`).

  View *outer = $(alloc(View), initWithFrame, NULL);
  outer->autoresizingMask = ViewAutoresizingContain;
  outer->minSize = MakeSize(100, 50);

  View *child = $(alloc(View), initWithFrame, NULL);
  child->autoresizingMask = ViewAutoresizingFill;

  $(outer, addSubview, child);

  $(outer, layoutIfNeeded);

  ck_assert_int_eq(100, outer->frame.w);
  ck_assert_int_eq(50, outer->frame.h);
  ck_assert_int_eq(100, child->frame.w);
  ck_assert_int_eq(50, child->frame.h);

  release(outer);

} END_TEST

START_TEST(minSizeFloorsContainBounds) {

  // Mirrors Slider itself: a styled `min-width` is the only thing giving a Contain view with no
  // sized content of its own (a bare `fill` leaf, contributing nothing) a real width.

  View *outer = $(alloc(View), initWithFrame, NULL);
  outer->autoresizingMask = ViewAutoresizingContain;

  Style *style = $(alloc(Style), initWithAttributes, NULL);
  $(style, addIntegerAttribute, "min-width", 140);
  $(style, addIntegerAttribute, "min-height", 24);

  $(outer, applyStyle, style);
  release(style);

  View *child = $(alloc(View), initWithFrame, NULL);
  child->autoresizingMask = ViewAutoresizingFill;

  $(outer, addSubview, child);

  $(outer, layoutIfNeeded);

  ck_assert_int_eq(140, outer->frame.w);
  ck_assert_int_eq(24, outer->frame.h);
  ck_assert_int_eq(140, child->frame.w);
  ck_assert_int_eq(24, child->frame.h);

  release(outer);

} END_TEST

START_TEST(setVisibilityMarksSuperviewNeedsLayout) {

  StackView *stackView = $(alloc(StackView), initWithFrame, NULL);
  stackView->view.autoresizingMask = ViewAutoresizingContain;

  View *a = fixedView(40, 20);
  View *b = fixedView(60, 30);

  $((View *) stackView, addSubview, a);
  $((View *) stackView, addSubview, b);

  $((View *) stackView, layoutIfNeeded);

  $(a, setVisibility, ViewVisibilityHidden);
  $((View *) stackView, layoutIfNeeded);

  ck_assert_int_eq(60, stackView->view.frame.w);
  ck_assert_int_eq(30, stackView->view.frame.h);
  ck_assert_int_eq(0, b->frame.y);

  release(stackView);

} END_TEST

START_TEST(alignedContainChildRecentersOnGrowth) {

  View *root = fixedView(400, 200);
  root->autoresizingMask = ViewAutoresizingFill;

  StackView *stackView = $(alloc(StackView), initWithFrame, NULL);
  stackView->axis = StackViewAxisHorizontal;
  stackView->view.alignment = ViewAlignmentBottomCenter;
  stackView->view.autoresizingMask = ViewAutoresizingContain;

  $(root, addSubview, (View *) stackView);
  $((View *) stackView, addSubview, fixedView(40, 20));
  $(root, layoutIfNeeded);

  ck_assert_int_eq(180, stackView->view.frame.x);

  // Growing the aligned child after the parent has laid out must re-center it
  $((View *) stackView, addSubview, fixedView(40, 20));
  $(root, layoutIfNeeded);

  ck_assert_int_eq(80, stackView->view.frame.w);
  ck_assert_int_eq(160, stackView->view.frame.x);
  ck_assert_int_eq(180, stackView->view.frame.y);

  release(stackView);
  release(root);

} END_TEST

START_TEST(pointerEventsPassThroughToSubviewsAndSiblings) {

  View *root = fixedView(400, 200);
  root->autoresizingMask = ViewAutoresizingFill;

  View *beneath = fixedView(400, 200);
  $(root, addSubview, beneath);

  View *overlay = fixedView(400, 200);
  View *button = fixedView(40, 20);
  $(overlay, addSubview, button);
  $(root, addSubview, overlay);

  $(root, layoutIfNeeded);

  ck_assert_ptr_eq(button, $(root, hitTest, &MakePoint(10, 10)));
  ck_assert_ptr_eq(overlay, $(root, hitTest, &MakePoint(300, 100)));

  overlay->pointerEvents = ViewPointerEventsNone;

  ck_assert_ptr_eq(button, $(root, hitTest, &MakePoint(10, 10)));
  ck_assert_ptr_eq(beneath, $(root, hitTest, &MakePoint(300, 100)));

  Style *style = $(alloc(Style), initWithRules, "View");
  $(style, addEnumAttribute, "pointer-events", ViewPointerEventsNames, ViewPointerEventsAuto);
  $(overlay, applyStyle, style);
  release(style);

  ck_assert_ptr_eq(overlay, $(root, hitTest, &MakePoint(300, 100)));

  release(button);
  release(overlay);
  release(beneath);
  release(root);

} END_TEST

/**
 * @brief Creates a View of the given size that a StackView may resize.
 */
static View *flexibleView(int w, int h) {

  View *view = $(alloc(View), initWithFrame, &MakeRect(0, 0, w, h));

  view->autoresizingMask = ViewAutoresizingNone;

  return view;
}

START_TEST(stretchChildTakesRemainingHeight) {

  StackView *stackView = $(alloc(StackView), initWithFrame, NULL);
  stackView->view.minSize = stackView->view.maxSize = MakeSize(100, 200);

  View *tabs = fixedView(100, 20);
  View *page = flexibleView(100, 30);
  page->stretch = true;

  $((View *) stackView, addSubview, tabs);
  $((View *) stackView, addSubview, page);

  $((View *) stackView, layoutIfNeeded);

  ck_assert_int_eq(200, stackView->view.frame.h);
  ck_assert_int_eq(20, tabs->frame.h);
  ck_assert_int_eq(20, page->frame.y);
  ck_assert_int_eq(180, page->frame.h);

  release(stackView);

} END_TEST

START_TEST(stretchChildrenShareRemainingWidth) {

  StackView *stackView = $(alloc(StackView), initWithFrame, NULL);
  stackView->view.minSize = stackView->view.maxSize = MakeSize(111, 10);
  stackView->axis = StackViewAxisHorizontal;

  View *a = fixedView(10, 10);
  View *b = flexibleView(0, 10);
  View *c = flexibleView(0, 10);
  b->stretch = c->stretch = true;

  $((View *) stackView, addSubview, a);
  $((View *) stackView, addSubview, b);
  $((View *) stackView, addSubview, c);

  $((View *) stackView, layoutIfNeeded);

  ck_assert_int_eq(10, a->frame.w);
  ck_assert_int_eq(50, b->frame.w);
  ck_assert_int_eq(10, b->frame.x);
  ck_assert_int_eq(51, c->frame.w);
  ck_assert_int_eq(60, c->frame.x);

  release(stackView);

} END_TEST

START_TEST(stretchChildAtMaxSizeLeavesRemainderToNext) {

  StackView *stackView = $(alloc(StackView), initWithFrame, NULL);
  stackView->view.minSize = stackView->view.maxSize = MakeSize(110, 10);
  stackView->axis = StackViewAxisHorizontal;

  View *a = fixedView(10, 10);
  View *b = flexibleView(0, 10);
  View *c = flexibleView(0, 10);
  b->stretch = c->stretch = true;
  b->maxSize.w = 30;

  $((View *) stackView, addSubview, a);
  $((View *) stackView, addSubview, b);
  $((View *) stackView, addSubview, c);

  $((View *) stackView, layoutIfNeeded);

  ck_assert_int_eq(30, b->frame.w);
  ck_assert_int_eq(10, b->frame.x);
  ck_assert_int_eq(70, c->frame.w);
  ck_assert_int_eq(40, c->frame.x);

  release(stackView);

} END_TEST

START_TEST(stretchIsIgnoredWithoutRemainingSpace) {

  StackView *stackView = $(alloc(StackView), initWithFrame, NULL);

  View *a = fixedView(40, 20);
  View *b = flexibleView(40, 30);
  b->stretch = true;

  $((View *) stackView, addSubview, a);
  $((View *) stackView, addSubview, b);

  $((View *) stackView, layoutIfNeeded);

  ck_assert_int_eq(50, stackView->view.frame.h);
  ck_assert_int_eq(30, b->frame.h);

  release(stackView);

} END_TEST

START_TEST(stretchContainChildKeepsStretchedSize) {

  StackView *stackView = $(alloc(StackView), initWithFrame, NULL);
  stackView->view.minSize = stackView->view.maxSize = MakeSize(100, 200);

  View *tabs = fixedView(100, 20);

  StackView *page = $(alloc(StackView), initWithFrame, NULL);
  page->view.stretch = true;
  $((View *) page, addSubview, fixedView(80, 40));

  $((View *) stackView, addSubview, tabs);
  $((View *) stackView, addSubview, (View *) page);

  $((View *) stackView, layoutIfNeeded);

  ck_assert_int_eq(180, page->view.frame.h);

  $((View *) page, setNeedsLayout);
  $((View *) stackView, layoutIfNeeded);

  ck_assert_int_eq(180, page->view.frame.h);

  release(stackView);

} END_TEST

START_TEST(styledVisibilityRelaysOutSuperview) {

  StackView *stackView = $(alloc(StackView), initWithFrame, NULL);

  View *a = fixedView(40, 20);
  View *b = fixedView(40, 30);
  b->visibility = ViewVisibilityHidden;

  $((View *) stackView, addSubview, a);
  $((View *) stackView, addSubview, b);

  $((View *) stackView, layoutIfNeeded);

  ck_assert_int_eq(20, stackView->view.frame.h);

  Style *style = $(alloc(Style), initWithAttributes, NULL);
  $(style, addEnumAttribute, "visibility", ViewVisibilityNames, ViewVisibilityVisible);
  $(b, applyStyle, style);
  release(style);

  $((View *) stackView, layoutIfNeeded);

  ck_assert_int_eq(50, stackView->view.frame.h);
  ck_assert_int_eq(20, b->frame.y);

  release(stackView);

} END_TEST

/**
 * @brief The items of collectionViewHitsTheItemLaidOutAtAPoint.
 */
static size_t collectionNumberOfItems(const CollectionView *collectionView) {
  return 8;
}

static CollectionItemView *collectionItemForObjectAtIndexPath(const CollectionView *collectionView,
                                                             const IndexPath *indexPath) {
  return $(alloc(CollectionItemView), initWithFrame, NULL);
}

START_TEST(collectionViewHitsTheItemLaidOutAtAPoint) {

  // four items of 222 and the three spacings of 8 between them fill 912 of 916, which a hit test
  // that counted each item with its spacing took for three columns, and so it gave a click on the
  // second row the item before the one clicked

  Theme *theme = $(alloc(Theme), init);
  View *root = $$(View, viewWithCharacters,
    "{ \"style\": { \"width\": 916, \"height\": 600 }, \"subviews\": ["
    "{ \"class\": \"CollectionView\", \"identifier\": \"collection\", \"style\": {"
    " \"autoresizing-mask\": \"fill\", \"padding\": [0, 0, 0, 0],"
    " \"item-size\": [222, 125], \"item-spacing\": [8, 8] } }] }", NULL);

  CollectionView *collectionView = (CollectionView *) $(root, descendantWithIdentifier, "collection");
  ck_assert_ptr_nonnull(collectionView);

  collectionView->dataSource.numberOfItems = collectionNumberOfItems;
  collectionView->delegate.itemForObjectAtIndexPath = collectionItemForObjectAtIndexPath;
  $(collectionView, reloadData);

  $(root, applyThemeIfNeeded, theme);
  $(root, layoutIfNeeded);

  const Array *items = (Array *) collectionView->items;
  ck_assert_int_eq(8, items->count);

  const View *first = $(items, objectAtIndex, 0);
  const View *fourth = $(items, objectAtIndex, 3);
  const View *fifth = $(items, objectAtIndex, 4);
  ck_assert_int_eq(first->frame.y, fourth->frame.y);
  ck_assert_int_eq(first->frame.x, fifth->frame.x);
  ck_assert_int_gt(fifth->frame.y, first->frame.y);

  for (size_t i = 0; i < items->count; i++) {

    const SDL_Rect frame = $((View *) $(items, objectAtIndex, i), renderFrame);
    const SDL_Point center = { frame.x + frame.w / 2, frame.y + frame.h / 2 };

    IndexPath *indexPath = $(collectionView, indexPathForItemAtPoint, &center);
    ck_assert_ptr_nonnull(indexPath);
    ck_assert_int_eq(i, $(indexPath, indexAtPosition, 0));
    release(indexPath);
  }

  // and a point between two items is on neither
  const SDL_Rect frame = $(first, renderFrame);
  const SDL_Point gap = { frame.x + frame.w + 4, frame.y + frame.h / 2 };
  ck_assert_ptr_null($(collectionView, indexPathForItemAtPoint, &gap));

  release(root);
  release(theme);

} END_TEST

/**
 * @brief An ImageView that covers its frame crops the overhang of its image equally from each side,
 * and keeps a region set from code as it is.
 */
START_TEST(imageViewCoverCropsTheOverhang) {

  SDL_Surface *surface = SDL_CreateSurface(200, 100, SDL_PIXELFORMAT_RGBA32);
  ck_assert_ptr_nonnull(surface);

  Image *image = $$(Image, imageWithSurface, surface);
  SDL_DestroySurface(surface);

  ImageView *view = $(alloc(ImageView), initWithImage, image);
  release(image);

  $((View *) view, resize, &MakeSize(100, 100));

  SDL_Rect region = $(view, imageRegion);
  ck_assert_int_eq(0, region.x);
  ck_assert_int_eq(0, region.y);
  ck_assert_int_eq(200, region.w);
  ck_assert_int_eq(100, region.h);

  Style *style = $(alloc(Style), initWithAttributes, NULL);
  $(style, addCharactersAttribute, "object-fit", "cover");
  $((View *) view, applyStyle, style);
  release(style);

  ck_assert_int_eq(ImageViewObjectFitCover, view->objectFit);

  region = $(view, imageRegion);
  ck_assert_int_eq(50, region.x);
  ck_assert_int_eq(0, region.y);
  ck_assert_int_eq(100, region.w);
  ck_assert_int_eq(100, region.h);

  $((View *) view, resize, &MakeSize(400, 100));

  region = $(view, imageRegion);
  ck_assert_int_eq(0, region.x);
  ck_assert_int_eq(25, region.y);
  ck_assert_int_eq(200, region.w);
  ck_assert_int_eq(50, region.h);

  view->region = MakeRect(10, 20, 30, 40);

  region = $(view, imageRegion);
  ck_assert_int_eq(10, region.x);
  ck_assert_int_eq(20, region.y);
  ck_assert_int_eq(30, region.w);
  ck_assert_int_eq(40, region.h);

  release(view);

} END_TEST

START_TEST(scrollViewContentViewFromJSON) {

  View *view = $$(View, viewWithCharacters,
                  "{ \"class\": \"ScrollView\", \"contentView\": { \"identifier\": \"content\" } }", NULL);
  ck_assert_ptr_nonnull(view);

  ScrollView *scrollView = (ScrollView *) view;
  ck_assert_ptr_nonnull(scrollView->contentView);
  ck_assert_str_eq("content", scrollView->contentView->identifier);
  ck_assert_ptr_eq(view, scrollView->contentView->superview);
  ck_assert($(scrollView->contentView, hasClassName, "contentView"));

  release(view);

} END_TEST

START_TEST(sliderLabelsFromJSON) {

  Slider *slider = (Slider *) $$(View, viewWithCharacters,
    "{ \"class\": \"Slider\", \"values\": [0, 0.25, 0.5, 1],"
    " \"labels\": [\"Off\", \"Low\", \"Medium\", \"High\"] }", NULL);
  ck_assert_ptr_nonnull(slider);
  ck_assert_str_eq("Off", slider->label->text);

  $(slider, setValue, 0.9);
  ck_assert_double_eq(1.0, slider->value);
  ck_assert_str_eq("High", slider->label->text);

  SDL_Event event = { .key = { .type = SDL_EVENT_KEY_DOWN, .key = SDLK_LEFT } };
  ck_assert($((View *) slider, respondToEvent, &event));
  ck_assert_double_eq(0.5, slider->value);
  ck_assert_str_eq("Medium", slider->label->text);

  $(slider, setValue, -1);
  ck_assert_double_eq(0.0, slider->value);
  ck_assert_str_eq("Off", slider->label->text);

  release(slider);
} END_TEST

START_TEST(sliderNumericLabelsRemainSupported) {

  Slider *slider = (Slider *) $$(View, viewWithCharacters,
    "{ \"class\": \"Slider\", \"values\": [0, 0.25, 1],"
    " \"labelFormat\": \"%.2f\", \"value\": 0.25 }", NULL);
  ck_assert_str_eq("0.25", slider->label->text);
  $(slider, setValue, 1);
  ck_assert_str_eq("1.00", slider->label->text);
  release(slider);
} END_TEST

START_TEST(sliderRejectsMismatchedLabels) {

  Slider *slider = (Slider *) $$(View, viewWithCharacters,
    "{ \"class\": \"Slider\", \"values\": [0, 1], \"labels\": [\"Off\"], \"value\": 1 }", NULL);
  ck_assert_ptr_null(slider->labels);
  ck_assert_str_eq("1.0", slider->label->text);
  release(slider);
} END_TEST

START_TEST(sliderTrackColorIsStyled) {

  Slider *slider = $(alloc(Slider), initWithFrame, NULL);

  ck_assert_int_eq(255, slider->trackColor.r);
  ck_assert_int_eq(255, slider->trackColor.a);

  Style *style = $(alloc(Style), initWithAttributes, NULL);
  $(style, addCharactersAttribute, "track-color", "#7a664980");
  $((View *) slider, applyStyle, style);
  release(style);

  ck_assert_int_eq(0x7a, slider->trackColor.r);
  ck_assert_int_eq(0x66, slider->trackColor.g);
  ck_assert_int_eq(0x49, slider->trackColor.b);
  ck_assert_int_eq(0x80, slider->trackColor.a);

  release(slider);
} END_TEST

START_TEST(sliderLabelsRebindAndKeepTrackWidth) {

  Slider *slider = (Slider *) $$(View, viewWithCharacters,
    "{ \"class\": \"Slider\", \"values\": [0, 1], \"labels\": [\"Off\", \"High\"] }", NULL);
  Array *original = retain(slider->labels);
  $((View *) slider, awakeWithCharacters,
    "{ \"values\": [0, 0.25, 1], \"labels\": [\"Off\", \"Medium\", \"High\"], \"value\": 0.25 }");

  const String *oldLabel = cast(String, $(original, objectAtIndex, 1));
  ck_assert_str_eq("High", oldLabel->chars);
  release(original);

  ck_assert_str_eq("Medium", slider->label->text);
  ck_assert_double_eq(0.25, slider->value);

  $((View *) slider, layoutIfNeeded);
  const int width = slider->bar->frame.w;
  $(slider, setValue, 1);
  $((View *) slider, layoutIfNeeded);
  ck_assert_int_eq(width, slider->bar->frame.w);

  Array *labels = retain(slider->labels);
  release(slider);
  const String *label = cast(String, $(labels, objectAtIndex, 1));
  ck_assert_str_eq("Medium", label->chars);
  release(labels);
} END_TEST

int main(int argc, char **argv) {

  TCase *tcase = tcase_create("View");
  tcase_add_test(tcase, buttonClicksOnlyOnItsOwnPress);
  tcase_add_test(tcase, eventConsumptionBubblesAndStops);
  tcase_add_test(tcase, disabledControlSkipsInteractionAndBubbles);
  tcase_add_test(tcase, eventCallbackMayReleaseControl);
  tcase_add_test(tcase, draggedPanelKeepsPositionAcrossStyleChanges);
  tcase_add_test(tcase, draggedPanelLeavesItsInitialAlignment);
  tcase_add_test(tcase, draggingPanelDoesNotRestyleItsContents);
  tcase_add_test(tcase, panelResizesAndReleasesItsGesture);
  tcase_add_test(tcase, selectMenuKeepsAnchorAcrossThemeAndLayout);
  tcase_add_test(tcase, fixedSizeLeavesInStackView);
  tcase_add_test(tcase, nestedContainStackViews);
  tcase_add_test(tcase, containStackViewWithFillChild);
  tcase_add_test(tcase, containStackViewWithFillAndFixedSiblings);
  tcase_add_test(tcase, stackViewMeasuresFreshNotStale);
  tcase_add_test(tcase, standaloneRelayoutDoesNotShrinkFillChild);
  tcase_add_test(tcase, fillOnlyChildFillsContainBounds);
  tcase_add_test(tcase, minSizeFloorsContainBounds);
  tcase_add_test(tcase, setVisibilityMarksSuperviewNeedsLayout);
  tcase_add_test(tcase, alignedContainChildRecentersOnGrowth);
  tcase_add_test(tcase, pointerEventsPassThroughToSubviewsAndSiblings);
  tcase_add_test(tcase, stretchChildTakesRemainingHeight);
  tcase_add_test(tcase, stretchChildrenShareRemainingWidth);
  tcase_add_test(tcase, stretchChildAtMaxSizeLeavesRemainderToNext);
  tcase_add_test(tcase, stretchIsIgnoredWithoutRemainingSpace);
  tcase_add_test(tcase, stretchContainChildKeepsStretchedSize);
  tcase_add_test(tcase, styledVisibilityRelaysOutSuperview);
  tcase_add_test(tcase, collectionViewHitsTheItemLaidOutAtAPoint);
  tcase_add_test(tcase, imageViewCoverCropsTheOverhang);
  tcase_add_test(tcase, scrollViewContentViewFromJSON);
  tcase_add_test(tcase, sliderLabelsFromJSON);
  tcase_add_test(tcase, sliderNumericLabelsRemainSupported);
  tcase_add_test(tcase, sliderRejectsMismatchedLabels);
  tcase_add_test(tcase, sliderLabelsRebindAndKeepTrackWidth);
  tcase_add_test(tcase, sliderTrackColorIsStyled);

  Suite *suite = suite_create("View");
  suite_add_tcase(suite, tcase);

  SRunner *runner = srunner_create(suite);

  srunner_run_all(runner, CK_VERBOSE);
  int failed = srunner_ntests_failed(runner);

  srunner_free(runner);

  return failed;
}
