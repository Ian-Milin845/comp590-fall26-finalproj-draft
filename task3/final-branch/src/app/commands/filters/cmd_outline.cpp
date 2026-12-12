// LibreSprite
// Copyright (C) 2026  LibreSprite contributors
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License version 2 as
// published by the Free Software Foundation.

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "app/app.h"
#include "app/color.h"
#include "app/color_utils.h"
#include "app/commands/command.h"
#include "app/commands/filters/filter_manager_impl.h"
#include "app/commands/filters/filter_window.h"
#include "app/context.h"
#include "app/find_widget.h"
#include "app/ini_file.h"
#include "app/load_widget.h"
#include "app/pref/preferences.h"
#include "app/ui/color_bar.h"
#include "app/ui/color_button.h"
#include "base/bind.h"
#include "doc/layer.h"
#include "doc/mask.h"
#include "doc/site.h"
#include "filters/outline_filter.h"
#include "ui/combobox.h"
#include "ui/widget.h"

#include <memory>

namespace app {

using namespace filters;

static const char* ConfigSection = "Outline";

namespace {

int matrixToComboIndex(OutlineFilter::Matrix matrix)
{
  switch (matrix) {
    case OutlineFilter::Matrix::Circle:     return 0;
    case OutlineFilter::Matrix::Square:     return 1;
    case OutlineFilter::Matrix::Horizontal: return 2;
    case OutlineFilter::Matrix::Vertical:   return 3;
    default:                                return 0;
  }
}

OutlineFilter::Matrix comboIndexToMatrix(int index)
{
  switch (index) {
    case 0:  return OutlineFilter::Matrix::Circle;
    case 1:  return OutlineFilter::Matrix::Square;
    case 2:  return OutlineFilter::Matrix::Horizontal;
    case 3:  return OutlineFilter::Matrix::Vertical;
    default: return OutlineFilter::Matrix::Circle;
  }
}

} // anonymous namespace

class OutlineFilterWrapper : public OutlineFilter {
public:
  explicit OutlineFilterWrapper(doc::Layer* layer)
    : m_layer(layer)
  {
  }

  void setAppColor(const app::Color& color)
  {
    m_appColor = color;
    if (m_layer)
      OutlineFilter::setColor(color_utils::color_for_layer(color, m_layer));
  }

  app::Color getAppColor() const { return m_appColor; }

private:
  doc::Layer* m_layer;
  app::Color m_appColor;
};

class OutlineWindow : public FilterWindow {
public:
  OutlineWindow(OutlineFilterWrapper& filter, FilterManagerImpl& filterMgr)
    : FilterWindow("Outline", ConfigSection, &filterMgr,
                   WithChannelsSelector,
                   WithTiledCheckBox,
                   filter.getTiledMode())
    , m_filter(filter)
    , m_controlsWidget(app::load_widget<ui::Widget>("outline.xml", "controls"))
    , m_colorButton(app::find_widget<ColorButton>(m_controlsWidget.get(), "color"))
    , m_placeCombo(app::find_widget<ui::ComboBox>(m_controlsWidget.get(), "place"))
    , m_matrixCombo(app::find_widget<ui::ComboBox>(m_controlsWidget.get(), "matrix"))
  {
    getContainer()->addChild(m_controlsWidget.get());

    m_placeCombo->addItem("Outside");
    m_placeCombo->addItem("Inside");
    m_placeCombo->setSelectedItemIndex(
      m_filter.getPlace() == OutlineFilter::Place::Inside ? 1 : 0);

    m_matrixCombo->addItem("Circle (4-way)");
    m_matrixCombo->addItem("Square (8-way)");
    m_matrixCombo->addItem("Horizontal");
    m_matrixCombo->addItem("Vertical");
    m_matrixCombo->setSelectedItemIndex(matrixToComboIndex(m_filter.getMatrix()));

    m_colorButton->setColor(m_filter.getAppColor());

    m_colorButton->Change.connect(&OutlineWindow::onColorChange, this);
    m_placeCombo->Change.connect(&OutlineWindow::onPlaceChange, this);
    m_matrixCombo->Change.connect(&OutlineWindow::onMatrixChange, this);
  }

private:
  void onColorChange(const app::Color& color)
  {
    m_filter.setAppColor(color);
    restartPreview();
  }

  void onPlaceChange()
  {
    m_filter.setPlace(
      m_placeCombo->getSelectedItemIndex() == 1
        ? OutlineFilter::Place::Inside
        : OutlineFilter::Place::Outside);
    restartPreview();
  }

  void onMatrixChange()
  {
    m_filter.setMatrix(comboIndexToMatrix(m_matrixCombo->getSelectedItemIndex()));
    restartPreview();
  }

  void setupTiledMode(TiledMode tiledMode) override
  {
    m_filter.setTiledMode(tiledMode);
  }

  OutlineFilterWrapper& m_filter;
  std::unique_ptr<ui::Widget> m_controlsWidget;
  ColorButton* m_colorButton;
  ui::ComboBox* m_placeCombo;
  ui::ComboBox* m_matrixCombo;
};

class OutlineCommand : public Command {
public:
  OutlineCommand();
  Command* clone() const override { return new OutlineCommand(*this); }

protected:
  bool onEnabled(Context* context) override;
  void onExecute(Context* context) override;
};

OutlineCommand::OutlineCommand()
  : Command("Outline",
            "Outline",
            CmdRecordableFlag)
{
}

bool OutlineCommand::onEnabled(Context* context)
{
  return context->checkFlags(ContextFlags::ActiveDocumentIsWritable |
                             ContextFlags::HasActiveSprite);
}

void OutlineCommand::onExecute(Context* context)
{
  if (!App::instance()->isGui())
    return;

  doc::Site site = context->activeSite();
  if (!site.layer())
    return;

  DocumentPreferences& docPref = Preferences::instance()
    .document(context->activeDocument());

  OutlineFilterWrapper filter(site.layer());
  filter.setTiledMode(static_cast<filters::TiledMode>(docPref.tiled.mode()));
  filter.setAppColor(
    get_config_color(ConfigSection, "Color", ColorBar::instance()->getFgColor()));

  int savedPlace = get_config_int(ConfigSection, "Place", 0);
  filter.setPlace(savedPlace == 1
                  ? OutlineFilter::Place::Inside
                  : OutlineFilter::Place::Outside);

  int savedMatrix = get_config_int(ConfigSection, "Matrix", 0);
  filter.setMatrix(comboIndexToMatrix(savedMatrix));

  app::Color bgColor = (site.layer()->isBackground()
                        ? ColorBar::instance()->getBgColor()
                        : app::Color::fromMask());
  filter.setBgColor(color_utils::color_for_layer(bgColor, site.layer()));

  FilterManagerImpl filterMgr(context, &filter);
  filterMgr.setTarget(TARGET_RED_CHANNEL |
                      TARGET_GREEN_CHANNEL |
                      TARGET_BLUE_CHANNEL |
                      TARGET_GRAY_CHANNEL |
                      TARGET_ALPHA_CHANNEL |
                      TARGET_INDEX_CHANNEL);

  OutlineWindow window(filter, filterMgr);
  if (window.doModal()) {
    set_config_color(ConfigSection, "Color", filter.getAppColor());
    set_config_int(ConfigSection, "Place",
                   filter.getPlace() == OutlineFilter::Place::Inside ? 1 : 0);
    set_config_int(ConfigSection, "Matrix",
                   matrixToComboIndex(filter.getMatrix()));
  }
}

Command* CommandFactory::createOutlineCommand()
{
  return new OutlineCommand;
}

} // namespace app

