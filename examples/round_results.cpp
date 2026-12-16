#include <cs2-gsi>
#include <iostream>

class RoundResults : public gsi::Listener {
    void on_round_result(const gsi::RoundResult& event) override {
        const auto& round = event.completed_round;
        std::cout << "Round " << round.number << ": ";
        if (round.winning_team == gsi::Team::CT) std::cout << "CT won";
        else if (round.winning_team == gsi::Team::T) std::cout << "T won";
        else std::cout << "winner unknown";

        switch (round.win_method.value_or(gsi::WinMethod::UNKNOWN)) {
        case gsi::WinMethod::ELIMINATION: std::cout << " by elimination"; break;
        case gsi::WinMethod::DEFUSE: std::cout << " by defuse"; break;
        case gsi::WinMethod::BOMB: std::cout << " by detonation"; break;
        case gsi::WinMethod::TIMEOUT: std::cout << " when time expired"; break;
        case gsi::WinMethod::UNKNOWN: break;
        }
        std::cout << '\n';
    }
};

int main() {
    RoundResults listener;
    listener.run();
}
