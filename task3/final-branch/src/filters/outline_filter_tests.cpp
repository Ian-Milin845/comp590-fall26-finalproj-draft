// LibreSprite
// Copyright (C) 2026  LibreSprite contributors
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License version 2 as
// published by the Free Software Foundation.

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <gtest/gtest.h>

#include "doc/color.h"
#include "doc/image.h"
#include "doc/primitives.h"
#include "filters/filter_manager.h"
#include "filters/outline_filter.h"

#include <functional>
#include <memory>

using namespace doc;
using namespace filters;

namespace {

class TestFilterManager : public FilterManager {
public:
  using SkipPredicate = std::function<bool(int, int)>;

  TestFilterManager(const Image* src,
                    Image* dst,
                    Target target = TARGET_ALL_CHANNELS,
                    SkipPredicate skipFn = nullptr)
    : m_src(src)
    , m_dst(dst)
    , m_target(target)
    , m_skipFn(std::move(skipFn))
    , m_x(0)
    , m_y(0)
    , m_curX(0)
    , m_width(src->width())
  {
  }

  void apply(Filter& filter)
  {
    for (m_y = 0; m_y < m_src->height(); ++m_y) {
      m_curX = m_x;
      switch (m_src->pixelFormat()) {
        case IMAGE_RGB:       filter.applyToRgba(this); break;
        case IMAGE_GRAYSCALE: filter.applyToGrayscale(this); break;
        case IMAGE_INDEXED:   filter.applyToIndexed(this); break;
        default:              FAIL() << "Unsupported pixel format"; break;
      }
    }
  }

  const void* getSourceAddress() override { return m_src->getPixelAddress(m_x, m_y); }
  void* getDestinationAddress() override { return m_dst->getPixelAddress(m_x, m_y); }
  int getWidth() override { return m_width; }
  Target getTarget() override { return m_target; }
  FilterIndexedData* getIndexedData() override { return nullptr; }

  bool skipPixel() override
  {
    bool skip = m_skipFn ? m_skipFn(m_curX, m_y) : false;
    ++m_curX;
    return skip;
  }

  const Image* getSourceImage() override { return m_src; }
  int x() override { return m_x; }
  int y() override { return m_y; }

private:
  const Image* m_src;
  Image* m_dst;
  Target m_target;
  SkipPredicate m_skipFn;
  int m_x;
  int m_y;
  int m_curX;
  int m_width;
};

std::unique_ptr<Image> runFilter(const Image* src,
                                 OutlineFilter& filter,
                                 Target target = TARGET_ALL_CHANNELS,
                                 TestFilterManager::SkipPredicate skipFn = nullptr)
{
  std::unique_ptr<Image> dst(Image::createCopy(src));
  TestFilterManager mgr(src, dst.get(), target, std::move(skipFn));
  mgr.apply(filter);
  return dst;
}

} // namespace

TEST(OutlineFilter, OutsideCircleSinglePixelRgba)
{
  const color_t tr = rgba(0, 0, 0, 0);
  const color_t fg = rgba(255, 0, 0, 255);
  const color_t out = rgba(0, 0, 0, 255);

  std::unique_ptr<Image> src(Image::create(IMAGE_RGB, 5, 5));
  clear_image(src.get(), tr);
  put_pixel(src.get(), 2, 2, fg);

  OutlineFilter filter;
  filter.setPlace(OutlineFilter::Place::Outside);
  filter.setMatrix(OutlineFilter::Matrix::Circle);
  filter.setColor(out);
  filter.setBgColor(tr);

  auto dst = runFilter(src.get(), filter);

  const color_t expected[5][5] = {
    { tr,  tr,  tr,  tr,  tr },
    { tr,  tr,  out, tr,  tr },
    { tr,  out, fg,  out, tr },
    { tr,  tr,  out, tr,  tr },
    { tr,  tr,  tr,  tr,  tr },
  };

  for (int y = 0; y < 5; ++y)
    for (int x = 0; x < 5; ++x)
      EXPECT_EQ(expected[y][x], get_pixel(dst.get(), x, y)) << "at (" << x << "," << y << ")";
}

