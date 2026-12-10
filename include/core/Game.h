#pragma once

#include <cstddef>
#include <vector>

#include "core/Cards.h"
#include "core/Deck.h"
#include "core/Player.h"

class Game {
 private:
  Deck deck;
  std::vector<Card> discard_pile;
  std::vector<Player> players;
  std::size_t current_player_index;
  int direction;
  Color active_color;
  bool is_finished;
  std::size_t winner_index;

  int cards_to_draw;
  Value forced_draw_card;
  bool has_drawn_this_turn;


  std::size_t GetNextPlayerIndex(std::size_t steps = 1) const;
  bool TryDrawToPlayer(Player& player, int count);
  Color ChooseBotColor(const Player& bot) const;

 public:
  Game();

  void AddPlayer(const Player& player);
  void Start();

  bool CanPlayCard(std::size_t card_index) const;
  std::vector<std::size_t> GetPlayableCardIndexes() const;

  bool PlayCard(std::size_t card_index, Color chosen_color = Color::Red);
  bool DrawCardForCurrentPlayer();
  bool PassTurn();
  void PlayBotTurn();

  const Card& GetTopCard() const;
  Color GetActiveColor() const;
  const Player& GetCurrentPlayer() const;
  const std::vector<Player>& GetPlayers() const;
  std::size_t GetCurrentPlayerIndex() const;
  int GetDirection() const;
  std::size_t GetDeckSize() const;
  int GetDrawPenalty() const;
  bool HasDrawnThisTurn() const;
  bool IsFinished() const;
  const Player& GetWinner() const;
};