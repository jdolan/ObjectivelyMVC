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

#include <Objectively/String.h>

#include "Log.h"
#include "Window.h"
#include "WindowController.h"

#define _Class _WindowController

/**
 * @return The event, with the mouse's position and motion in points of the window's Views.
 */
static SDL_Event eventInPoints(SDL_Window *window, const SDL_Event *event) {

  SDL_Event e = *event;

  const float scale = MVC_ContentScale(window);

  switch (e.type) {
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
      e.button.x /= scale;
      e.button.y /= scale;
      break;
    case SDL_EVENT_MOUSE_MOTION:
      e.motion.x /= scale;
      e.motion.y /= scale;
      e.motion.xrel /= scale;
      e.motion.yrel /= scale;
      break;
    case SDL_EVENT_MOUSE_WHEEL:
      e.wheel.mouse_x /= scale;
      e.wheel.mouse_y /= scale;
      break;
    default:
      break;
  }

  return e;
}

#pragma mark - Delegates

/**
 * @brief ViewEnumerator for `SDL_EVENT_MOUSE_MOTION`.
 */
static void mouseMotion_enumerate(View *view, ident data) {

  const SDL_MouseMotionEvent *event = data;
  const SDL_Point a = MakePoint(event->x - event->xrel, event->y - event->yrel);
  const SDL_Point b = MakePoint(event->x, event->y);

  if ($(view, containsPoint, &a) && !$(view, containsPoint, &b)) {
    $(view, emitViewEvent, ViewEventMouseLeave, NULL);
    $(view, invalidateStyle);
  } else if ($(view, containsPoint, &b) && !$(view, containsPoint, &a)) {
    $(view, emitViewEvent, ViewEventMouseEnter, NULL);
    $(view, invalidateStyle);
  }
}

#pragma mark - Object

/**
 * @see Object::dealloc(Object *)
 */
static void dealloc(Object *self) {

  WindowController *this = (WindowController *) self;

  release(this->debugViewController);
  release(this->renderer);
  release(this->theme);
  release(this->viewController);

  super(Object, self, dealloc);
}

#pragma mark - WindowController

/**
 * @fn void WindowController::debug(WindowController *self)
 * @memberof WindowController
 */
static void debug(WindowController *self) {

  if (self->viewController && self->debugViewController) {

    ViewController *debugViewController = (ViewController *) self->debugViewController;

    const SDL_Point point = MVC_MousePosition(self->window);

    View *view = $(self->viewController->view, hitTest, &point);
    if (view) {
      $(self->debugViewController, debug, view, self->renderer);
    }

    $(debugViewController->view, applyThemeIfNeeded, self->theme);
    $(debugViewController->view, layoutIfNeeded);

    MVC_InvalidateRenderFrames();

    $(debugViewController->view, draw, self->renderer);
  }
}

/**
 * @fn View *WindowController::keyResponder(const WindowController *self)
 * @memberof WindowController
 */
static View *keyResponder(const WindowController *self) {
  return SDL_GetPointerProperty(SDL_GetWindowProperties(self->window), "keyResponder", NULL);
}

/**
 * @brief ViewEnumerator for finding the next key responder.
 */
static void enumerateKeyResponders(View *view, ident data) {

  if ($(view, acceptsKeyResponder) && $(view, isVisible)) {
    $((Array *) data, addObject, view);
  }
}

/**
 * @fn Array *WindowController::keyResponders(const WindowController *self)
 * @memberof WindowController
 */
static Array *keyResponders(const WindowController *self) {

  Array *array = (Array *) $(alloc(Array), init);
  $(self->viewController->view, enumerateDescendants, enumerateKeyResponders, array);

  return array;
}

/**
 * @fn WindowController *WindowController::initWithDevice(WindowController *self, RenderDevice *device)
 * @memberof WindowController
 */
static WindowController *initWithDevice(WindowController *self, RenderDevice *device) {

  assert(device);

  self = (WindowController *) super(Object, self, init);
  if (self) {
    self->renderer = $(alloc(Renderer), initWithDevice, device);
    assert(self->renderer);

    $(self, setWindow, device->window);
    $(self, setViewController, NULL);
    $(self, setTheme, NULL);

    $(self->renderer, renderDeviceDidReset);
    $(self->viewController, renderDeviceDidReset);
    $(self->theme, renderDeviceDidReset);
  }

  return self;
}

/**
 * @fn void WindowController::render(WindowController *self)
 * @memberof WindowController
 */
static void render(WindowController *self) {

  assert(self->renderer);

  const RenderDevice *device = self->renderer->device;
  $(self, renderTo, device->commands, device->framebuffer);
}

