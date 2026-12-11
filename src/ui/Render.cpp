#include "ui/UnoWindow.h"

#include <FL/Fl_Widget.H>

#include <algorithm>
#include <utility>

void PlaceButton(Fl_Widget* btn, int base_x, int base_y, int base_w, int base_h,
                 double sx, double sy, double scale, int base_font = 14);

void UnoWindow::Render() {
  ClearDynamicShapes();
  hand_hitboxes.clear();
  HideAllButtons();

  switch (state) {
    case ScreenState::Setup:
      RenderSetup();
      break;
    case ScreenState::PassScreen:
      RenderPassScreen();
      break;
    case ScreenState::Playing:
    case ScreenState::ChoosingColor:
      RenderTable();
      break;
    case ScreenState::GameOver:
      RenderGameOver();
      break;
  }

  redraw();
}

void UnoWindow::RenderSetup() {
  const double sx = static_cast<double>(Fl_Widget::w()) / cWindowWidth;
  const double sy = static_cast<double>(Fl_Widget::h()) / cWindowHeight;
  const double scale = std::min(sx, sy);

  auto bg = std::make_unique<Graph_lib::Ellipse>(
      Graph_lib::Point{static_cast<int>(500 * sx), static_cast<int>(125 * sy)},
      static_cast<int>(155 * scale),
      static_cast<int>(80 * scale));
  bg->set_fill_color(Graph_lib::Color::red);
  bg->set_color(Graph_lib::Color::black);
  AddShape(std::move(bg));

  auto title_shadow = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{static_cast<int>(500 * sx - 110 * scale),
                       static_cast<int>(165 * sy)},
      "UNO");
  title_shadow->set_font_size(static_cast<int>(100 * scale));
  title_shadow->set_color(Graph_lib::Color::black);
  AddShape(std::move(title_shadow));

  auto title = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{static_cast<int>(500 * sx - 105 * scale),
                       static_cast<int>(160 * sy)},
      "UNO");
  title->set_font_size(static_cast<int>(100 * scale));
  title->set_color(Graph_lib::Color::yellow);
  AddShape(std::move(title));

  auto human_label = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{static_cast<int>(500 * sx - 50 * scale),
                       static_cast<int>(258 * sy)},
      "Humans: " + std::to_string(human_count));
  human_label->set_font_size(static_cast<int>(22 * scale));
  human_label->set_color(Graph_lib::Color::black);
  AddShape(std::move(human_label));

  auto bot_label = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{static_cast<int>(500 * sx - 35 * scale),
                       static_cast<int>(338 * sy)},
      "Bots: " + std::to_string(bot_count));
  bot_label->set_font_size(static_cast<int>(22 * scale));
  bot_label->set_color(Graph_lib::Color::black);
  AddShape(std::move(bot_label));

  int total = human_count + bot_count;
  auto info = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{static_cast<int>(500 * sx - 115 * scale),
                       static_cast<int>(395 * sy)},
      "Total players: " + std::to_string(total) + " (min " +
          std::to_string(cMinPlayers) + ", max " +
          std::to_string(cMaxPlayers) + ")");
  info->set_font_size(static_cast<int>(16 * scale));
  info->set_color(Graph_lib::Color::black);
  AddShape(std::move(info));

  if (!status_message.empty()) {
    auto msg = std::make_unique<Graph_lib::Text>(
        Graph_lib::Point{static_cast<int>(500 * sx - 170 * scale),
                         static_cast<int>(510 * sy)},
        status_message);
    msg->set_font_size(static_cast<int>(20 * scale));
    msg->set_color(Graph_lib::Color::red);
    AddShape(std::move(msg));
  }

  PlaceButton(child(0), 380, 230, 50, 40, sx, sy, scale, 18);
  PlaceButton(child(1), 570, 230, 50, 40, sx, sy, scale, 18);
  PlaceButton(child(2), 380, 310, 50, 40, sx, sy, scale, 18);
  PlaceButton(child(3), 570, 310, 50, 40, sx, sy, scale, 18);
  PlaceButton(child(4), 410, 420, 180, 50, sx, sy, scale, 16);

  btn_human_minus.show();
  btn_human_plus.show();
  btn_bot_minus.show();
  btn_bot_plus.show();
  btn_start.show();
}

void UnoWindow::RenderPassScreen() {
  const double sx = static_cast<double>(Fl_Widget::w()) / cWindowWidth;
  const double sy = static_cast<double>(Fl_Widget::h()) / cWindowHeight;
  const double scale = std::min(sx, sy);

  const Player& current = game.GetCurrentPlayer();

  auto header = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{static_cast<int>(500 * sx - 150 * scale),
                       static_cast<int>(280 * sy)},
      "Pass device to " + current.GetName());
  header->set_font_size(static_cast<int>(32 * scale));
  header->set_color(Graph_lib::Color::black);
  AddShape(std::move(header));

  auto hint = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{static_cast<int>(500 * sx - 120 * scale),
                       static_cast<int>(330 * sy)},
      "Click the button when you are ready");
  hint->set_font_size(static_cast<int>(18 * scale));
  hint->set_color(Graph_lib::Color::black);
  AddShape(std::move(hint));

  PlaceButton(child(5), 400, 380, 200, 55, sx, sy, scale, 16);
  btn_ready.show();
}

