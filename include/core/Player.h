#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "core/Cards.h"

class Player {
private:
    std::string Name;
    std::vector<Card> Hand;
    bool is_bot_;

public:
    Player(std::string name, bool is_bot);
    void AddCard(const Card& card);
    void ClearHand();
    Card PlayCard(std::size_t index);

    bool HasPlayerAbleCard(const Card& top_card, Color active_color) const;
    std::vector<std::size_t> GetPlayerAbleIndexes(const Card& top_card, Color active_color) const;

    const std::string& GetName() const;
    const std::vector<Card>& GetHand() const;
    std::size_t GetHandSize() const;
    bool IsHandEmpty() const;
    bool IsBot() const;
};