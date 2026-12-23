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

#include "ImageAtlas.h"
#include "ImageView.h"
#include "Theme.h"
#include "Window.h"

const EnumName SDLGPUBlendFactorNames[] = MakeEnumNames(
  MakeEnumName(SDL_GPU_BLENDFACTOR_ZERO),
  MakeEnumName(SDL_GPU_BLENDFACTOR_ONE),
  MakeEnumName(SDL_GPU_BLENDFACTOR_SRC_COLOR),
  MakeEnumName(SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_COLOR),
  MakeEnumName(SDL_GPU_BLENDFACTOR_DST_COLOR),
  MakeEnumName(SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_COLOR),
  MakeEnumName(SDL_GPU_BLENDFACTOR_SRC_ALPHA),
  MakeEnumName(SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA),
  MakeEnumName(SDL_GPU_BLENDFACTOR_DST_ALPHA),
  MakeEnumName(SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_ALPHA),
  MakeEnumName(SDL_GPU_BLENDFACTOR_CONSTANT_COLOR),
  MakeEnumName(SDL_GPU_BLENDFACTOR_ONE_MINUS_CONSTANT_COLOR),
  MakeEnumName(SDL_GPU_BLENDFACTOR_SRC_ALPHA_SATURATE)
);

const EnumName ImageViewObjectFitNames[] = MakeEnumNames(
  MakeEnumAlias(ImageViewObjectFitFill, fill),
  MakeEnumAlias(ImageViewObjectFitCover, cover)
);

#define _Class _ImageView

#pragma mark - Object

/**
 * @see Object::dealloc(Object *)
 */
static void dealloc(Object *self) {

  ImageView *this = (ImageView *) self;

  release(this->image);

  free(this->imageName);

  this->texture = release(this->texture);

  super(Object, self, dealloc);
}

#pragma mark - View

/**
 * @see View::applyStyle(View *, const Style *)
 */
static void applyStyle(View *self, const Style *style) {

  super(View, self, applyStyle, style);

  ImageView *this = (ImageView *) self;

  const Inlet inlets[] = MakeInlets(
    MakeInlet("object-fit", InletTypeEnum, &this->objectFit, (ident) ImageViewObjectFitNames)
  );

  $(self, bind, inlets, style->attributes);

  if (this->image) {

    const bool width = $(style->attributes, objectForKeyPath, "width") != NULL;
    const bool height = $(style->attributes, objectForKeyPath, "height") != NULL;

    SDL_Size size = $(self, size);
    const SDL_Size imageSize = $(this->image, size);

    // the styled axis is clamped first, so that min and max sizes do not distort the aspect ratio
    if (width && !height) {
      size.w = ClampSize(size.w, self->minSize.w, self->maxSize.w);
      size.h = size.w * imageSize.h / (float) imageSize.w;
      $(self, resize, &size);
    } else if (height && !width) {
      size.h = ClampSize(size.h, self->minSize.h, self->maxSize.h);
      size.w = size.h * imageSize.w / (float) imageSize.h;
      $(self, resize, &size);
    } else if (size.w == 0 && size.h == 0) {
      $(self, resize, &imageSize);
    }
  }
}

/**
 * @see View::awakeWithDictionary(View *, const Dictionary *)
 */
static void awakeWithDictionary(View *self, const Dictionary *dictionary) {

  super(View, self, awakeWithDictionary, dictionary);

  ImageView *this = (ImageView *) self;

  const Inlet inlets[] = MakeInlets(
    MakeInlet("blend.src", InletTypeEnum, &this->blend.src, (ident) SDLGPUBlendFactorNames),
    MakeInlet("blend.dst", InletTypeEnum, &this->blend.dst, (ident) SDLGPUBlendFactorNames),
    MakeInlet("color", InletTypeColor, &this->color, NULL),
    MakeInlet("image", InletTypeCharacters, &this->imageName, NULL),
    MakeInlet("mipmaps", InletTypeBool, &this->mipmaps, NULL)
  );

  $(self, bind, inlets, dictionary);
}

/**
 * @see View::didMoveToWindow(View *, SDL_Window *)
 */
