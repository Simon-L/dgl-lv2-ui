#include "Geometry.hpp"
#include "Image.hpp"
#include "dpf/distrho/DistrhoUtils.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <memory>
#include <optional>
#include <lv2/core/lv2.h>
#include <lv2/ui/ui.h>

#include "thorvg_panel.h"

#define AMP_UI_URI "https://hannesbraun.net/ns/lv2/airwindows/galactic#ui"

struct LV2_Parameter {
    float def, min, max;
    const char* symbol;
    const char* name;
    float value;
    int index = -1;

    void setValue(float value) { this->value = value; }
    float getValue() { return value; }
    void setIndex(int idx) { index = idx; }
};

LV2_Parameter* portMap[512];

namespace airwindows_lv2::galactic {
int plugin_parameters_count = 5;
LV2_Parameter plugin_parameters[5] = {
	LV2_Parameter{0.500000, 0.000000, 1.000000, "replace", "Replace"},
	LV2_Parameter{0.500000, 0.000000, 1.000000, "brightness", "Brightness"},
	LV2_Parameter{0.500000, 0.000000, 1.000000, "detune", "Detune"},
	LV2_Parameter{1.000000, 0.000000, 1.000000, "bigness", "Bigness"},
	LV2_Parameter{1.000000, 0.000000, 1.000000, "drywet", "Dry/Wet"},
};
} // airwindows_lv2::galactic

using namespace airwindows_lv2::galactic;

#include "Application.hpp"
#include "Color.hpp"
#include "StandaloneWindow.hpp"

static constexpr const uint kInitialWidth = 640;
static constexpr const uint kInitialHeight = 480;

static std::string gBundle_path;

struct AmpUiWindow : public StandaloneWindow
{
  using StandaloneWindow::StandaloneWindow;

  LV2UI_Write_Function write;
  LV2UI_Controller controller;

  ThorvgPanelWidget* panel;
  void init() {
    std::vector<std::string> ids = {"replace","brightness","detune","bigness","drywet"};
    panel = new ThorvgPanelWidget(this, gBundle_path + "/res/drawing11.svg", ids);
  }

  void onDisplay() override {
    const GraphicsContext& ctx(getGraphicsContext());
    panel->draw(ctx);
  }
};

struct UI_Features {
  LV2UI_Port_Map* portMap;
  LV2UI_Port_Subscribe* portSubscribe;
};

class AmpUi : public IdleCallback, WriteCallback {
  Application app;
  std::unique_ptr<AmpUiWindow> win;
  LV2UI_Write_Function write;
  LV2UI_Controller controller;
  
  void idleCallback() override {
    win->repaint();
  }
  
public:
  UI_Features features;
  AmpUi(LV2UI_Write_Function write, LV2UI_Controller controller, const void* parent, std::optional<float> scaleFactorOpt, UI_Features features) : features(features), write(write), controller(controller) {
    float scaleFactor = scaleFactorOpt.value_or(1.f);
    uint width = d_roundToUnsignedInt(kInitialWidth * scaleFactor);
    uint height = d_roundToUnsignedInt(kInitialHeight * scaleFactor);

    if (parent != nullptr)
    {
      win.reset(new AmpUiWindow(app, reinterpret_cast<uintptr_t>(parent), width, height, scaleFactor, false));
    }
    else
    {
      win.reset(new AmpUiWindow(app));

      // if window has no parent (floating, non-embed) and no scale factor is provided, use the one from desktop
      if (! scaleFactorOpt.has_value())
      {
        if (scaleFactor = win->getScaleFactor(); d_isNotEqual(scaleFactor, 1.f))
        {
          width = d_roundToUnsignedInt(kInitialWidth * scaleFactor);
          height = d_roundToUnsignedInt(kInitialHeight * scaleFactor);
        }
      }

      win->setSize(width, height);
    }

    win->write = write;
    win->controller = controller;
    win->addIdleCallback(this);
    win->init();
    win->done();

    std::fill_n(&portMap[0], 512, nullptr);
    for (int i = 0; i < plugin_parameters_count; i++) {
      auto idx = features.portMap->port_index(features.portMap->handle, plugin_parameters[i].symbol);
      plugin_parameters[i].setIndex(idx);
      portMap[idx] = &plugin_parameters[i];
    }

    win->panel->setWriteCallback(this);
  }

