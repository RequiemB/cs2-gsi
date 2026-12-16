#include <cs2-gsi>
#include <iostream>

class PlayerEconomy : public gsi::Listener {
    void on_money_change(const gsi::MoneyChange& event) override {
        // While spectating, this can be the teammate you are watching.
        std::cout << event.player.name.value_or("Unknown player")
                  << ": $" << event.money.previous << " -> $" << event.money.current << '\n';
    }
};

int main() {
    PlayerEconomy listener;
    listener.run();
}
