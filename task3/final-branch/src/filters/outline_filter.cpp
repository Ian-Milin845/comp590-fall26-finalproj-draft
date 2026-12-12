// LibreSprite
// Copyright (C) 2026  LibreSprite contributors
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License version 2 as
// published by the Free Software Foundation.

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "filters/outline_filter.h"

#include "doc/image_impl.h"
#include "filters/filter_manager.h"

namespace filters {

using namespace doc;

OutlineFilter::OutlineFilter()
  : m_place(Place::Outside)
  , m_matrix(Matrix::Circle)
  , m_tiledMode(TiledMode::NONE)
  , m_color(0)
  , m_bgColor(0)
{
}

const char* OutlineFilter::getName()
{
  return "Outline";
}

template<typename ImageTraits, typename IsBgFunc, typename MakeColorFunc>
void OutlineFilter::applyToImage(FilterManager* filterMgr,
                                 IsBgFunc isBg,
                                 MakeColorFunc makeOutlineColor)
{
  using pixel_t = typename ImageTraits::pixel_t;

  const Image* src = filterMgr->getSourceImage();
  pixel_t* dst = reinterpret_cast<pixel_t*>(filterMgr->getDestinationAddress());
  const Target target = filterMgr->getTarget();

  const int imgW = src->width();
  const int imgH = src->height();
  const int xStart = filterMgr->x();
  const int xEnd = xStart + filterMgr->getWidth();
  const int y = filterMgr->y();

  const int mask = static_cast<int>(m_matrix);
  const bool tileX = (static_cast<int>(m_tiledMode) & static_cast<int>(TiledMode::X_AXIS)) != 0;
  const bool tileY = (static_cast<int>(m_tiledMode) & static_cast<int>(TiledMode::Y_AXIS)) != 0;

  for (int x = xStart; x < xEnd; ++x, ++dst) {
    if (filterMgr->skipPixel())
      continue;

    const pixel_t center = get_pixel_fast<ImageTraits>(src, x, y);
    const bool centerIsBg = isBg(center);
    bool shouldOutline = false;

    const bool candidate =
      (m_place == Place::Outside && centerIsBg) ||
      (m_place == Place::Inside && !centerIsBg);

    if (candidate && mask != 0) {
      for (int dy = -1; dy <= 1 && !shouldOutline; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
          const int bit = (dy + 1) * 3 + (dx + 1);
          if ((mask & (1 << bit)) == 0)
            continue;

          int nx = x + dx;
          int ny = y + dy;
          bool outOfBounds = false;

          if (nx < 0 || nx >= imgW) {
            if (tileX)
              nx = (nx % imgW + imgW) % imgW;
            else
              outOfBounds = true;
          }

          if (!outOfBounds && (ny < 0 || ny >= imgH)) {
            if (tileY)
              ny = (ny % imgH + imgH) % imgH;
            else
              outOfBounds = true;
          }

          const bool neighborIsBg = outOfBounds
            ? true
            : isBg(get_pixel_fast<ImageTraits>(src, nx, ny));

          if ((m_place == Place::Outside && !neighborIsBg) ||
              (m_place == Place::Inside && neighborIsBg)) {
            shouldOutline = true;
            break;
          }
        }
      }
    }

    *dst = shouldOutline ? makeOutlineColor(center, target) : center;
  }
}

void OutlineFilter::applyToRgba(FilterManager* filterMgr)
{
  const bool transparentBg = (rgba_geta(m_bgColor) == 0);
  const RgbTraits::pixel_t bg = static_cast<RgbTraits::pixel_t>(m_bgColor);
  const RgbTraits::pixel_t fg = static_cast<RgbTraits::pixel_t>(m_color);

  applyToImage<RgbTraits>(
    filterMgr,
    [transparentBg, bg](RgbTraits::pixel_t p) {
      return transparentBg ? (rgba_geta(p) == 0) : (p == bg);
    },
    [fg](RgbTraits::pixel_t center, Target target) -> RgbTraits::pixel_t {
      return rgba(
        (target & TARGET_RED_CHANNEL)   ? rgba_getr(fg) : rgba_getr(center),
        (target & TARGET_GREEN_CHANNEL) ? rgba_getg(fg) : rgba_getg(center),
        (target & TARGET_BLUE_CHANNEL)  ? rgba_getb(fg) : rgba_getb(center),
        (target & TARGET_ALPHA_CHANNEL) ? rgba_geta(fg) : rgba_geta(center));
    });
}

void OutlineFilter::applyToGrayscale(FilterManager* filterMgr)
{
  const bool transparentBg = (graya_geta(m_bgColor) == 0);
  const GrayscaleTraits::pixel_t bg = static_cast<GrayscaleTraits::pixel_t>(m_bgColor);
  const GrayscaleTraits::pixel_t fg = static_cast<GrayscaleTraits::pixel_t>(m_color);

  applyToImage<GrayscaleTraits>(
    filterMgr,
    [transparentBg, bg](GrayscaleTraits::pixel_t p) {
      return transparentBg ? (graya_geta(p) == 0) : (p == bg);
    },
    [fg](GrayscaleTraits::pixel_t center, Target target) -> GrayscaleTraits::pixel_t {
      return graya(
        (target & TARGET_GRAY_CHANNEL)  ? graya_getv(fg) : graya_getv(center),
        (target & TARGET_ALPHA_CHANNEL) ? graya_geta(fg) : graya_geta(center));
    });
}

void OutlineFilter::applyToIndexed(FilterManager* filterMgr)
{
  const IndexedTraits::pixel_t bg = static_cast<IndexedTraits::pixel_t>(m_bgColor);
  const IndexedTraits::pixel_t fg = static_cast<IndexedTraits::pixel_t>(m_color);

  applyToImage<IndexedTraits>(
    filterMgr,
    [bg](IndexedTraits::pixel_t p) { return p == bg; },
    [fg](IndexedTraits::pixel_t, Target) -> IndexedTraits::pixel_t { return fg; });
}

} // namespace filters