static void didMoveToWindow(View *self, SDL_Window *window) {

  super(View, self, didMoveToWindow, window);

  ImageView *this = (ImageView *) self;

  // leaving a window resolves nothing: there is no density to resolve against, and View::dealloc
  // moves to a NULL window, where loading an image would be worse than pointless
  if (window == NULL) {
    return;
  }

  if (this->imageName == NULL) {
    return;
  }

  char *name = this->imageName;
  this->imageName = NULL;

  Theme *theme = $$(Theme, theme, window);
  if (theme) {
    Image *image = $(theme, image, name, MVC_PixelDensity(window));
    $(this, setImage, image);
  } else {
    Image *image = $$(Image, imageWithResourceName, name, MVC_PixelDensity(window));
    $(this, setImage, image);
    release(image);
  }

  this->imageName = name;
}

/**
 * @fn SDL_Rect ImageView::imageRegion(const ImageView *self)
 * @memberof ImageView
 */
static SDL_Rect imageRegion(const ImageView *self) {

  if (self->image == NULL) {
    return (SDL_Rect) { 0, 0, 0, 0 };
  }

  if (self->region.w > 0 && self->region.h > 0) {
    return self->region;
  }

  SDL_Rect region = { 0, 0, 0, 0 };
  if ($((Object *) self->image, isKindOfClass, _AtlasImage())) {
    region.w = ((AtlasImage *) self->image)->rect.w;
    region.h = ((AtlasImage *) self->image)->rect.h;
  } else if (self->image->surface) {
    region.w = self->image->surface->w;
    region.h = self->image->surface->h;
  }

  const SDL_Size size = $((View *) self, size);

  const bool sized = region.w > 0 && region.h > 0 && size.w > 0 && size.h > 0;

  if (self->objectFit == ImageViewObjectFitCover && sized) {

    // the image is scaled until it covers the frame on both axes, and the overhang is cropped
    const float scale = fmaxf(size.w / (float) region.w, size.h / (float) region.h);

    const int w = SDL_min(region.w, (int) roundf(size.w / scale));
    const int h = SDL_min(region.h, (int) roundf(size.h / scale));

    region.x = (region.w - w) / 2;
    region.y = (region.h - h) / 2;
    region.w = w;
    region.h = h;
  }

  return region;
}

/**
 * @see View::init(View *)
 */
static View *init(View *self) {
  return (View *) $((ImageView *) self, initWithImage, NULL);
}

/**
 * @see ViewInterface::render(View *, Renderer *)
 */
static void render(View *self, Renderer *renderer) {

  super(View, self, render, renderer);

  ImageView *this = (ImageView *) self;

  Texture *texture = NULL;
  SDL_Rect region, *src = NULL;

  if (this->image) {
    region = $(this, imageRegion);
    if (region.w > 0 && region.h > 0) {
      src = &region;
    }

    if ($((Object *) this->image, isKindOfClass, _AtlasImage())) {

      // The atlas owns the Texture, and repacks on compile, so neither is cached here
      AtlasImage *atlasImage = (AtlasImage *) this->image;
      if (atlasImage->atlas) {
        texture = $(atlasImage->atlas, texture, renderer->device);

        // the region is within the image's own rect of the atlas
        region.x += atlasImage->rect.x;
        region.y += atlasImage->rect.y;
      }

    } else {
      if (this->texture == NULL) {
        this->texture = $(renderer->device, createTextureFromSurface,
          this->image->surface, SDL_GPU_TEXTUREUSAGE_SAMPLER, this->mipmaps);
        assert(this->texture);
      }
      texture = this->texture;
    }
  } else {
    texture = this->texture;
  }

  if (texture) {

    // TODO: Actually use self->blend

    const SDL_Rect frame = $(self, renderFrame);

    SDL_FRect frect;
    SDL_RectToFRect(&frame, &frect);

    if (this->rotation != 0.f) {
      $(renderer, drawTextureRegionRotated, texture, src, &frect, this->rotation, &this->color);
    } else if (self->borderRadius > 0) {
      $(renderer, drawRoundedTextureRegion, texture, src, &frect, self->borderRadius, &this->color);
    } else {
      $(renderer, drawTextureRegion, texture, src, &frect, &this->color);
    }
  }
}

/**
 * @see View::renderDeviceWillReset(View *)
 */
static void renderDeviceWillReset(View *self) {

  ImageView *this = (ImageView *) self;

  this->texture = release(this->texture);

  if (this->image && $((Object *) this->image, isKindOfClass, _AtlasImage())) {
    ImageAtlas *atlas = ((AtlasImage *) this->image)->atlas;
    if (atlas) {
      $(atlas, renderDeviceWillReset);
    }
  }

  super(View, self, renderDeviceWillReset);
}