TEST(OutlineFilter, OutsideSquareSinglePixelRgba)
{
  const color_t tr = rgba(0, 0, 0, 0);
  const color_t fg = rgba(0, 255, 0, 255);
  const color_t out = rgba(255, 255, 255, 255);

  std::unique_ptr<Image> src(Image::create(IMAGE_RGB, 5, 5));
  clear_image(src.get(), tr);
  put_pixel(src.get(), 2, 2, fg);

  OutlineFilter filter;
  filter.setPlace(OutlineFilter::Place::Outside);
  filter.setMatrix(OutlineFilter::Matrix::Square);
  filter.setColor(out);
  filter.setBgColor(tr);

  auto dst = runFilter(src.get(), filter);

  const color_t expected[5][5] = {
    { tr, tr,  tr,  tr,  tr },
    { tr, out, out, out, tr },
    { tr, out, fg,  out, tr },
    { tr, out, out, out, tr },
    { tr, tr,  tr,  tr,  tr },
  };

  for (int y = 0; y < 5; ++y)
    for (int x = 0; x < 5; ++x)
      EXPECT_EQ(expected[y][x], get_pixel(dst.get(), x, y)) << "at (" << x << "," << y << ")";
}

TEST(OutlineFilter, OutsideHorizontalAndVerticalRgba)
{
  const color_t tr = rgba(0, 0, 0, 0);
  const color_t fg = rgba(10, 20, 30, 255);
  const color_t out = rgba(200, 100, 50, 255);

  std::unique_ptr<Image> src(Image::create(IMAGE_RGB, 5, 5));
  clear_image(src.get(), tr);
  put_pixel(src.get(), 2, 2, fg);

  OutlineFilter filter;
  filter.setPlace(OutlineFilter::Place::Outside);
  filter.setColor(out);
  filter.setBgColor(tr);

  filter.setMatrix(OutlineFilter::Matrix::Horizontal);
  auto horiz = runFilter(src.get(), filter);
  EXPECT_EQ(out, get_pixel(horiz.get(), 1, 2));
  EXPECT_EQ(out, get_pixel(horiz.get(), 3, 2));
  EXPECT_EQ(tr,  get_pixel(horiz.get(), 2, 1));
  EXPECT_EQ(tr,  get_pixel(horiz.get(), 2, 3));
  EXPECT_EQ(fg,  get_pixel(horiz.get(), 2, 2));

  filter.setMatrix(OutlineFilter::Matrix::Vertical);
  auto vert = runFilter(src.get(), filter);
  EXPECT_EQ(out, get_pixel(vert.get(), 2, 1));
  EXPECT_EQ(out, get_pixel(vert.get(), 2, 3));
  EXPECT_EQ(tr,  get_pixel(vert.get(), 1, 2));
  EXPECT_EQ(tr,  get_pixel(vert.get(), 3, 2));
  EXPECT_EQ(fg,  get_pixel(vert.get(), 2, 2));
}

TEST(OutlineFilter, InsideConcaveCornerDistinguishesCircleAndSquare)
{
  const color_t tr = rgba(0, 0, 0, 0);
  const color_t fg = rgba(255, 0, 0, 255);
  const color_t out = rgba(0, 0, 255, 255);

  // 3x3 block at (1..3, 1..3) with bottom-right corner (3,3) removed.
  // Center (2,2) has a diagonal transparent neighbor at (3,3) but all 4
  // orthogonal neighbors are foreground.
  std::unique_ptr<Image> src(Image::create(IMAGE_RGB, 5, 5));
  clear_image(src.get(), tr);
  for (int y = 1; y <= 3; ++y)
    for (int x = 1; x <= 3; ++x)
      put_pixel(src.get(), x, y, fg);
  put_pixel(src.get(), 3, 3, tr);

  OutlineFilter filter;
  filter.setPlace(OutlineFilter::Place::Inside);
  filter.setColor(out);
  filter.setBgColor(tr);

  filter.setMatrix(OutlineFilter::Matrix::Circle);
  auto circleDst = runFilter(src.get(), filter);
  EXPECT_EQ(fg,  get_pixel(circleDst.get(), 2, 2)); // center untouched in 4-way
  EXPECT_EQ(out, get_pixel(circleDst.get(), 1, 1));
  EXPECT_EQ(out, get_pixel(circleDst.get(), 3, 2));
  EXPECT_EQ(tr,  get_pixel(circleDst.get(), 3, 3)); // background stays transparent

  filter.setMatrix(OutlineFilter::Matrix::Square);
  auto squareDst = runFilter(src.get(), filter);
  EXPECT_EQ(out, get_pixel(squareDst.get(), 2, 2)); // center outlined via diagonal (3,3)
  EXPECT_EQ(tr,  get_pixel(squareDst.get(), 3, 3));
}

