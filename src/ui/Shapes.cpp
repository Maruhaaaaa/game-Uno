#include "ui/UnoWindow.h"

#include <algorithm>
#include <utility>

void UnoWindow::HideAllButtons() {
  btn_human_minus.hide();
  btn_human_plus.hide();
  btn_bot_minus.hide();
  btn_bot_plus.hide();
  btn_start.hide();
  btn_ready.hide();
  btn_pass.hide();
  btn_red.hide();
  btn_green.hide();
  btn_yellow.hide();
  btn_blue.hide();
  btn_play_again.hide();
  btn_menu.hide();
}

void UnoWindow::ClearDynamicShapes() {
  for (std::unique_ptr<Graph_lib::Shape>& shape : dynamic_shapes) {
    detach(*shape);
  }
  dynamic_shapes.clear();
}

void UnoWindow::AddShape(std::unique_ptr<Graph_lib::Shape> shape) {
  attach(*shape);
  dynamic_shapes.push_back(std::move(shape));
}

void UnoWindow::DrawCard(int x, int y, const Card& card, bool playable) {
  const double scale =
      std::min(static_cast<double>(Fl_Widget::w()) / cWindowWidth,
               static_cast<double>(Fl_Widget::h()) / cWindowHeight);
  const int card_w = static_cast<int>(cCardWidth * scale);
  const int card_h = static_cast<int>(cCardHeight * scale);
  const int pad = std::max(3, static_cast<int>(6 * scale));

  auto outer = std::make_unique<Graph_lib::Rectangle>(
      Graph_lib::Point{x, y}, card_w, card_h);
  outer->set_fill_color(Graph_lib::Color::white);
  outer->set_color(playable ? Graph_lib::Color::green
                            : Graph_lib::Color::black);
  AddShape(std::move(outer));

  Graph_lib::Color card_color = ToGraphColor(card.getColor());
  auto inner = std::make_unique<Graph_lib::Rectangle>(
      Graph_lib::Point{x + pad, y + pad}, card_w - 2 * pad, card_h - 2 * pad);
  inner->set_fill_color(card_color);
  inner->set_color(card_color);
  AddShape(std::move(inner));

  auto oval = std::make_unique<Graph_lib::Ellipse>(
      Graph_lib::Point{x + card_w / 2, y + card_h / 2},
      static_cast<int>(34 * scale),
      static_cast<int>(48 * scale));
  oval->set_fill_color(Graph_lib::Color::white);
  oval->set_color(Graph_lib::Color::white);
  AddShape(std::move(oval));

  std::string label = GetCardLabel(card);

  Graph_lib::Color center_text_color = card_color;
  if (card.getColor() == Color::Yellow) {
    center_text_color = Graph_lib::Color(fl_rgb_color(230, 175, 0));
  } else if (card.getColor() == Color::Green) {
    center_text_color = Graph_lib::Color::dark_green;
  }

  int font_size = 34;
  int offset_x = 40;
  int offset_y = 87;
  if (label.size() == 2) {
    font_size = 30;
    offset_x = 31;
    offset_y = 86;
  } else if (label.size() == 3) {
    font_size = 22;
    offset_x = 28;
    offset_y = 83;
  } else if (label.size() >= 4) {
    font_size = 20;
    offset_x = 25;
    offset_y = 82;
  }

  auto center_txt = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{x + static_cast<int>(offset_x * scale),
                       y + static_cast<int>(offset_y * scale)},
      label);
  center_txt->set_font_size(std::max(10, static_cast<int>(font_size * scale)));
  center_txt->set_color(center_text_color);
  AddShape(std::move(center_txt));

  Graph_lib::Color corner_color = (card.getColor() == Color::Yellow || card.getColor() == Color::Green)
                                      ? Graph_lib::Color::black
                                      : Graph_lib::Color::white;

  const int corner_font = std::max(8, static_cast<int>(14 * scale));
  auto top_left = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{x + static_cast<int>(11 * scale),
                       y + static_cast<int>(24 * scale)},
      label);
  top_left->set_font_size(corner_font);
  top_left->set_color(corner_color);
  AddShape(std::move(top_left));

  int br_x = x + card_w -
             static_cast<int>((14 + static_cast<int>(label.size()) * 8) * scale);
  auto bottom_right = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{br_x, y + card_h - static_cast<int>(12 * scale)}, label);
  bottom_right->set_font_size(corner_font);
  bottom_right->set_color(corner_color);
  AddShape(std::move(bottom_right));
}