/**
 * @fn void WindowController::renderTo(WindowController *self, CommandBuffer *commands, Framebuffer *framebuffer)
 * @memberof WindowController
 */
static void renderTo(WindowController *self, CommandBuffer *commands, Framebuffer *framebuffer) {

  assert(self->renderer);
  assert(commands);
  assert(framebuffer);

  $(self->renderer, beginFrameWith, commands, framebuffer);

  $(self->viewController->view, applyThemeIfNeeded, self->theme);
  $(self->viewController->view, layoutIfNeeded);

  MVC_InvalidateRenderFrames();

  $(self->viewController->view, draw, self->renderer);

  $(self, debug);

  $(self->renderer, endFrame);
}

/**
 * @fn View *WindowController::nextKeyResponder(const WindowController *self, View *keyResponder)
 * @memberof WindowController
 */
static View *nextKeyResponder(const WindowController *self, View *keyResponder) {

  View *next = NULL;

  Array *array = $(self, keyResponders);

  if (array->count) {
    if (keyResponder && $(array, containsObject, keyResponder)) {
      const ssize_t index = $(array, indexOfObject, keyResponder);
      next = $(array, objectAtIndex, (index + 1) % array->count);
    } else {
      next = $(array, firstObject);
    }
  }

  release(array);
  return next;
}

/**
 * @fn View *WindowController::previousKeyResponder(const WindowController *self, View *keyResponder)
 * @memberof WindowController
 */
static View *previousKeyResponder(const WindowController *self, View *keyResponder) {

  View *prev = NULL;

  Array *array = $(self, keyResponders);

  if (array->count) {
    if (keyResponder && $(array, containsObject, keyResponder)) {
      const ssize_t index = $(array, indexOfObject, keyResponder);
      prev = $(array, objectAtIndex, (index + array->count - 1) % array->count);
    } else {
      prev = $(array, firstObject);
    }
  }

  release(array);
  return prev;
}

/**
 * @fn bool WindowController::respondToEvent(WindowController *self, const SDL_Event *event)
 * @memberof WindowController
 * @remarks Exposure MUST NOT reset render device resources. It fires on every frame on some
 * platforms, where resetting leaks a generation of GPU resources per frame. Only the view
 * hierarchy's resources depend on the window, through its pixel density, so only a change in
 * pixel density resets them. The renderer's own resources are created with the device.
 * @remarks Window events for another window MUST be ignored, or a window being torn down
 * releases the resources of the controller that replaced it.
 * @remarks Views see the mouse in points of their own, by the window's content scale.
 */
