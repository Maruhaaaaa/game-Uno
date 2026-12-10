#pragma once

#include <FL/Fl.H>
#include <Graph_lib/GUI.h>
#include <Graph_lib/Graph.h>
#include <Graph_lib/Window.h>

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "core/Game.h"

class UnoWindow : public Graph_lib::Window {
 private:
  enum class ScreenState {
    Setup,
    PassScreen,
    Playing,
    ChoosingColor,
    GameOver
  };

  struct CardHitbox {
    int x;
    int y;
    int w;
    int h;
    std::size_t card_index;
  };

  static constexpr int cWindowWidth = 1000;
  static constexpr int cWindowHeight = 700;
  static constexpr int cCardWidth = 100;
  static constexpr int cCardHeight = 150;
  static constexpr int cDeckX = 370;
  static constexpr int cDeckY = 230;
  static constexpr int cDiscardX = 530;
  static constexpr int cDiscardY = 230;
  static constexpr int cMinPlayers = 2;
  static constexpr int cMaxPlayers = 6;
  static constexpr double cBotDelaySec = 0.8;

  Game game;
  ScreenState state;
  int human_count;
  int bot_count;
  int pending_wild_index;
  std::string status_message;

  std::vector<std::unique_ptr<Graph_lib::Shape>> dynamic_shapes;
  std::vector<CardHitbox> hand_hitboxes;

  Graph_lib::Button btn_human_minus;
  Graph_lib::Button btn_human_plus;
  Graph_lib::Button btn_bot_minus;
  Graph_lib::Button btn_bot_plus;
  Graph_lib::Button btn_start;
  Graph_lib::Button btn_ready;
  Graph_lib::Button btn_pass;
  Graph_lib::Button btn_red;
  Graph_lib::Button btn_green;
  Graph_lib::Button btn_yellow;
  Graph_lib::Button btn_blue;
  Graph_lib::Button btn_play_again;
  Graph_lib::Button btn_menu;

  void HideAllButtons();
  void ClearDynamicShapes();
  void AddShape(std::unique_ptr<Graph_lib::Shape> shape);
  void DrawCard(int x, int y, const Card& card, bool playable);
  void DrawCardBack(int x, int y);
  void Render();
  void RenderSetup();
  void RenderPassScreen();
  void RenderTable();
  void RenderGameOver();
  void AdvanceTurnState();
  void OnCardClicked(std::size_t card_index);
  void OnDeckClicked();
  void OnPassClicked();
  void OnColorChosen(Color color);
  void OnBotTurnTimeout();

  std::string GetCardLabel(const Card& card) const;
  std::string GetColorName(Color color) const;
  Graph_lib::Color ToGraphColor(Color color) const;

  static void CbHumanMinus(Graph_lib::Address, Graph_lib::Address pw);
  static void CbHumanPlus(Graph_lib::Address, Graph_lib::Address pw);
  static void CbBotMinus(Graph_lib::Address, Graph_lib::Address pw);
  static void CbBotPlus(Graph_lib::Address, Graph_lib::Address pw);
  static void CbStart(Graph_lib::Address, Graph_lib::Address pw);
  static void CbReady(Graph_lib::Address, Graph_lib::Address pw);
  static void CbPass(Graph_lib::Address, Graph_lib::Address pw);
  static void CbRed(Graph_lib::Address, Graph_lib::Address pw);
  static void CbGreen(Graph_lib::Address, Graph_lib::Address pw);
  static void CbYellow(Graph_lib::Address, Graph_lib::Address pw);
  static void CbBlue(Graph_lib::Address, Graph_lib::Address pw);
  static void CbPlayAgain(Graph_lib::Address, Graph_lib::Address pw);
  static void CbMenu(Graph_lib::Address, Graph_lib::Address pw);
  static void CbBotTimer(void* userdata);

 protected:
  int handle(int event) override;

 public:
  UnoWindow();
  ~UnoWindow() override;
};