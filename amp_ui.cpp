#include <cstdio>
#include <cstring>
#include <lv2/core/lv2.h>
#include <lv2/ui/ui.h>

#define AMP_UI_URI "http://lv2plug.in/plugins/eg-amp#ui"

struct MyAmpUi {
  LV2UI_Descriptor desc;
  LV2UI_Write_Function write;
  LV2UI_Controller controller;

  MyAmpUi(const LV2UI_Descriptor *desc, LV2UI_Write_Function write, LV2UI_Controller controller) {

  }
};

static LV2UI_Handle
instantiate (const struct LV2UI_Descriptor *descriptor, const char *plugin_uri, const char *bundle_path, LV2UI_Write_Function write_function, LV2UI_Controller controller, LV2UI_Widget *widget, const LV2_Feature *const *features) {
  std::printf("uri: %s\n", plugin_uri);
  std::printf("bundle: %s\n", bundle_path);

  auto ui = new MyAmpUi(descriptor, write_function, controller);
  return ui;
}

void
cleanup (LV2UI_Handle ui) {
  delete (MyAmpUi*)ui;
}

static int
ui_idle(LV2UI_Handle handle)
{
  // std::printf("Idling\n");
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