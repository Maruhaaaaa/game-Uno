#include "ui/UnoWindow.h"

#include <FL/Fl_Widget.H>

#include <algorithm>
#include <utility>

namespace {
UnoWindow& GetWindow(Graph_lib::Address w) {
  return *static_cast<UnoWindow*>(static_cast<Fl_Widget*>(w)->window());
}
}

UnoWindow::UnoWindow()
    : Graph_lib::Window({100, 100}, cWindowWidth, cWindowHeight, "UNO"),
      state(ScreenState::Setup),
      human_count(1),
      bot_count(1),
      pending_wild_index(-1),
      status_message(""),
      btn_human_minus({380, 230}, 50, 40, "-", CbHumanMinus),
      btn_human_plus({570, 230}, 50, 40, "+", CbHumanPlus),
      btn_bot_minus({380, 310}, 50, 40, "-", CbBotMinus),
      btn_bot_plus({570, 310}, 50, 40, "+", CbBotPlus),
      btn_start({410, 420}, 180, 50, "Start Game", CbStart),
      btn_ready({400, 380}, 200, 55, "I'm Ready", CbReady),
      btn_pass({700, 285}, 140, 45, "Pass Turn", CbPass),
      btn_red({275, 415}, 100, 45, "Red", CbRed),
      btn_green({390, 415}, 100, 45, "Green", CbGreen),
      btn_yellow({505, 415}, 100, 45, "Yellow", CbYellow),
      btn_blue({620, 415}, 100, 45, "Blue", CbBlue),
      btn_play_again({330, 400}, 150, 50, "Play Again", CbPlayAgain),
      btn_menu({520, 400}, 150, 50, "Main Menu", CbMenu) {
  color(FL_LIGHT1);

  attach(btn_human_minus);
  attach(btn_human_plus);
  attach(btn_bot_minus);
  attach(btn_bot_plus);
  attach(btn_start);
  attach(btn_ready);
  attach(btn_pass);
  attach(btn_red);
  attach(btn_green);
  attach(btn_yellow);
  attach(btn_blue);
  attach(btn_play_again);
  attach(btn_menu);

  Render();
}

UnoWindow::~UnoWindow() {
  Fl::remove_timeout(CbBotTimer, this);
  ClearDynamicShapes();
}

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
  auto outer = std::make_unique<Graph_lib::Rectangle>(
      Graph_lib::Point{x, y}, cCardWidth, cCardHeight);
  outer->set_fill_color(Graph_lib::Color::white);
  outer->set_color(playable ? Graph_lib::Color::yellow
                            : Graph_lib::Color::black);
  AddShape(std::move(outer));

  Graph_lib::Color card_color = ToGraphColor(card.getColor());
  auto inner = std::make_unique<Graph_lib::Rectangle>(
      Graph_lib::Point{x + 6, y + 6}, cCardWidth - 12, cCardHeight - 12);
  inner->set_fill_color(card_color);
  inner->set_color(card_color);
  AddShape(std::move(inner));

  auto oval = std::make_unique<Graph_lib::Ellipse>(
      Graph_lib::Point{x + cCardWidth / 2, y + cCardHeight / 2}, 34, 48);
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
  int text_x = x + 40;
  int text_y = y + 87;
  if (label.size() == 2) {
    font_size = 30;
    text_x = x + 31;
    text_y = y + 86;
  } else if (label.size() == 3) {
    font_size = 22;
    text_x = x + 28;
    text_y = y + 83;
  } else if (label.size() >= 4) {
    font_size = 20;
    text_x = x + 25;
    text_y = y + 82;
  }

  auto center_txt = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{text_x, text_y}, label);
  center_txt->set_font_size(font_size);
  center_txt->set_color(center_text_color);
  AddShape(std::move(center_txt));

  Graph_lib::Color corner_color = (card.getColor() == Color::Yellow)
                                      ? Graph_lib::Color::black
                                      : Graph_lib::Color::white;

  auto top_left = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{x + 11, y + 24}, label);
  top_left->set_font_size(14);
  top_left->set_color(corner_color);
  AddShape(std::move(top_left));

  int br_x = x + cCardWidth - 14 - static_cast<int>(label.size()) * 8;
  auto bottom_right = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{br_x, y + cCardHeight - 12}, label);
  bottom_right->set_font_size(14);
  bottom_right->set_color(corner_color);
  AddShape(std::move(bottom_right));
}

