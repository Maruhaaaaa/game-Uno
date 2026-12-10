#include "core/Game.h"

#include <array>
#include <stdexcept>

Game::Game()
    : current_player_index(0),
      direction(1),
      active_color(Color::Red),
      is_finished(false),
      winner_index(0),
      cards_to_draw(0),
      forced_draw_card(Value::Plus_Two),
      has_drawn_this_turn(false) {}
      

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

    cards_to_draw = 0;
    forced_draw_card = Value::Plus_Two;
    has_drawn_this_turn = false;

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

bool Game::CanPlayCard(std::size_t card_index) const {
    if (is_finished){
        return false;
    }
    const Player& current = players[current_player_index];
    if (card_index >= current.GetHandSize()) {
        return false;
    }
    const Card& candidate = current.GetHand()[card_index];
    if (cards_to_draw > 0){
        return candidate.getValue() == forced_draw_card;
    }

    if (has_drawn_this_turn){
        if (card_index != current.GetHandSize() - 1) { return false; }
        return candidate.Can_Play(GetTopCard(), active_color);
    }
    return candidate.Can_Play(GetTopCard(), active_color);
}

std::vector<std::size_t> Game::GetPlayableCardIndexes() const{
    std::vector<std::size_t> result;
    if (is_finished) { return result; }

    const Player& current = players[current_player_index];
    for (std::size_t i = 0; i < current.GetHandSize(); ++i) {
        if (CanPlayCard(i)) {
            result.push_back(i);
        }
    }
    return result;
}

bool Game::PlayCard(std::size_t card_index, Color chosen_color){
    if (!CanPlayCard(card_index)){
        return false;
    }
    Player& current = players[current_player_index];
    Card played = current.PlayCard(card_index);
    discard_pile.push_back(played);
    has_drawn_this_turn = false;

    if (played.getColor() == Color::Wild){
        active_color = chosen_color;
    }
    else{
        active_color = played.getColor();
    }

    if (current.IsHandEmpty()) {
        is_finished = true;
        winner_index = current_player_index;
        cards_to_draw = 0;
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
        cards_to_draw += 2;
        forced_draw_card = Value::Plus_Two;
        break;
    case Value::Wild_Plus_Four:
        cards_to_draw += 4;
        forced_draw_card = Value::Wild_Plus_Four;
        break;
    default:
        break;
    }

    current_player_index = GetNextPlayerIndex(step);
    return true;
}

bool Game::DrawCardForCurrentPlayer() {
    if (is_finished || has_drawn_this_turn){
        return false;
    }
    Player& current = players[current_player_index];

    if(cards_to_draw > 0){
        bool drawn = TryDrawToPlayer(current, cards_to_draw);
        cards_to_draw = 0;
        current_player_index = GetNextPlayerIndex(); 
        return drawn;
    }

    bool drawn = TryDrawToPlayer(current, 1);
    if (!drawn){
        current_player_index = GetNextPlayerIndex();
        return false;
    }
    const Card& drawn_card = current.GetHand().back();
    if (drawn_card.Can_Play(GetTopCard(), active_color)){
        has_drawn_this_turn = true;
        return true;
    }
    current_player_index = GetNextPlayerIndex();
    return true;
}

bool Game::PassTurn() {
    if (is_finished || !has_drawn_this_turn){ return false; }
    has_drawn_this_turn = false;
    current_player_index = GetNextPlayerIndex();
    return true;
}

void Game::PlayBotTurn() {
    if (is_finished){
        return;
    }

    Player &current = players[current_player_index];
    std::vector<std::size_t> playable = GetPlayableCardIndexes();

    if (playable.empty()){
        DrawCardForCurrentPlayer();
        if (has_drawn_this_turn) {
            Color chosen_color = ChooseBotColor(current);
            PlayCard(current.GetHandSize() - 1, chosen_color); 
        }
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

int Game::GetDrawPenalty() const {
  return cards_to_draw;
}

bool Game::HasDrawnThisTurn() const {
  return has_drawn_this_turn;
}

bool Game::IsFinished() const {
  return is_finished;
}

const Player& Game::GetWinner() const {
  return players[winner_index];
}