static bool respondToEvent(WindowController *self, const SDL_Event *windowEvent) {

  const SDL_Event scaled = eventInPoints(self->window, windowEvent);
  const SDL_Event *event = &scaled;

  if (event->type >= SDL_EVENT_WINDOW_FIRST && event->type <= SDL_EVENT_WINDOW_LAST) {
    if (event->window.windowID != SDL_GetWindowID(self->window)) {
      return false;
    }
  }

  SDL_SetPointerProperty(SDL_GetWindowProperties(self->window), "event", (ident) event);

  bool consumed = false;

  switch (event->type) {
    case SDL_EVENT_WINDOW_MOVED:
    case SDL_EVENT_WINDOW_RESIZED:
    case SDL_EVENT_WINDOW_MAXIMIZED:
    case SDL_EVENT_WINDOW_RESTORED:
    case SDL_EVENT_WINDOW_SAFE_AREA_CHANGED:
      $(self, setWindow, self->window);
      break;
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
    case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
    case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED: {
      $(self, setWindow, self->window);

      $(self->viewController, renderDeviceWillReset);
      $(self->viewController, renderDeviceDidReset);
      $(self->viewController->view, updateBindings, NULL);
      $(self->theme, renderDeviceWillReset);
      $(self->theme, renderDeviceDidReset);

      if (self->debugViewController) {
        ViewController *debugViewController = (ViewController *) self->debugViewController;
        $(debugViewController, renderDeviceWillReset);
        $(debugViewController, renderDeviceDidReset);
        $(debugViewController->view, updateBindings, NULL);
      }
    }
      break;
    case SDL_EVENT_WINDOW_DESTROYED:
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
      $(self->renderer, renderDeviceWillReset);
      $(self->viewController, renderDeviceWillReset);
      $(self->theme, renderDeviceWillReset);
      break;
    default:
      break;
  }

  if (event->type == SDL_EVENT_MOUSE_MOTION) {
    $(self->viewController->view, enumerateVisible, mouseMotion_enumerate, (ident) event);
  }

  View *keyResponder = $(self, keyResponder), *touchResponder = $(self, touchResponder);
  
  View *touchTarget = $(self, touchTarget, event);
  
  switch (event->type) {
    case SDL_EVENT_KEY_UP:
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_TEXT_INPUT:
      if (keyResponder) {
        consumed = $(keyResponder, respondToEvent, event);
      }
      // a key that the focused View has no use for is its ViewController's, as when no View is focused
      if (!consumed) {
        consumed = $(self->viewController, respondToEvent, event);
      }
      break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
      if (touchTarget) {
        $(touchTarget, becomeTouchResponder);
        consumed = $(touchTarget, respondToEvent, event);
      } else if (touchResponder) {
        consumed = $(touchResponder, respondToEvent, event);
        $(touchResponder, resignTouchResponder);
      } else {
        consumed = $(self->viewController, respondToEvent, event);
      }
      
      touchResponder = $(self, touchResponder);
      if (touchResponder && keyResponder && touchResponder != keyResponder) {
        $(keyResponder, resignKeyResponder);
      }
      break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
      if (touchResponder) {
        consumed = $(touchResponder, respondToEvent, event);
      } else if (touchTarget) {
        consumed = $(touchTarget, respondToEvent, event);
      } else {
        consumed = $(self->viewController, respondToEvent, event);
      }
      break;
    case SDL_EVENT_MOUSE_MOTION:
    case SDL_EVENT_MOUSE_WHEEL:
      if (touchResponder) {
        consumed = $(touchResponder, respondToEvent, event);
      } else if (touchTarget) {
        consumed = $(touchTarget, respondToEvent, event);
      } else {
        consumed = $(self->viewController, respondToEvent, event);
      }
      break;
    default:
      consumed = $(self->viewController, respondToEvent, event);
      break;
  }

  if (event->type == SDL_EVENT_KEY_DOWN && !consumed) {
    if (event->key.key == SDLK_TAB || event->key.key == SDLK_KP_TAB) {

      if (event->key.mod & SDL_KMOD_SHIFT) {
        keyResponder = $(self, previousKeyResponder, keyResponder);
      } else {
        keyResponder = $(self, nextKeyResponder, keyResponder);
      }

      if (keyResponder) {
        $(keyResponder, becomeKeyResponder);
        consumed = true;
      }
    }

    if (event->key.key == SDLK_D) {
      if (event->key.mod & SDL_KMOD_CTRL) {
        $(self, toggleDebugger);
        consumed = true;
      }
    }
  }

  SDL_SetPointerProperty(SDL_GetWindowProperties(self->window), "event", NULL);
  return consumed;
}

/**
 * @fn void WindowController::setTheme(WindowController *self, Theme *theme)
 * @memberof WindowController
 */
static void setTheme(WindowController *self, Theme *theme) {

  if (self->theme != theme || self->theme == NULL) {

    release(self->theme);

    if (theme) {
      self->theme = retain(theme);
    } else {
      self->theme = $(alloc(Theme), init);
    }
  }

  $(self->viewController->view, invalidateStyle);
}

/**
 * @fn void WindowController::setViewController(WindowController *self, ViewController *viewController)
 * @memberof WindowController
 */
static void setViewController(WindowController *self, ViewController *viewController) {

  if (self->viewController != viewController || self->viewController == NULL) {

    SDL_SetPointerProperty(SDL_GetWindowProperties(self->window), "keyResponder", NULL);

    if (self->viewController) {
      $(self->viewController, viewWillDisappear);
      $(self->viewController->view, moveToWindow, NULL);
      $(self->viewController, viewDidDisappear);
    }

    release(self->viewController);

    if (viewController) {
      self->viewController = retain(viewController);
    } else {
      self->viewController = $(alloc(ViewController), init);
    }

    $(self->viewController, loadViewIfNeeded);

    $(self->viewController, viewWillAppear);
    $(self->viewController->view, moveToWindow, self->window);
    $(self->viewController, viewDidAppear);
  }
}

/**
 * @fn void WindowController::setWindow(WindowController *self, SDL_Window *window)
 * @memberof WindowController
 */
static void setWindow(WindowController *self, SDL_Window *window) {

  assert(window);

  self->window = window;

  SDL_PropertiesID properties = SDL_GetWindowProperties(self->window);
  
  SDL_SetPointerProperty(properties, "windowController", self);
  SDL_SetPointerProperty(properties, "keyResponder", NULL);
  SDL_SetPointerProperty(properties, "touchResponder", NULL);

  if (self->renderer) {
    $(self->renderer->device, setWindow, self->window);
  }

  if (self->viewController) {
    $(self->viewController->view, moveToWindow, self->window);
  }

  if (self->debugViewController) {
    $(self->debugViewController->viewController.view, moveToWindow, self->window);
  }
}

