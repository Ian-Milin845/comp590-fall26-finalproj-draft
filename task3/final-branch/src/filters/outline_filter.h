// LibreSprite
// Copyright (C) 2026  LibreSprite contributors
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License version 2 as
// published by the Free Software Foundation.

#pragma once

#include "doc/color.h"
#include "filters/filter.h"
#include "filters/tiled_mode.h"

namespace filters {

  class OutlineFilter : public Filter {
  public:
    enum class Place {
      Outside,
      Inside,
    };

    // 9-bit mask over the 3x3 neighborhood:
    //   0 1 2
    //   3 4 5   (bit 4 is center pixel)
    //   6 7 8
    enum class Matrix : int {
      None       = 0x000,
      Circle     = 0x0AA, // 4-way orthogonal (N, W, E, S)
      Square     = 0x1EF, // 8-way (orthogonal + diagonals)
      Horizontal = 0x028, // W, E
      Vertical   = 0x082, // N, S
    };

    OutlineFilter();

    void setPlace(Place place) { m_place = place; }
    void setMatrix(Matrix matrix) { m_matrix = matrix; }
    void setTiledMode(TiledMode tiledMode) { m_tiledMode = tiledMode; }
    void setColor(doc::color_t color) { m_color = color; }
    void setBgColor(doc::color_t bgColor) { m_bgColor = bgColor; }

    Place getPlace() const { return m_place; }
    Matrix getMatrix() const { return m_matrix; }
    TiledMode getTiledMode() const { return m_tiledMode; }
    doc::color_t getColor() const { return m_color; }
    doc::color_t getBgColor() const { return m_bgColor; }

    // Filter implementation
    const char* getName() override;
    void applyToRgba(FilterManager* filterMgr) override;
    void applyToGrayscale(FilterManager* filterMgr) override;
    void applyToIndexed(FilterManager* filterMgr) override;

  private:
    template<typename ImageTraits, typename IsBgFunc, typename MakeColorFunc>
    void applyToImage(FilterManager* filterMgr,
                      IsBgFunc isBg,
                      MakeColorFunc makeOutlineColor);

    Place m_place;
    Matrix m_matrix;
    TiledMode m_tiledMode;
    doc::color_t m_color;
    doc::color_t m_bgColor;
  };

} // namespace filters