TEST(OutlineFilter, InsideOutlinesCanvasBordersWhenNotTiled)
{
  const color_t tr = rgba(0, 0, 0, 0);
  const color_t fg = rgba(100, 150, 200, 255);
  const color_t out = rgba(0, 0, 0, 255);

  std::unique_ptr<Image> src(Image::create(IMAGE_RGB, 3, 3));
  clear_image(src.get(), fg);

  OutlineFilter filter;
  filter.setPlace(OutlineFilter::Place::Inside);
  filter.setMatrix(OutlineFilter::Matrix::Circle);
  filter.setTiledMode(TiledMode::NONE);
  filter.setColor(out);
  filter.setBgColor(tr);

  auto dst = runFilter(src.get(), filter);

  for (int y = 0; y < 3; ++y) {
    for (int x = 0; x < 3; ++x) {
      color_t expected = (x == 1 && y == 1) ? fg : out;
      EXPECT_EQ(expected, get_pixel(dst.get(), x, y)) << "at (" << x << "," << y << ")";
    }
  }
}

TEST(OutlineFilter, TiledModeWrapsOutsideOutline)
{
  const color_t tr = rgba(0, 0, 0, 0);
  const color_t fg = rgba(255, 0, 0, 255);
  const color_t out = rgba(0, 255, 0, 255);

  std::unique_ptr<Image> src(Image::create(IMAGE_RGB, 4, 4));
  clear_image(src.get(), tr);
  put_pixel(src.get(), 0, 0, fg);

  OutlineFilter filter;
  filter.setPlace(OutlineFilter::Place::Outside);
  filter.setMatrix(OutlineFilter::Matrix::Circle);
  filter.setTiledMode(TiledMode::BOTH);
  filter.setColor(out);
  filter.setBgColor(tr);

  auto dst = runFilter(src.get(), filter);

  EXPECT_EQ(fg,  get_pixel(dst.get(), 0, 0));
  EXPECT_EQ(out, get_pixel(dst.get(), 1, 0));
  EXPECT_EQ(out, get_pixel(dst.get(), 0, 1));
  EXPECT_EQ(out, get_pixel(dst.get(), 3, 0)); // wrapped left
  EXPECT_EQ(out, get_pixel(dst.get(), 0, 3)); // wrapped top
  EXPECT_EQ(tr,  get_pixel(dst.get(), 1, 1));
  EXPECT_EQ(tr,  get_pixel(dst.get(), 3, 3));
}

TEST(OutlineFilter, OpaqueBackgroundLayerPreservesAlphaWhenLocked)
{
  const color_t bg = rgba(255, 255, 255, 255);
  const color_t fg = rgba(255, 0, 0, 255);
  const color_t semiOut = rgba(0, 0, 0, 128);
  const color_t opaqueOut = rgba(0, 0, 0, 255);

  std::unique_ptr<Image> src(Image::create(IMAGE_RGB, 5, 5));
  clear_image(src.get(), bg);
  put_pixel(src.get(), 2, 2, fg);

  OutlineFilter filter;
  filter.setPlace(OutlineFilter::Place::Outside);
  filter.setMatrix(OutlineFilter::Matrix::Circle);
  filter.setColor(semiOut);
  filter.setBgColor(bg);

  Target bgLayerTarget = TARGET_ALL_CHANNELS & ~TARGET_ALPHA_CHANNEL;
  auto dst = runFilter(src.get(), filter, bgLayerTarget);

  EXPECT_EQ(fg,        get_pixel(dst.get(), 2, 2));
  EXPECT_EQ(opaqueOut, get_pixel(dst.get(), 2, 1));
  EXPECT_EQ(opaqueOut, get_pixel(dst.get(), 1, 2));
  EXPECT_EQ(opaqueOut, get_pixel(dst.get(), 3, 2));
  EXPECT_EQ(opaqueOut, get_pixel(dst.get(), 2, 3));
  EXPECT_EQ(bg,        get_pixel(dst.get(), 1, 1));
}