/**
 * @fn void WindowController::toggleDebugger(WindowController *self)
 * @memberof WindowController
 */
static void toggleDebugger(WindowController *self) {

  if (self->debugViewController == NULL) {

    self->debugViewController = $(alloc(DebugViewController), init);
    assert(self->debugViewController);

    ViewController *debugViewController = (ViewController *) self->debugViewController;

    $(debugViewController, loadView);
    $(debugViewController, viewWillAppear);
    $(debugViewController->view, moveToWindow, self->window);
    $(debugViewController, viewDidAppear);

    if (self->viewController) {
      $(self->viewController->view, addClassName, "debug");
    }
  } else {
    self->debugViewController = release(self->debugViewController);

    if (self->viewController) {
      $(self->viewController->view, removeClassName, "debug");
    }
  }
}

/**
 * @fn View *WindowController::touchResponder(const WindowController *self, const SDL_Event *event)
 * @memberof WindowController
 */
static View *touchResponder(const WindowController *self) {
  return SDL_GetPointerProperty(SDL_GetWindowProperties(self->window), "touchResponder", NULL);
}

/**
 * @fn View *WindowController::touchTarget(const WindowController *self, const SDL_Event *event))
 * @memberof WindowController
 */
static View *touchTarget(const WindowController *self, const SDL_Event *event) {
  SDL_Point point;
 
  switch (event->type) {
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
      point = MakePoint(event->button.x, event->button.y);
      break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
      point = MakePoint(event->button.x, event->button.y);
      break;
    case SDL_EVENT_MOUSE_MOTION:
      point = MakePoint(event->motion.x, event->motion.y);
      break;
    case SDL_EVENT_MOUSE_WHEEL:
      point = MVC_MousePosition(self->window);
      break;
    default:
      return NULL;
  }

  return $(self->viewController->view, hitTest, &point);
}

/**
 * @fn WindowController *WindowController::windowController(SDL_Window *window)
 * @memberof WindowController
 */
static WindowController *windowController(SDL_Window *window) {

  assert(window);

  return SDL_GetPointerProperty(SDL_GetWindowProperties(window), "windowController", NULL);
}

#pragma mark - Class lifecycle

/**
 * @see Class::initialize(Class *)
 */
static void initialize(Class *clazz) {

  ((ObjectInterface *) clazz->interface)->dealloc = dealloc;

  ((WindowControllerInterface *) clazz->interface)->debug = debug;
  ((WindowControllerInterface *) clazz->interface)->keyResponder = keyResponder;
  ((WindowControllerInterface *) clazz->interface)->keyResponders = keyResponders;
  ((WindowControllerInterface *) clazz->interface)->initWithDevice = initWithDevice;
  ((WindowControllerInterface *) clazz->interface)->nextKeyResponder = nextKeyResponder;
  ((WindowControllerInterface *) clazz->interface)->previousKeyResponder = previousKeyResponder;
  ((WindowControllerInterface *) clazz->interface)->render = render;
  ((WindowControllerInterface *) clazz->interface)->renderTo = renderTo;
  ((WindowControllerInterface *) clazz->interface)->respondToEvent = respondToEvent;
  ((WindowControllerInterface *) clazz->interface)->setTheme = setTheme;
  ((WindowControllerInterface *) clazz->interface)->setViewController = setViewController;
  ((WindowControllerInterface *) clazz->interface)->setWindow = setWindow;
  ((WindowControllerInterface *) clazz->interface)->toggleDebugger = toggleDebugger;
  ((WindowControllerInterface *) clazz->interface)->touchResponder = touchResponder;
  ((WindowControllerInterface *) clazz->interface)->touchTarget = touchTarget;
  ((WindowControllerInterface *) clazz->interface)->windowController = windowController;
}

/**
 * @fn Class *WindowController::_WindowController(void)
 * @memberof WindowController
 */
Class *_WindowController(void) {
  static Class *clazz;
  static Once once;

  do_once(&once, {
    clazz = _initialize(&(const ClassDef) {
      .name = "WindowController",
      .superclass = _Object(),
      .instanceSize = sizeof(WindowController),
      .interfaceSize = sizeof(WindowControllerInterface),
      .initialize = initialize,
    });
  });

  return clazz;
}

#undef _Class