#pragma mark - ImageView

/**
 * @fn ImageView *ImageView::initWithImage(ImageView *self, const SDL_Rect *frame)
 * @memberof ImageView
 */
static ImageView *initWithFrame(ImageView *self, const SDL_Rect *frame) {

  self = (ImageView *) super(View, self, initWithFrame, frame);
  if (self) {
    self->blend.src = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
    self->blend.dst = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;

    self->color = Colors.White;
  }

  return self;
}

/**
 * @fn ImageView *ImageView::initWithImage(ImageView *self, Image *image)
 * @memberof ImageView
 */
static ImageView *initWithImage(ImageView *self, Image *image) {

  self = (ImageView *) $(self, initWithFrame, NULL);
  if (self) {
    $(self, setImage, image);
  }

  return self;
}

/**
 * @fn void ImageView::setImage(ImageView *self, Image *image);
 * @memberof ImageView
 */
static void setImage(ImageView *self, Image *image) {

  free(self->imageName);
  self->imageName = NULL;

  release(self->image);

  if (image) {
    self->image = retain(image);
  } else {
    self->image = NULL;
  }

  self->texture = release(self->texture);

  $((View *) self, invalidateStyle);
}

/**
 * @fn void ImageView::setImageWithResource(ImageView *self, const Resource *resource);
 * @memberof ImageView
 */
static void setImageWithResource(ImageView *self, const Resource *resource) {

  Image *image = $$(Image, imageWithResource, resource, 1.f);

  $(self, setImage, image);

  release(image);
}

/**
 * @fn void ImageView::setImageWithResourceName(ImageView *self, const char *name);
 * @memberof ImageView
 */
static void setImageWithResourceName(ImageView *self, const char *name) {

  $(self, setImage, NULL);

  // an empty name is no image, not a request to ask the resource system for ""
  if (name && *name) {
    self->imageName = strdup(name);

    View *this = (View *) self;
    if (this->window) {
      $(this, didMoveToWindow, this->window);
    }
  }
}

/**
 * @fn void ImageView::setImageWithSurface(ImageView *self, SDL_Surface *surface)
 * @memberof ImageView
 */
static void setImageWithSurface(ImageView *self, SDL_Surface *surface) {

  $(self, setImage, NULL);

  if (surface) {
    Image *image = $(alloc(Image), initWithSurface, surface);
    assert(image);

    $(self, setImage, image);

    release(image);
  }
}

#pragma mark - Class lifecycle

/**
 * see Class::initialize(Class *)
 */
static void initialize(Class *clazz) {

  ((ObjectInterface *) clazz->interface)->dealloc = dealloc;

  ((ViewInterface *) clazz->interface)->applyStyle = applyStyle;
  ((ViewInterface *) clazz->interface)->awakeWithDictionary = awakeWithDictionary;
  ((ViewInterface *) clazz->interface)->didMoveToWindow = didMoveToWindow;
  ((ViewInterface *) clazz->interface)->init = init;
  ((ViewInterface *) clazz->interface)->render = render;
  ((ViewInterface *) clazz->interface)->renderDeviceWillReset = renderDeviceWillReset;

  ((ImageViewInterface *) clazz->interface)->imageRegion = imageRegion;
  ((ImageViewInterface *) clazz->interface)->initWithFrame = initWithFrame;
  ((ImageViewInterface *) clazz->interface)->initWithImage = initWithImage;
  ((ImageViewInterface *) clazz->interface)->setImage = setImage;
  ((ImageViewInterface *) clazz->interface)->setImageWithResource = setImageWithResource;
  ((ImageViewInterface *) clazz->interface)->setImageWithResourceName = setImageWithResourceName;
  ((ImageViewInterface *) clazz->interface)->setImageWithSurface = setImageWithSurface;
}

/**
 * @fn Class *ImageView::_ImageView(void)
 * @memberof ImageView
 */
Class *_ImageView(void) {
  static Class *clazz;
  static Once once;

  do_once(&once, {
    clazz = _initialize(&(const ClassDef) {
      .name = "ImageView",
      .superclass = _View(),
      .instanceSize = sizeof(ImageView),
      .interfaceSize = sizeof(ImageViewInterface),
      .initialize = initialize,
    });
  });

  return clazz;
}

#undef _Class