void UnoWindow::DrawCardBack(int x, int y) {
  const double scale =
      std::min(static_cast<double>(Fl_Widget::w()) / cWindowWidth,
               static_cast<double>(Fl_Widget::h()) / cWindowHeight);
  const int card_w = static_cast<int>(cCardWidth * scale);
  const int card_h = static_cast<int>(cCardHeight * scale);
  const int pad = std::max(3, static_cast<int>(6 * scale));

  auto outer = std::make_unique<Graph_lib::Rectangle>(
      Graph_lib::Point{x, y}, card_w, card_h);
  outer->set_fill_color(Graph_lib::Color::white);
  outer->set_color(Graph_lib::Color::black);
  AddShape(std::move(outer));

  auto inner = std::make_unique<Graph_lib::Rectangle>(
      Graph_lib::Point{x + pad, y + pad}, card_w - 2 * pad, card_h - 2 * pad);
  inner->set_fill_color(Graph_lib::Color::black);
  inner->set_color(Graph_lib::Color::black);
  AddShape(std::move(inner));

  auto oval = std::make_unique<Graph_lib::Ellipse>(
      Graph_lib::Point{x + card_w / 2, y + card_h / 2},
      static_cast<int>(34 * scale),
      static_cast<int>(48 * scale));
  oval->set_fill_color(Graph_lib::Color::red);
  oval->set_color(Graph_lib::Color::red);
  AddShape(std::move(oval));

  auto logo = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{x + static_cast<int>(23 * scale),
                       y + static_cast<int>(83 * scale)},
      "UNO");
  logo->set_font_size(std::max(10, static_cast<int>(25 * scale)));
  logo->set_color(Graph_lib::Color::yellow);
  AddShape(std::move(logo));
}

std::string UnoWindow::GetCardLabel(const Card& card) const {
  switch (card.getValue()) {
    case Value::Zero:
      return "0";
    case Value::One:
      return "1";
    case Value::Two:
      return "2";
    case Value::Three:
      return "3";
    case Value::Four:
      return "4";
    case Value::Five:
      return "5";
    case Value::Six:
      return "6";
    case Value::Seven:
      return "7";
    case Value::Eight:
      return "8";
    case Value::Nine:
      return "9";
    case Value::Skip:
      return "SKIP";
    case Value::Reverse:
      return "REV";
    case Value::Plus_Two:
      return "+2";
    case Value::Wild_Change_Color:
      return "WILD";
    case Value::Wild_Plus_Four:
      return "+4";
  }
  return "?";
}

std::string UnoWindow::GetColorName(Color color) const {
  switch (color) {
    case Color::Red:
      return "Red";
    case Color::Green:
      return "Green";
    case Color::Yellow:
      return "Yellow";
    case Color::Blue:
      return "Blue";
    case Color::Wild:
      return "Wild";
  }
  return "Unknown";
}

Graph_lib::Color UnoWindow::ToGraphColor(Color color) const {
  switch (color) {
    case Color::Red:
      return Graph_lib::Color::red;
    case Color::Green:
      return Graph_lib::Color::green;
    case Color::Yellow:
      return Graph_lib::Color::yellow;
    case Color::Blue:
      return Graph_lib::Color::blue;
    case Color::Wild:
      return Graph_lib::Color::black;
  }
  return Graph_lib::Color::white;
}