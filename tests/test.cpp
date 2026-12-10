#include <cassert>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "core/Cards.h"
#include "core/Deck.h"
#include "core/Game.h"
#include "core/Player.h"

void TestCardCanPlay() {
  Card red_five(Color::Red, Value::Five);
  Card red_nine(Color::Red, Value::Nine);
  Card blue_five(Color::Blue, Value::Five);
  Card green_two(Color::Green, Value::Two);
  Card wild_card(Color::Wild, Value::Wild_Change_Color);
  Card wild_four(Color::Wild, Value::Wild_Plus_Four);

  assert(red_nine.Can_Play(red_five, Color::Red));
  assert(blue_five.Can_Play(red_five, Color::Red));
  assert(!green_two.Can_Play(red_five, Color::Red));
  assert(wild_card.Can_Play(red_five, Color::Red));
  assert(wild_four.Can_Play(red_five, Color::Red));

  assert(green_two.Can_Play(wild_card, Color::Green));
  assert(!blue_five.Can_Play(wild_card, Color::Green));
}

void TestDeckInitAndDraw() {
  Deck deck;
  deck.init();
  std::size_t initial_size = deck.size();
  assert(initial_size == 108);
  assert(!deck.isEmpty());

  Card drawn = deck.draw();
  assert(deck.size() == initial_size - 1);

  std::vector<Card> pile = {drawn};
  deck.refill(pile);
  assert(deck.size() == initial_size);
}

void TestPlayerHand() {
  Player player("TestPlayer", false);
  assert(player.IsHandEmpty());
  assert(player.GetHandSize() == 0);

  player.AddCard(Card(Color::Red, Value::Six));
  player.AddCard(Card(Color::Blue, Value::Seven));
  assert(player.GetHandSize() == 2);

  Card top(Color::Red, Value::Nine);
  std::vector<std::size_t> playable = player.GetPlayerAbleIndexes(top, Color::Red);
  assert(playable.size() == 1);
  assert(playable[0] == 0);

  Card played = player.PlayCard(0);
  assert(played.getColor() == Color::Red);
  assert(played.getValue() == Value::Six);
  assert(player.GetHandSize() == 1);

  player.ClearHand();
  assert(player.IsHandEmpty());
}

void TestGameStartValidation() {
  Game game;
  game.AddPlayer(Player("Solo", false));

  bool threw = false;
  try { game.Start(); } 
  catch (const std::runtime_error&) { threw = true; }
  assert(threw);
}

void TestGameStartAndDraw() {
  Game game;
  game.AddPlayer(Player("P1", false));
  game.AddPlayer(Player("P2", false));
  game.Start();

  assert(!game.IsFinished());
  assert(game.GetCurrentPlayerIndex() == 0);
  assert(game.GetTopCard().getColor() != Color::Wild);
  assert(game.GetActiveColor() == game.GetTopCard().getColor());
  assert(game.GetPlayers()[0].GetHandSize() == 7);
  assert(game.GetPlayers()[1].GetHandSize() == 7);

  assert(game.GetDrawPenalty() == 0);
  assert(!game.HasDrawnThisTurn());
  assert(!game.PassTurn());

  bool drew = game.DrawCardForCurrentPlayer();
  assert(drew);
  assert(game.GetPlayers()[0].GetHandSize() == 8);
  if (game.HasDrawnThisTurn()) {
    assert(game.GetCurrentPlayerIndex() == 0);
    assert(game.PassTurn());
  }
  assert(game.GetCurrentPlayerIndex() == 1);

}

void TestDrawPlayAndPass() {
  bool tested_play = false;
  bool tested_pass = false;

  for (int attempt = 0; attempt < 500 && (!tested_play || !tested_pass);
       ++attempt) {
    Game game;
    game.AddPlayer(Player("P1", false));
    game.AddPlayer(Player("P2", false));
    game.Start();

    assert(game.DrawCardForCurrentPlayer());
    if (!game.HasDrawnThisTurn()) {
      continue;
    }

    std::size_t last_index = game.GetCurrentPlayer().GetHandSize() - 1;
    assert(game.GetCurrentPlayerIndex() == 0);


    if (!tested_play) {
      assert(game.PlayCard(last_index, Color::Red));
      assert(!game.HasDrawnThisTurn());
      tested_play = true;
    } else {
      assert(game.PassTurn());
      assert(!game.HasDrawnThisTurn());
      assert(game.GetCurrentPlayerIndex() == 1);
      tested_pass = true;
    }
  }

  assert(tested_play);
  assert(tested_pass);
}

void TestPenaltyStacking() {
  bool tested_stack = false;

  for (int attempt = 0; attempt < 1000 && !tested_stack; ++attempt) {
    Game game;
    game.AddPlayer(Player("P1", false));
    game.AddPlayer(Player("P2", false));
    game.Start();

    const std::vector<Card>& p1_hand = game.GetPlayers()[0].GetHand();
    int p1_plus2 = -1;
    for (std::size_t i = 0; i < p1_hand.size(); ++i) {
      if (p1_hand[i].getValue() == Value::Plus_Two && game.CanPlayCard(i)) {
        p1_plus2 = static_cast<int>(i);
        break;
      }
    }
    if (p1_plus2 < 0) {
      continue;
    }

    const std::vector<Card>& p2_hand = game.GetPlayers()[1].GetHand();
    int p2_plus2 = -1;
    for (std::size_t i = 0; i < p2_hand.size(); ++i) {
      if (p2_hand[i].getValue() == Value::Plus_Two) {
        p2_plus2 = static_cast<int>(i);
        break;
      }
    }
    if (p2_plus2 < 0) {
      continue;
    }

    assert(game.PlayCard(static_cast<std::size_t>(p1_plus2)));
    assert(game.GetDrawPenalty() == 2);
    assert(game.GetCurrentPlayerIndex() == 1);

    std::vector<std::size_t> p2_playable = game.GetPlayableCardIndexes();
    assert(!p2_playable.empty());
    for (std::size_t idx : p2_playable) {
      assert(game.GetCurrentPlayer().GetHand()[idx].getValue() ==
             Value::Plus_Two);
    }

    assert(game.PlayCard(static_cast<std::size_t>(p2_plus2)));
    assert(game.GetDrawPenalty() == 4);
    assert(game.GetCurrentPlayerIndex() == 0);

    std::size_t p1_size_before = game.GetCurrentPlayer().GetHandSize();
    assert(game.DrawCardForCurrentPlayer());
    assert(game.GetDrawPenalty() == 0);
    assert(game.GetPlayers()[0].GetHandSize() == p1_size_before + 4);
    assert(game.GetCurrentPlayerIndex() == 1);

    tested_stack = true;
  }

  assert(tested_stack);
}

void TestFullBotGame() {
  Game game;
  game.AddPlayer(Player("Bot1", true));
  game.AddPlayer(Player("Bot2", true));
  game.AddPlayer(Player("Bot3", true));
  game.Start();

  int max_turns = 5000;
  int turns = 0;
  while (!game.IsFinished() && turns < max_turns) {
    game.PlayBotTurn();
    ++turns;
  }

  assert(game.IsFinished());
  assert(game.GetWinner().IsHandEmpty());
}

int main() {
  TestCardCanPlay();
  TestDeckInitAndDraw();
  TestPlayerHand();
  TestGameStartValidation();
  TestGameStartAndDraw();
  TestDrawPlayAndPass();
  TestPenaltyStacking();
  TestFullBotGame();

  std::cout << "All core tests passed!\n";
  return 0;
}