void UnoWindow::DrawCardBack(int x, int y) {
  auto outer = std::make_unique<Graph_lib::Rectangle>(
      Graph_lib::Point{x, y}, cCardWidth, cCardHeight);
  outer->set_fill_color(Graph_lib::Color::white);
  outer->set_color(Graph_lib::Color::black);
  AddShape(std::move(outer));

  auto inner = std::make_unique<Graph_lib::Rectangle>(
      Graph_lib::Point{x + 6, y + 6}, cCardWidth - 12, cCardHeight - 12);
  inner->set_fill_color(Graph_lib::Color::black);
  inner->set_color(Graph_lib::Color::black);
  AddShape(std::move(inner));

  auto oval = std::make_unique<Graph_lib::Ellipse>(
      Graph_lib::Point{x + cCardWidth / 2, y + cCardHeight / 2}, 34, 48);
  oval->set_fill_color(Graph_lib::Color::red);
  oval->set_color(Graph_lib::Color::red);
  AddShape(std::move(oval));

  auto logo = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{x + 23, y + 83}, "UNO");
  logo->set_font_size(25);
  logo->set_color(Graph_lib::Color::yellow);
  AddShape(std::move(logo));
}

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
  auto bg = std::make_unique<Graph_lib::Ellipse>(
    Graph_lib::Point{500, 125}, 155, 80);
  bg->set_fill_color(Graph_lib::Color::red);
  bg->set_color(Graph_lib::Color::black);
  AddShape(std::move(bg));

  auto title_shadow = std::make_unique<Graph_lib::Text>(Graph_lib::Point{390, 165},
                                                 "UNO");
  title_shadow ->set_font_size(100);
  title_shadow ->set_color(Graph_lib::Color::black);
  AddShape(std::move(title_shadow));

  auto title = std::make_unique<Graph_lib::Text>(Graph_lib::Point{395, 160},
                                                 "UNO");
  title->set_font_size(100);
  title->set_color(Graph_lib::Color::yellow);
  AddShape(std::move(title));
  

  auto human_label = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{450, 258},
      "Humans: " + std::to_string(human_count));
  human_label->set_font_size(22);
  human_label->set_color(Graph_lib::Color::black);
  AddShape(std::move(human_label));

  auto bot_label = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{465, 338},
      "Bots: " + std::to_string(bot_count));
  bot_label->set_font_size(22);
  bot_label->set_color(Graph_lib::Color::black);
  AddShape(std::move(bot_label));

  int total = human_count + bot_count;
  auto info = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{385, 395},
      "Total players: " + std::to_string(total) + " (min " +
          std::to_string(cMinPlayers) + ", max " +
          std::to_string(cMaxPlayers) + ")");
  info->set_font_size(16);
  info->set_color(Graph_lib::Color::black);
  AddShape(std::move(info));

  if (!status_message.empty()) {
    auto msg = std::make_unique<Graph_lib::Text>(Graph_lib::Point{330, 510},
                                                 status_message);
    msg->set_font_size(20);
    msg->set_color(Graph_lib::Color::red);
    AddShape(std::move(msg));
  }

  btn_human_minus.show();
  btn_human_plus.show();
  btn_bot_minus.show();
  btn_bot_plus.show();
  btn_start.show();
}

void UnoWindow::RenderPassScreen() {
  const Player& current = game.GetCurrentPlayer();

  auto header = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{350, 280}, "Pass device to " + current.GetName());
  header->set_font_size(32);
  header->set_color(Graph_lib::Color::black);
  AddShape(std::move(header));

  auto hint = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{380, 330}, "Click the button when you are ready");
  hint->set_font_size(18);
  hint->set_color(Graph_lib::Color::black);
  AddShape(std::move(hint));

  btn_ready.show();
}

