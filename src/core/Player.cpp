#include "core/Player.h"

#include <stdexcept>
#include <utility>

Player::Player(std::string name, bool is_bot) : Name(std::move(name)), is_bot_(is_bot) {} 

void Player::AddCard(const Card& card) {
    Hand.push_back(card);
}

void Player::ClearHand(){
    Hand.clear();
}

Card Player::PlayCard(std::size_t index) {
    if (index >= Hand.size()) {
        throw std::out_of_range("Card index out of range");
    }
    Card chosen_card = Hand[index];

    Hand.erase(Hand.begin() + static_cast<std::ptrdiff_t>(index));
    return chosen_card;
}

bool Player::HasPlayerAbleCard(const Card& top_card, Color active_color) const {
    for (const Card& card : Hand) {
        if (card.Can_Play(top_card, active_color)){
            return true;
        }
    }
    return false;
}


std::vector<std::size_t> Player::GetPlayerAbleIndexes(const Card& top_card, Color active_color) const{
    std::vector<std::size_t> indexes;
    for(std::size_t i = 0; i < Hand.size(); ++i) {
        if (Hand[i].Can_Play(top_card, active_color)){
            indexes.push_back(i);
        }
    }
    return indexes;
}

const std::string& Player::GetName() const {
  return Name;
}

const std::vector<Card>& Player::GetHand() const {
  return Hand;
}

std::size_t Player::GetHandSize() const {
  return Hand.size();
}

bool Player::IsHandEmpty() const {
  return Hand.empty();
}

bool Player::IsBot() const {
  return is_bot_;
}