void UnoWindow::RenderTable() {
  const int win_w = Fl_Widget::w();
  const int win_h = Fl_Widget::h();
  const double sx = static_cast<double>(win_w) / cWindowWidth;
  const double sy = static_cast<double>(win_h) / cWindowHeight;
  const double scale = std::min(sx, sy);

  const std::vector<Player>& players = game.GetPlayers();
  std::size_t current_idx = game.GetCurrentPlayerIndex();
  const Player& current = game.GetCurrentPlayer();

  const int margin_x = static_cast<int>(20 * sx);
  const int panel_gap = std::max(4, static_cast<int>(10 * sx));
  const int panel_y = static_cast<int>(15 * sy);
  const int panel_h = static_cast<int>(65 * sy);
  int panel_width = (win_w - 2 * margin_x) / static_cast<int>(players.size());

  for (std::size_t i = 0; i < players.size(); ++i) {
    int px = margin_x + static_cast<int>(i) * panel_width;
    auto box = std::make_unique<Graph_lib::Rectangle>(
        Graph_lib::Point{px, panel_y}, panel_width - panel_gap, panel_h);
    if (i == current_idx) {
      box->set_fill_color(Graph_lib::Color(fl_rgb_color(230, 175, 0)));
      box->set_color(Graph_lib::Color::yellow);
    } else {
      box->set_fill_color(Graph_lib::Color::dark_blue);
      box->set_color(Graph_lib::Color::white);
    }
    AddShape(std::move(box));

    auto name_txt = std::make_unique<Graph_lib::Text>(
        Graph_lib::Point{px + static_cast<int>(10 * scale),
                         panel_y + static_cast<int>(25 * sy)},
        players[i].GetName());
    name_txt->set_font_size(static_cast<int>(16 * scale));
    name_txt->set_color(Graph_lib::Color::white);
    AddShape(std::move(name_txt));

    auto cards_txt = std::make_unique<Graph_lib::Text>(
        Graph_lib::Point{px + static_cast<int>(10 * scale),
                         panel_y + static_cast<int>(50 * sy)},
        "Cards: " + std::to_string(players[i].GetHandSize()));
    cards_txt->set_font_size(static_cast<int>(14 * scale));
    cards_txt->set_color(Graph_lib::Color::white);
    AddShape(std::move(cards_txt));
  }

  std::string dir_str =
      (game.GetDirection() == 1) ? "Direction: Clockwise"
                                 : "Direction: Counter-clockwise";
  auto dir_txt = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{static_cast<int>(30 * sx), static_cast<int>(120 * sy)},
      dir_str);
  dir_txt->set_font_size(static_cast<int>(16 * scale));
  dir_txt->set_color(Graph_lib::Color::black);
  AddShape(std::move(dir_txt));

  const int color_box_size = static_cast<int>(24 * scale);
  auto color_box = std::make_unique<Graph_lib::Rectangle>(
      Graph_lib::Point{static_cast<int>(30 * sx), static_cast<int>(138 * sy)},
      color_box_size, color_box_size);
  color_box->set_fill_color(ToGraphColor(game.GetActiveColor()));
  color_box->set_color(Graph_lib::Color::black);
  AddShape(std::move(color_box));

  auto color_txt = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{static_cast<int>(30 * sx) + color_box_size +
                           static_cast<int>(11 * scale),
                       static_cast<int>(156 * sy)},
      "Active color: " + GetColorName(game.GetActiveColor()));
  color_txt->set_font_size(static_cast<int>(16 * scale));
  color_txt->set_color(Graph_lib::Color::black);
  AddShape(std::move(color_txt));

  if (game.GetDrawPenalty() > 0) {
    auto penalty_txt = std::make_unique<Graph_lib::Text>(
        Graph_lib::Point{static_cast<int>(320 * sx),
                         static_cast<int>(155 * sy)},
        "Stack penalty: +" + std::to_string(game.GetDrawPenalty()) +
            " (stack or click Deck)");
    penalty_txt->set_font_size(static_cast<int>(20 * scale));
    penalty_txt->set_color(Graph_lib::Color::red);
    AddShape(std::move(penalty_txt));
  }

  if (!status_message.empty()) {
    auto status_txt = std::make_unique<Graph_lib::Text>(
        Graph_lib::Point{static_cast<int>(320 * sx),
                         static_cast<int>(195 * sy)},
        status_message);
    status_txt->set_font_size(static_cast<int>(18 * scale));
    status_txt->set_color(Graph_lib::Color::black);
    AddShape(std::move(status_txt));
  }

  const int card_w = static_cast<int>(cCardWidth * scale);
  const int card_h = static_cast<int>(cCardHeight * scale);
  const int deck_x = static_cast<int>(cDeckX * sx);
  const int deck_y = static_cast<int>(cDeckY * sy);

  DrawCardBack(deck_x, deck_y);

  auto deck_count = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{deck_x + static_cast<int>(10 * scale),
                       deck_y + card_h + static_cast<int>(22 * scale)},
      "Deck: " + std::to_string(game.GetDeckSize()));
  deck_count->set_font_size(static_cast<int>(16 * scale));
  deck_count->set_color(Graph_lib::Color::black);
  AddShape(std::move(deck_count));

  DrawCard(static_cast<int>(cDiscardX * sx), static_cast<int>(cDiscardY * sy),
           game.GetTopCard(), false);

  if (state == ScreenState::ChoosingColor) {
    auto prompt = std::make_unique<Graph_lib::Text>(
        Graph_lib::Point{static_cast<int>(410 * sx),
                         static_cast<int>(500 * sy)},
        "Choose active color:");
    prompt->set_font_size(static_cast<int>(22 * scale));
    prompt->set_color(Graph_lib::Color::black);
    AddShape(std::move(prompt));

    PlaceButton(child(7), 275, 415, 100, 45, sx, sy, scale, 15);
    PlaceButton(child(8), 390, 415, 100, 45, sx, sy, scale, 15);
    PlaceButton(child(9), 505, 415, 100, 45, sx, sy, scale, 15);
    PlaceButton(child(10), 620, 415, 100, 45, sx, sy, scale, 15);

    btn_red.show();
    btn_green.show();
    btn_yellow.show();
    btn_blue.show();
  }

  if (!current.IsBot()) {
    const std::vector<Card>& hand = current.GetHand();
    std::size_t count = hand.size();
    if (count > 0) {
      int max_span = win_w - static_cast<int>(80 * sx);
      int step = card_w + static_cast<int>(10 * scale);
      if (count > 1) {
        int fit_step = (max_span - card_w) / static_cast<int>(count - 1);
        step = std::min(step, std::max(static_cast<int>(25 * scale), fit_step));
      }
      int total_width = card_w + step * static_cast<int>(count - 1);
      int start_x = (win_w - total_width) / 2;

      for (std::size_t i = 0; i < count; ++i) {
        bool playable =
            (state == ScreenState::Playing) && game.CanPlayCard(i);
        int card_x = start_x + static_cast<int>(i) * step;
        int card_y = playable ? static_cast<int>(490 * sy)
                              : static_cast<int>(515 * sy);

        DrawCard(card_x, card_y, hand[i], playable);

        hand_hitboxes.push_back({card_x, card_y, card_w, card_h, i});
      }
    }

    if (state == ScreenState::Playing && game.HasDrawnThisTurn()) {
      PlaceButton(child(6), 700, 285, 140, 45, sx, sy, scale, 15);
      btn_pass.show();
    }
  } else {
    auto bot_txt = std::make_unique<Graph_lib::Text>(
        Graph_lib::Point{static_cast<int>(380 * sx),
                         static_cast<int>(560 * sy)},
        current.GetName() + " is making a move...");
    bot_txt->set_font_size(static_cast<int>(22 * scale));
    bot_txt->set_color(Graph_lib::Color::black);
    AddShape(std::move(bot_txt));
  }
}

void UnoWindow::RenderGameOver() {
  const double sx = static_cast<double>(Fl_Widget::w()) / cWindowWidth;
  const double sy = static_cast<double>(Fl_Widget::h()) / cWindowHeight;
  const double scale = std::min(sx, sy);

  auto title = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{static_cast<int>(500 * sx - 110 * scale),
                       static_cast<int>(230 * sy)},
      "Game Over!");
  title->set_font_size(static_cast<int>(44 * scale));
  title->set_color(Graph_lib::Color::red);
  AddShape(std::move(title));

  auto winner_txt = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{static_cast<int>(500 * sx - 110 * scale),
                       static_cast<int>(310 * sy)},
      "Winner: " + game.GetWinner().GetName());
  winner_txt->set_font_size(static_cast<int>(32 * scale));
  winner_txt->set_color(Graph_lib::Color::black);
  AddShape(std::move(winner_txt));

  PlaceButton(child(11), 330, 400, 150, 50, sx, sy, scale, 16);
  PlaceButton(child(12), 520, 400, 150, 50, sx, sy, scale, 16);

  btn_play_again.show();
  btn_menu.show();
}