void UnoWindow::RenderTable() {
  const std::vector<Player>& players = game.GetPlayers();
  std::size_t current_idx = game.GetCurrentPlayerIndex();
  const Player& current = game.GetCurrentPlayer();

  int panel_width = (cWindowWidth - 40) / static_cast<int>(players.size());
  for (std::size_t i = 0; i < players.size(); ++i) {
    int px = 20 + static_cast<int>(i) * panel_width;
    auto box = std::make_unique<Graph_lib::Rectangle>(
        Graph_lib::Point{px, 15}, panel_width - 10, 65);
    if (i == current_idx) {
      box->set_fill_color(Graph_lib::Color(fl_rgb_color(230, 175, 0)));
      box->set_color(Graph_lib::Color::yellow);
    } else {
      box->set_fill_color(Graph_lib::Color::dark_blue);
      box->set_color(Graph_lib::Color::white);
    }
    AddShape(std::move(box));

    auto name_txt = std::make_unique<Graph_lib::Text>(
        Graph_lib::Point{px + 10, 40}, players[i].GetName());
    name_txt->set_font_size(16);
    name_txt->set_color(Graph_lib::Color::white);
    AddShape(std::move(name_txt));

    auto cards_txt = std::make_unique<Graph_lib::Text>(
        Graph_lib::Point{px + 10, 65},
        "Cards: " + std::to_string(players[i].GetHandSize()));
    cards_txt->set_font_size(14);
    cards_txt->set_color(Graph_lib::Color::white);
    AddShape(std::move(cards_txt));
  }

  std::string dir_str =
      (game.GetDirection() == 1) ? "Direction: Clockwise"
                                 : "Direction: Counter-clockwise";
  auto dir_txt =
      std::make_unique<Graph_lib::Text>(Graph_lib::Point{30, 120}, dir_str);
  dir_txt->set_font_size(16);
  dir_txt->set_color(Graph_lib::Color::black);
  AddShape(std::move(dir_txt));

  auto color_box = std::make_unique<Graph_lib::Rectangle>(
      Graph_lib::Point{30, 138}, 24, 24);
  color_box->set_fill_color(ToGraphColor(game.GetActiveColor()));
  color_box->set_color(Graph_lib::Color::black);
  AddShape(std::move(color_box));

  auto color_txt = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{65, 156},
      "Active color: " + GetColorName(game.GetActiveColor()));
  color_txt->set_font_size(16);
  color_txt->set_color(Graph_lib::Color::black);
  AddShape(std::move(color_txt));

  if (game.GetDrawPenalty() > 0) {
    auto penalty_txt = std::make_unique<Graph_lib::Text>(
        Graph_lib::Point{320, 155},
        "Stack penalty: +" + std::to_string(game.GetDrawPenalty()) +
            " (stack or click Deck)");
    penalty_txt->set_font_size(20);
    penalty_txt->set_color(Graph_lib::Color::red);
    AddShape(std::move(penalty_txt));
  }

  if (!status_message.empty()) {
    auto status_txt = std::make_unique<Graph_lib::Text>(
        Graph_lib::Point{320, 195}, status_message);
    status_txt->set_font_size(18);
    status_txt->set_color(Graph_lib::Color::black);
    AddShape(std::move(status_txt));
  }

  DrawCardBack(cDeckX, cDeckY);

  auto deck_count = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{cDeckX + 10, cDeckY + cCardHeight + 22},
      "Deck: " + std::to_string(game.GetDeckSize()));
  deck_count->set_font_size(16);
  deck_count->set_color(Graph_lib::Color::black);
  AddShape(std::move(deck_count));

  DrawCard(cDiscardX, cDiscardY, game.GetTopCard(), false);

  if (state == ScreenState::ChoosingColor) {
    auto prompt = std::make_unique<Graph_lib::Text>(
        Graph_lib::Point{410, 500}, "Choose active color:");
    prompt->set_font_size(22);
    prompt->set_color(Graph_lib::Color::black);
    AddShape(std::move(prompt));

    btn_red.show();
    btn_green.show();
    btn_yellow.show();
    btn_blue.show();
  }

  if (!current.IsBot()) {
    const std::vector<Card>& hand = current.GetHand();
    std::size_t count = hand.size();
    if (count > 0) {
      int max_span = cWindowWidth - 80;
      int step = cCardWidth + 10;
      if (count > 1) {
        int fit_step = (max_span - cCardWidth) / static_cast<int>(count - 1);
        step = std::min(step, std::max(25, fit_step));
      }
      int total_width = cCardWidth + step * static_cast<int>(count - 1);
      int start_x = (cWindowWidth - total_width) / 2;

      for (std::size_t i = 0; i < count; ++i) {
        bool playable =
            (state == ScreenState::Playing) && game.CanPlayCard(i);
        int card_x = start_x + static_cast<int>(i) * step;
        int card_y = playable ? 490 : 515;

        DrawCard(card_x, card_y, hand[i], playable);

        hand_hitboxes.push_back(
            {card_x, card_y, cCardWidth, cCardHeight, i});
      }
    }

    if (state == ScreenState::Playing && game.HasDrawnThisTurn()) {
      btn_pass.show();
    }
  } else {
    auto bot_txt = std::make_unique<Graph_lib::Text>(
        Graph_lib::Point{380, 560},
        current.GetName() + " is making a move...");
    bot_txt->set_font_size(22);
    bot_txt->set_color(Graph_lib::Color::black);
    AddShape(std::move(bot_txt));
  }
}

