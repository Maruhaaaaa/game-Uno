#include "core/Game.h"

#include <array>
#include <stdexcept>

Game::Game()
    : current_player_index(0),
      direction(1),
      active_color(Color::Red),
      is_finished(false),
      winner_index(0) {}

void Game::AddPlayer(const Player& player){
    players.push_back(player);
}

void Game::Start(){
    if (players.size() < 2) {
        throw std::runtime_error("At least 2 players are required");
    }
    discard_pile.clear();
    current_player_index = 0;
    direction = 1;
    is_finished = false;
    winner_index = 0;

    deck.init();
    deck.shuffle();

    for (Player &player : players) {
        player.ClearHand();
        for (int i = 0; i < 7; ++i) {
            player.AddCard(deck.draw());
        }
    }

    std::vector<Card> skipped_wild;
    Card first_card = deck.draw();
    while (first_card.getColor() == Color::Wild) {
        skipped_wild.push_back(first_card);
        first_card = deck.draw();
    }
    if (!skipped_wild.empty()) {
        deck.refill(skipped_wild);
    }

    discard_pile.push_back(first_card);
    active_color = first_card.getColor();
}

std::size_t Game::GetNextPlayerIndex(std::size_t steps) const {
  std::ptrdiff_t count = static_cast<std::ptrdiff_t>(players.size());
  std::ptrdiff_t offset = static_cast<std::ptrdiff_t>(steps) * direction;
  std::ptrdiff_t next =
      (static_cast<std::ptrdiff_t>(current_player_index) + offset) % count;
  if (next < 0) {
    next += count;
  }
  return static_cast<std::size_t>(next);
}

bool Game::TryDrawToPlayer(Player &player, int count) {
    for (int i = 0; i < count; ++i){
        if (deck.isEmpty()){
            if (discard_pile.size() <= 1){
                return false;
            }

            Card top_card = discard_pile.back();
            discard_pile.pop_back();
            deck.refill(discard_pile);
            discard_pile.push_back(top_card);
        }
        player.AddCard(deck.draw());
    }
    return true;
}

Color Game::ChooseBotColor(const Player & bot) const {
    std::array<Color, 4> colors = {Color::Red, Color::Green, Color::Yellow, Color::Blue};
    std::array<int, 4> counts = {0, 0, 0, 0};
    for (const Card &card : bot.GetHand()){
        for (std::size_t i = 0; i < colors.size(); ++i){
            if (card.getColor () == colors[i]) {
                ++counts[i];
            }
        }
    }
    std::size_t best_index = 0;
    for (std::size_t i = 0; i < counts.size(); ++i){
        if (counts[i] > counts[best_index]){
            best_index = i;
        }
    }
    return colors[best_index];
}

bool Game::PlayCard(std::size_t card_index, Color chosen_color){
    if (is_finished) {
        return false;
    }
    Player& current = players[current_player_index];
    if (card_index >= current.GetHandSize()){
        return false;
    }

    const Card& candidate = current.GetHand()[card_index];
    if (!candidate.Can_Play(GetTopCard(), active_color)){
        return false;
    }

    Card played = current.PlayCard(card_index);
    discard_pile.push_back(played);

    if (played.getColor() == Color::Wild){
        active_color = chosen_color;
    }
    else{
        active_color = played.getColor();
    }

    if (current.IsHandEmpty()) {
        is_finished = true;
        winner_index = current_player_index;
        return true;
    }


    std::size_t step = 1;
    switch (played.getValue())
    {
    case Value::Reverse:
        if (players.size() == 2){
            step = 2;
        }
        else{
            direction *= -1;
        }
        break;
    case Value::Skip:
        step = 2;
        break;
    case Value::Plus_Two:
        step = 2;
        TryDrawToPlayer(players[GetNextPlayerIndex()], 2);
        break;
    case Value::Wild_Plus_Four:
        step = 2;
        TryDrawToPlayer(players[GetNextPlayerIndex()], 4);
        break;
    default:
        break;
    }

    current_player_index = GetNextPlayerIndex(step);
    return true;
}

bool Game::DrawCardForCurrentPlayer() {
    if (is_finished){
        return false;
    }
    bool drawn = TryDrawToPlayer(players[current_player_index], 1);
    current_player_index = GetNextPlayerIndex();
    return drawn;
}

void Game::PlayBotTurn() {
    if (is_finished){
        return;
    }

    Player &current = players[current_player_index];
    std::vector<std::size_t> playable = current.GetPlayerAbleIndexes(GetTopCard(), active_color);

    if (playable.empty()){
        DrawCardForCurrentPlayer();
        return;
    }
    Color chosen_color = ChooseBotColor(current);
    PlayCard(playable[0], chosen_color);
}

const Card& Game::GetTopCard() const {
  return discard_pile.back();
}

Color Game::GetActiveColor() const {
  return active_color;
}

const Player& Game::GetCurrentPlayer() const {
  return players[current_player_index];
}

const std::vector<Player>& Game::GetPlayers() const {
  return players;
}

std::size_t Game::GetCurrentPlayerIndex() const {
  return current_player_index;
}

int Game::GetDirection() const {
  return direction;
}

std::size_t Game::GetDeckSize() const {
  return deck.size();
}

bool Game::IsFinished() const {
  return is_finished;
}

const Player& Game::GetWinner() const {
  return players[winner_index];
}