  LV2UI_Widget getLV2Widget() const noexcept
  {
    return reinterpret_cast<LV2UI_Widget>(win->getNativeWindowHandle());
  }

  void idle()
  {
    app.idle();
  }

  void show()
  {
    win->show();
  }

  void hide()
  {
    win->hide();
  }

  void writeCB(const char* sym, float value) override {
    write(controller, features.portMap->port_index(features.portMap->handle, sym), sizeof(float), 0, &value);
  }

  void control_event(uint port_index, float value) {
    if (portMap[port_index]) {
      portMap[port_index]->setValue(value);
      win->panel->setKnobValue(portMap[port_index]->symbol, value);
    }
  }
};

static LV2UI_Handle
instantiate (const struct LV2UI_Descriptor *descriptor,
             const char *plugin_uri,
             const char *bundle_path,
             LV2UI_Write_Function write_function,
             LV2UI_Controller controller,
             LV2UI_Widget *widget,
             const LV2_Feature *const *features) {
  std::printf("uri: %s\n", plugin_uri);
  gBundle_path = bundle_path;
  std::printf("bundle: %s\n", gBundle_path.c_str());

  const void* parent = nullptr;
  std::optional<float> scaleFactorOpt;

  UI_Features _features{ nullptr, nullptr };

  for (uint32_t i = 0; features[i] != nullptr; ++i) {
    d_stdout("instantiate with feature %s", features[i]->URI);
    if (std::strcmp(features[i]->URI, LV2_UI__parent) == 0) {
      parent = features[i]->data;
    } else if (std::strcmp(features[i]->URI, LV2_UI__portMap) == 0) {
      d_stdout("%s %p", features[i]->URI, features[i]->data);
      if (features[i]->data) {
        _features.portMap = static_cast<LV2UI_Port_Map*>(features[i]->data);
      }
    } else if (strcmp(features[i]->URI, LV2_UI__portSubscribe) == 0) {
      d_stdout("%s %p", features[i]->URI, features[i]->data);
      if (features[i]->data) {
        _features.portSubscribe = static_cast<LV2UI_Port_Subscribe*>(features[i]->data);
      }
    } else if (std::strcmp(features[i]->URI, LV2_UI__scaleFactor) == 0) {
      scaleFactorOpt.emplace(*static_cast<const float*>(features[i]->data));
    }
  }
  AmpUi* ui = new AmpUi(write_function, controller, parent, scaleFactorOpt, _features);
  *widget = ui->getLV2Widget();
  return ui;
}

void
cleanup (LV2UI_Handle ui) {
  delete static_cast<AmpUi*>(ui);
}

static int
ui_idle(LV2UI_Handle handle)
{
  // std::printf("Idling\n");
  auto ui = static_cast<AmpUi*>(handle);
  ui->idle();
  return 0;
}

static int
ui_show(LV2UI_Handle handle)
{
  static_cast<AmpUi*>(handle)->show();
  return 0;
}

static int
ui_hide(LV2UI_Handle handle)
{
  static_cast<AmpUi*>(handle)->hide();
  return 0;
}

static void
port_event(LV2UI_Handle handle,
           uint32_t     port_index,
           uint32_t     buffer_size,
           uint32_t     format,
           const void*  buffer)
{
  if (format == 0) {
    const float* value = reinterpret_cast<const float*>(buffer);
    std::printf("port event %d %lu %d %p -> %f\n", port_index, buffer_size / sizeof(float), format, buffer, *value);
    static_cast<AmpUi*>(handle)->control_event(port_index, *value);
  }
}

static const void*
extension_data(const char* uri)
{
  static const LV2UI_Idle_Interface idle = {ui_idle};
  static const LV2UI_Show_Interface show = {ui_show, ui_hide};

  if (!std::strcmp(uri, LV2_UI__idleInterface)) {
    return &idle;
  }
  if (!std::strcmp(uri, LV2_UI__showInterface)) {
    return &show;
  }
  d_stdout("unsupported extension data uri %s", uri);
  return NULL;
}

static const LV2UI_Descriptor descriptor = {AMP_UI_URI,
                                            instantiate,
                                            cleanup,
                                            port_event,
                                            extension_data};

LV2_SYMBOL_EXPORT const LV2UI_Descriptor*
lv2ui_descriptor(uint32_t index)
{
  return index == 0 ? &descriptor : NULL;
}