void UnoWindow::RenderGameOver() {
  auto title = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{390, 230}, "Game Over!");
  title->set_font_size(44);
  title->set_color(Graph_lib::Color::red);
  AddShape(std::move(title));

  auto winner_txt = std::make_unique<Graph_lib::Text>(
      Graph_lib::Point{390, 310},
      "Winner: " + game.GetWinner().GetName());
  winner_txt->set_font_size(32);
  winner_txt->set_color(Graph_lib::Color::black);
  AddShape(std::move(winner_txt));

  btn_play_again.show();
  btn_menu.show();
}

void UnoWindow::AdvanceTurnState() {
  Fl::remove_timeout(CbBotTimer, this);

  if (game.IsFinished()) {
    state = ScreenState::GameOver;
    Render();
    return;
  }

  if (game.GetCurrentPlayer().IsBot()) {
    state = ScreenState::Playing;
    Render();
    Fl::add_timeout(cBotDelaySec, CbBotTimer, this);
    return;
  }

  if (human_count > 1) {
    state = ScreenState::PassScreen;
  } else {
    state = ScreenState::Playing;
  }
  Render();
}

void UnoWindow::OnCardClicked(std::size_t card_index) {
  if (!game.CanPlayCard(card_index)) {
    status_message = "You cannot play this card";
    Render();
    return;
  }

  const Card& selected = game.GetCurrentPlayer().GetHand()[card_index];
  if (selected.getColor() == Color::Wild) {
    pending_wild_index = static_cast<int>(card_index);
    state = ScreenState::ChoosingColor;
    status_message = "Choose a color for Wild card";
    Render();
    return;
  }

  game.PlayCard(card_index);
  status_message.clear();
  AdvanceTurnState();
}

void UnoWindow::OnDeckClicked() {
  if (game.HasDrawnThisTurn()) {
    status_message = "Play the drawn card or click Pass Turn";
    Render();
    return;
  }

  int penalty = game.GetDrawPenalty();
  game.DrawCardForCurrentPlayer();

  if (game.HasDrawnThisTurn()) {
    status_message = "Drawn card is playable! Play it or click Pass Turn";
    Render();
    return;
  }

  if (penalty > 0) {
    status_message = "Took +" + std::to_string(penalty) + " penalty cards";
  } else {
    status_message = "Drew a card";
  }
  AdvanceTurnState();
}

void UnoWindow::OnPassClicked() {
  if (state != ScreenState::Playing) {
    return;
  }
  if (game.PassTurn()) {
    status_message.clear();
    AdvanceTurnState();
  }
}

void UnoWindow::OnColorChosen(Color color) {
  if (state != ScreenState::ChoosingColor || pending_wild_index < 0) {
    return;
  }

  std::size_t idx = static_cast<std::size_t>(pending_wild_index);
  pending_wild_index = -1;
  game.PlayCard(idx, color);
  status_message = "Active color changed to " + GetColorName(color);
  AdvanceTurnState();
}

