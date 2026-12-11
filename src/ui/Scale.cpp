#include <FL/Fl.H>
#include <FL/Fl_Widget.H>

#include <algorithm>

namespace {
bool g_pending_resize = false;

class ResizeWatcher : public Fl_Widget {
 public:
  ResizeWatcher(int x, int y, int w, int h, Fl_Widget* owner_widget)
      : Fl_Widget(x, y, w, h, ""),
        owner_widget_(owner_widget),
        last_w_(w),
        last_h_(h) {}

  void draw() override {}

  void resize(int x, int y, int w, int h) override {
    Fl_Widget::resize(x, y, w, h);
    if (w != last_w_ || h != last_h_) {
      last_w_ = w;
      last_h_ = h;
      g_pending_resize = true;
      Fl::remove_timeout(OnResizeTimeout, owner_widget_);
      Fl::add_timeout(0.0, OnResizeTimeout, owner_widget_);
    }
  }

  static void OnResizeTimeout(void* userdata) {
    static_cast<Fl_Widget*>(userdata)->handle(0);
  }

 private:
  Fl_Widget* owner_widget_;
  int last_w_;
  int last_h_;
};
}  // namespace

Fl_Widget* CreateResizeWatcher(int x, int y, int w, int h,
                               Fl_Widget* owner_widget) {
  return new ResizeWatcher(x, y, w, h, owner_widget);
}

void RemoveResizeTimeout(Fl_Widget* owner_widget) {
  Fl::remove_timeout(ResizeWatcher::OnResizeTimeout, owner_widget);
}

bool ConsumePendingResize() {
  if (!g_pending_resize) {
    return false;
  }
  g_pending_resize = false;
  return true;
}

void PlaceButton(Fl_Widget* btn, int base_x, int base_y, int base_w, int base_h,
                 double sx, double sy, double scale, int base_font) {
  if (btn == nullptr) {
    return;
  }
  btn->resize(static_cast<int>(base_x * sx),
              static_cast<int>(base_y * sy),
              static_cast<int>(base_w * sx),
              static_cast<int>(base_h * sy));
  btn->labelsize(std::max(10, static_cast<int>(base_font * scale)));
}