TEST(OutlineFilter, GrayscaleOutsideAndHiddenRgbAlphaZero)
{
  const color_t trClean = graya(0, 0);
  const color_t trDirty = graya(200, 0); // alpha 0 with non-zero gray value
  const color_t fg = graya(128, 255);
  const color_t out = graya(255, 255);

  std::unique_ptr<Image> src(Image::create(IMAGE_GRAYSCALE, 5, 5));
  clear_image(src.get(), trDirty);
  put_pixel(src.get(), 2, 2, fg);

  OutlineFilter filter;
  filter.setPlace(OutlineFilter::Place::Outside);
  filter.setMatrix(OutlineFilter::Matrix::Circle);
  filter.setColor(out);
  filter.setBgColor(trClean);

  auto dst = runFilter(src.get(), filter);

  EXPECT_EQ(fg,      get_pixel(dst.get(), 2, 2));
  EXPECT_EQ(out,     get_pixel(dst.get(), 2, 1));
  EXPECT_EQ(out,     get_pixel(dst.get(), 1, 2));
  EXPECT_EQ(out,     get_pixel(dst.get(), 3, 2));
  EXPECT_EQ(out,     get_pixel(dst.get(), 2, 3));
  EXPECT_EQ(trDirty, get_pixel(dst.get(), 0, 0));
}

TEST(OutlineFilter, IndexedNonZeroMaskColor)
{
  const color_t bgIdx = 5;
  const color_t fgIdx = 2;
  const color_t outIdx = 7;

  std::unique_ptr<Image> src(Image::create(IMAGE_INDEXED, 5, 5));
  clear_image(src.get(), bgIdx);
  put_pixel(src.get(), 2, 2, fgIdx);

  OutlineFilter filter;
  filter.setPlace(OutlineFilter::Place::Outside);
  filter.setMatrix(OutlineFilter::Matrix::Circle);
  filter.setColor(outIdx);
  filter.setBgColor(bgIdx);

  auto dst = runFilter(src.get(), filter);

  EXPECT_EQ(fgIdx,  get_pixel(dst.get(), 2, 2));
  EXPECT_EQ(outIdx, get_pixel(dst.get(), 2, 1));
  EXPECT_EQ(outIdx, get_pixel(dst.get(), 1, 2));
  EXPECT_EQ(outIdx, get_pixel(dst.get(), 3, 2));
  EXPECT_EQ(outIdx, get_pixel(dst.get(), 2, 3));
  EXPECT_EQ(bgIdx,  get_pixel(dst.get(), 1, 1));
}

TEST(OutlineFilter, SelectionMaskSkipsUnselectedPixels)
{
  const color_t tr = rgba(0, 0, 0, 0);
  const color_t fg = rgba(255, 0, 0, 255);
  const color_t out = rgba(0, 0, 0, 255);

  std::unique_ptr<Image> src(Image::create(IMAGE_RGB, 5, 5));
  clear_image(src.get(), tr);
  put_pixel(src.get(), 2, 2, fg);

  OutlineFilter filter;
  filter.setPlace(OutlineFilter::Place::Outside);
  filter.setMatrix(OutlineFilter::Matrix::Circle);
  filter.setColor(out);
  filter.setBgColor(tr);

  // Skip everything with x < 2
  auto dst = runFilter(src.get(), filter, TARGET_ALL_CHANNELS,
                       [](int x, int) { return x < 2; });

  EXPECT_EQ(tr,  get_pixel(dst.get(), 1, 2)); // skipped despite being adjacent to (2,2)
  EXPECT_EQ(out, get_pixel(dst.get(), 3, 2));
  EXPECT_EQ(out, get_pixel(dst.get(), 2, 1));
  EXPECT_EQ(out, get_pixel(dst.get(), 2, 3));
  EXPECT_EQ(fg,  get_pixel(dst.get(), 2, 2));
}

int main(int argc, char** argv)
{
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
