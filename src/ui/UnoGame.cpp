#include "ui/UnoWindow.h"

#include <FL/Fl_Widget.H>

#include <algorithm>

Fl_Widget* CreateResizeWatcher(int x, int y, int w, int h,
                               Fl_Widget* owner_widget);
void RemoveResizeTimeout(Fl_Widget* owner_widget);
bool ConsumePendingResize();

namespace {
UnoWindow& GetWindow(Graph_lib::Address w) {
  return *static_cast<UnoWindow*>(static_cast<Fl_Widget*>(w)->window());
}
}  // namespace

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

  Fl_Widget* watcher =
      CreateResizeWatcher(0, 0, cWindowWidth, cWindowHeight, this);
  add(watcher);
  resizable(watcher);

  Render();
}

UnoWindow::~UnoWindow() {
  Fl::remove_timeout(CbBotTimer, this);
  RemoveResizeTimeout(this);
  ClearDynamicShapes();
}

int UnoWindow::handle(int event) {
  if (event == 0 && ConsumePendingResize()) {
    Render();
    return 1;
  }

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

    const double sx = static_cast<double>(Fl_Widget::w()) / cWindowWidth;
    const double sy = static_cast<double>(Fl_Widget::h()) / cWindowHeight;
    const double scale = std::min(sx, sy);
    const int deck_x = static_cast<int>(cDeckX * sx);
    const int deck_y = static_cast<int>(cDeckY * sy);
    const int card_w = static_cast<int>(cCardWidth * scale);
    const int card_h = static_cast<int>(cCardHeight * scale);

    if (mx >= deck_x && mx <= deck_x + card_w && my >= deck_y &&
        my <= deck_y + card_h) {
      OnDeckClicked();
      return 1;
    }
  }

  return 0;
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