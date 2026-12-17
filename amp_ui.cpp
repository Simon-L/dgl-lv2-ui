#include <cstdio>
#include <cstring>
#include <memory>
#include <optional>
#include <lv2/core/lv2.h>
#include <lv2/ui/ui.h>

#define AMP_UI_URI "http://lv2plug.in/plugins/eg-amp#ui"

#include "Application.hpp"
#include "Color.hpp"
#include "StandaloneWindow.hpp"

static constexpr const uint kInitialWidth = 1280;
static constexpr const uint kInitialHeight = 720;

struct AmpUiWindow : public StandaloneWindow
{
  using StandaloneWindow::StandaloneWindow;

  LV2UI_Write_Function write;
  LV2UI_Controller controller;

  int n = 1;
  void onDisplay() override {
    const GraphicsContext& ctx(getGraphicsContext());
    for (int i = 0; i < 16; i++) {
      float x = std::rand()/(float)RAND_MAX * (float)getWidth();
      float y = (std::rand()/(float)RAND_MAX * (float)getHeight());
      uint8_t cr = (uint8_t)(std::rand()/(float)RAND_MAX * 255);
      uint8_t cg = (uint8_t)(std::rand()/(float)RAND_MAX * 255);
      uint8_t cb = (uint8_t)(std::rand()/(float)RAND_MAX * 255);
      Rectangle<int> r(x, y, 50, 50);
      Color(cr, cg, cb).setFor(ctx);
      r.draw(ctx);
    }
    d_stdout("%d", n);
  }

  bool onMotion(const MotionEvent& e) override {
    d_stdout("%f %f", e.pos.getX(), e.pos.getY());
    return true;
  }
};

class AmpUi : public IdleCallback {
  Application app;
  std::unique_ptr<AmpUiWindow> win;

  void idleCallback() override {
    win->repaint();
  }

public:
  AmpUi(LV2UI_Write_Function write, LV2UI_Controller controller, const void* parent, std::optional<float> scaleFactorOpt) {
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
    win->setTitle("Hello DGL Window!");
    win->addIdleCallback(this);
    win->done();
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
  std::printf("bundle: %s\n", bundle_path);

  const void* parent = nullptr;
  std::optional<float> scaleFactorOpt;

  for (uint32_t i = 0; features[i] != nullptr; ++i) {
    if (std::strcmp(features[i]->URI, LV2_UI__parent) == 0) {
      parent = features[i]->data;
    }
    else if (std::strcmp(features[i]->URI, LV2_UI__scaleFactor) == 0) {
      scaleFactorOpt.emplace(*static_cast<const float*>(features[i]->data));
    }
  }

  AmpUi* ui = new AmpUi(write_function, controller, parent, scaleFactorOpt);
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
  std::printf("Idling\n");
  static_cast<AmpUi*>(handle)->idle();
  return 0;
}

static int
ui_show(LV2UI_Handle handle)
{
  std::printf("Showing\n");
  static_cast<AmpUi*>(handle)->show();
  return 0;
}

static int
ui_hide(LV2UI_Handle handle)
{
  std::printf("Hiding\n");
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
  std::printf("port event\n");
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

  return NULL;
}

static const LV2UI_Descriptor descriptor = {AMP_UI_URI,
                                            instantiate,
                                            cleanup,
                                            NULL,
                                            extension_data};

LV2_SYMBOL_EXPORT const LV2UI_Descriptor*
lv2ui_descriptor(uint32_t index)
{
  return index == 0 ? &descriptor : NULL;
}
