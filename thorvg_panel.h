#include <map>
#include <memory>
#include "EventHandlers.hpp"
#include "Image.hpp"
#include "SubWidget.hpp"
#include "dpf/distrho/DistrhoUtils.hpp"
#include "thorvg-1/thorvg.h"

struct WriteCallback {
  virtual void writeCB(const char* sym, float value) = 0;
};

static tvg::Point centerOf(tvg::Paint* p) {
  tvg::Point pt4[4];
  p->bounds(pt4);
  return tvg::Point(pt4[0].x + (pt4[2].x - pt4[0].x)/2,
                    pt4[0].y + (pt4[2].y - pt4[0].y)/2);
}

static tvg::Result rotatePaint(tvg::Paint* p, float degree) {
    auto c = centerOf(p);
    auto ret = p->translate(-c.x, -c.y);
    ret = p->rotate(degree);
    c = centerOf(p);
    ret = p->translate(-c.x, -c.y );
    return ret;
}

struct Thorvg_Panel {
  struct Ctx { tvg::Accessor* acc; std::vector<std::pair<tvg::Paint*, std::string>>* items; };
  std::vector<std::pair<tvg::Paint*, std::string>> items;
  std::map<std::string, tvg::Paint*> items_map;
  std::unique_ptr<tvg::Accessor> acc;
  tvg::SwCanvas* canvas;
  tvg::Paint* tgt;

  tvg::Picture* picture;
  float w, h;
  char* buffer;
  float rot = 0;
  
  Thorvg_Panel() {
    tvg::Initializer::init(2);

    picture = tvg::Picture::gen();
    picture->accessible = true;
  }
  
  tvg::Result load(const char* filename) {
    tvg::Result r;
    r = picture->load(filename);
    picture->size(&w, &h);
    buffer = new char[((int)w * (int)h * sizeof(uint32_t))];
    canvas = tvg::SwCanvas::gen();
    canvas->target((uint32_t*)buffer, w, w, h, tvg::ColorSpace::ARGB8888);
    r = canvas->add(picture);

    auto acc = std::unique_ptr<tvg::Accessor>(tvg::Accessor::gen());
    Ctx ctx{acc.get(), &items};
    acc->set(picture, [](const tvg::Paint* p, void* d) -> bool {
        auto* c = static_cast<Ctx*>(d);
        if (auto* name = c->acc->name(p->id)) {  // original SVG id, if any
            c->items->push_back({const_cast<tvg::Paint*>(p), name});
        }
        return true;
    }, &ctx);
  
    for (auto& i : items) {
      items_map[i.second] = i.first;
    }
    uds();
    return r;
  }
  
  void uds() {
    auto m = picture->transform();
    picture->transform(m);
    canvas->update();
    canvas->draw();
    canvas->sync();
  }

};

struct KnobBehaviour : public DGL::SubWidget, DGL::KnobEventHandler {
  std::string id;
  KnobBehaviour(DGL::SubWidget* top, float x, float y, float w, float h, std::string id) : DGL::KnobEventHandler(this), DGL::SubWidget(top), id(id) {
    setOrientation(KnobEventHandler::Orientation::Vertical);
    setSize(static_cast<uint>(w), static_cast<uint>(h));
    setAbsolutePos(static_cast<int>(x), static_cast<int>(y));
    setValue(0.0);
  }

  bool onMouse(const MouseEvent& ev) override
  {
    return KnobEventHandler::mouseEvent(ev);
  }
  bool onMotion(const MotionEvent& ev) override
  {
    return KnobEventHandler::motionEvent(ev);
  }
};

struct ThorvgPanelWidget : public DGL::SubWidget,
                DGL::KnobEventHandler::Callback
{
  Thorvg_Panel tvgp;
  DGL::Image img;
  std::vector<KnobBehaviour*> knobs;
  std::map<std::string, KnobBehaviour*> knobs_map;
  WriteCallback* write;
  
  ThorvgPanelWidget(DGL::TopLevelWidget* top, std::string filename, std::vector<std::string> knobs_ids) : DGL::SubWidget(top) {
    tvgp.load(filename.c_str());
    img = DGL::Image(tvgp.buffer, tvgp.w, tvgp.h, kImageFormatBGRA);
    setSize(tvgp.w, tvgp.h);
    setAbsolutePos(0,0);
    for (auto& id : knobs_ids) {
      if (tvgp.items_map[id]) {
        auto item = tvgp.items_map[id];
        float x, y, w, h;
        item->bounds(&x, &y, &w, &h);
        rotatePaint(item, -150.0);
        d_stdout("found SVG element matching knob %s at x=%.3f y=%.3f w=%.3f h=%.3f ", id.c_str(), x, y, w, h);
        auto k = new KnobBehaviour(this, x, y, w, h, id);
        k->setCallback(this);
        knobs.push_back(k);
        knobs_map[id] = k;
      }
    }
    tvgp.uds();
  }

  void setWriteCallback(WriteCallback* w) {
    write = w;
  }

  void setKnobValue(std::string id, float value) {
    if (tvgp.items_map[id]) {
      rotatePaint(tvgp.items_map[id], -150 + (value * 300));
      tvgp.uds();
      knobs_map[id]->setValue(value);
      if (write) write->writeCB(id.c_str(), value);
    }
  }

  void draw(const GraphicsContext& ctx) {
    img.loadFromMemory(tvgp.buffer, tvgp.w, tvgp.h, kImageFormatBGRA);
    img.drawAt(ctx, Point<int>(0,0));
  }

  void knobDragStarted(SubWidget* widget) override {
    auto k = static_cast<KnobBehaviour*>(widget);
    if (k)
      d_stdout("%s drag start", k->id.c_str());
  }
  void knobDragFinished(SubWidget* widget) override {
    auto k = static_cast<KnobBehaviour*>(widget);
    if (k)
      d_stdout("%s drag finished", k->id.c_str());
  }
  void knobValueChanged(SubWidget* widget, float value) override {
    auto k = static_cast<KnobBehaviour*>(widget);
    if (k) {
      d_stdout("%s %f drag value changed", k->id.c_str(), value);
      setKnobValue(k->id, value);
    }
  }

};