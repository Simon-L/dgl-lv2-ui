#include <cstdio>
#include <cstring>
#include <lv2/core/lv2.h>
#include <lv2/ui/ui.h>

#define AMP_UI_URI "http://lv2plug.in/plugins/eg-amp#ui"

#include "Application.hpp"
#include "Base.hpp"
#include "Color.hpp"
#include "Geometry.hpp"
#include "StandaloneWindow.hpp"
#include "dpf/distrho/DistrhoUtils.hpp"

struct AmpUiWindow : public StandaloneWindow
{
  AmpUiWindow(Application& app) : StandaloneWindow(app) {
    done();
  }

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

struct AmpUi : public IdleCallback {
  LV2UI_Descriptor desc;
  LV2UI_Write_Function write;
  LV2UI_Controller controller;
  Application app;
  AmpUiWindow* win;

  void idleCallback() override {
    win->repaint();
  }

  AmpUi(const LV2UI_Descriptor *desc, LV2UI_Write_Function write, LV2UI_Controller controller) {
    win = new AmpUiWindow(app);
    win->setSize(1280, 720);
    win->setTitle("Hello DGL Window!");
    win->addIdleCallback(this);
    win->show();
  }
};

static LV2UI_Handle
instantiate (const struct LV2UI_Descriptor *descriptor, const char *plugin_uri, const char *bundle_path, LV2UI_Write_Function write_function, LV2UI_Controller controller, LV2UI_Widget *widget, const LV2_Feature *const *features) {
  std::printf("uri: %s\n", plugin_uri);
  std::printf("bundle: %s\n", bundle_path);

  auto ui = new AmpUi(descriptor, write_function, controller);
  *widget = (void*)ui->win->getNativeWindowHandle();
  return ui;
}

void
cleanup (LV2UI_Handle ui) {
  AmpUi* _ui = reinterpret_cast<AmpUi*>(ui);
  _ui->win->hide();
  _ui->app.quit();
  delete _ui;
}

static int
ui_idle(LV2UI_Handle handle)
{
  std::printf("Idling\n");
  AmpUi* _ui = reinterpret_cast<AmpUi*>(handle);
  _ui->idleCallback();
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

  if (!std::strcmp(uri, LV2_UI__idleInterface)) {
    return &idle;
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