void UnoWindow::OnBotTurnTimeout() {
  if (state != ScreenState::Playing || game.IsFinished() ||
      !game.GetCurrentPlayer().IsBot()) {
    return;
  }

  std::string bot_name = game.GetCurrentPlayer().GetName();
  game.PlayBotTurn();
  status_message = bot_name + " made a move";
  AdvanceTurnState();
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

int UnoWindow::handle(int event) {
  int handled = Graph_lib::Window::handle(event);
  if (handled != 0) {
    return handled;
  }

  if (event == FL_PUSH && Fl::event_button() == FL_LEFT_MOUSE &&
      state == ScreenState::Playing && !game.GetCurrentPlayer().IsBot()) {
    int mx = Fl::event_x();
    int my = Fl::event_y();

    for (std::size_t i = hand_hitboxes.size(); i > 0; --i) {
      const CardHitbox& hb = hand_hitboxes[i - 1];
      if (mx >= hb.x && mx <= hb.x + hb.w && my >= hb.y &&
          my <= hb.y + hb.h) {
        OnCardClicked(hb.card_index);
        return 1;
      }
    }

    if (mx >= cDeckX && mx <= cDeckX + cCardWidth && my >= cDeckY &&
        my <= cDeckY + cCardHeight) {
      OnDeckClicked();
      return 1;
    }
  }

  return 0;
}

void UnoWindow::CbHumanMinus(Graph_lib::Address w, Graph_lib::Address) {
  UnoWindow& win = GetWindow(w);
  if (win.human_count > 0) {
    --win.human_count;
    win.status_message.clear();
    win.Render();
  }
}

void UnoWindow::CbHumanPlus(Graph_lib::Address w, Graph_lib::Address) {
  UnoWindow& win = GetWindow(w);
  if (win.human_count + win.bot_count < cMaxPlayers) {
    ++win.human_count;
    win.status_message.clear();
    win.Render();
  }
}

void UnoWindow::CbBotMinus(Graph_lib::Address w, Graph_lib::Address) {
  UnoWindow& win = GetWindow(w);
  if (win.bot_count > 0) {
    --win.bot_count;
    win.status_message.clear();
    win.Render();
  }
}

void UnoWindow::CbBotPlus(Graph_lib::Address w, Graph_lib::Address) {
  UnoWindow& win = GetWindow(w);
  if (win.human_count + win.bot_count < cMaxPlayers) {
    ++win.bot_count;
    win.status_message.clear();
    win.Render();
  }
}

void UnoWindow::CbStart(Graph_lib::Address w, Graph_lib::Address) {
  UnoWindow& win = GetWindow(w);
  int total = win.human_count + win.bot_count;
  if (total < cMinPlayers || total > cMaxPlayers) {
    win.status_message = "Total players must be between 2 and 6";
    win.Render();
    return;
  }

  win.game = Game();
  for (int i = 1; i <= win.human_count; ++i) {
    win.game.AddPlayer(Player("Player " + std::to_string(i), false));
  }
  for (int i = 1; i <= win.bot_count; ++i) {
    win.game.AddPlayer(Player("Bot " + std::to_string(i), true));
  }

  win.pending_wild_index = -1;
  win.status_message.clear();
  win.game.Start();
  win.AdvanceTurnState();
}

void UnoWindow::CbReady(Graph_lib::Address w, Graph_lib::Address) {
  UnoWindow& win = GetWindow(w);
  win.state = ScreenState::Playing;
  win.Render();
}

void UnoWindow::CbPass(Graph_lib::Address w, Graph_lib::Address) {
  GetWindow(w).OnPassClicked();
}

void UnoWindow::CbRed(Graph_lib::Address w, Graph_lib::Address) {
  GetWindow(w).OnColorChosen(Color::Red);
}

void UnoWindow::CbGreen(Graph_lib::Address w, Graph_lib::Address) {
  GetWindow(w).OnColorChosen(Color::Green);
}

void UnoWindow::CbYellow(Graph_lib::Address w, Graph_lib::Address) {
  GetWindow(w).OnColorChosen(Color::Yellow);
}

void UnoWindow::CbBlue(Graph_lib::Address w, Graph_lib::Address) {
  GetWindow(w).OnColorChosen(Color::Blue);
}

void UnoWindow::CbPlayAgain(Graph_lib::Address w, Graph_lib::Address pw) {
  CbStart(w, pw);
}

void UnoWindow::CbMenu(Graph_lib::Address w, Graph_lib::Address) {
  UnoWindow& win = GetWindow(w);
  Fl::remove_timeout(CbBotTimer, &win);
  win.pending_wild_index = -1;
  win.status_message.clear();
  win.state = ScreenState::Setup;
  win.Render();
}

void UnoWindow::CbBotTimer(void* userdata) {
  auto* win = static_cast<UnoWindow*>(userdata);
  win->OnBotTurnTimeout();
}