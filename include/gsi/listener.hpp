#pragma once

#include "models.hpp"
#include "detail/receiver.hpp"
#include <iostream>

namespace gsi {

/// Derive from Listener and override the events of interest. run() blocks until stop().
/// Callbacks run serially; event references are valid for the duration of the call.
/// When running on a separate thread, stop and join it before destroying your listener.
class Listener {
public:
    explicit Listener(ListenerOptions options = {}) : receiver_(std::move(options)) {}
    virtual ~Listener() = default;

    void run();
    void stop() { receiver_.stop(); }

protected:
    /// Advanced hook for every accepted snapshot, including heartbeats. This is not meant to
    /// be overridden in normal use: the dedicated events below cover each modeled section.
    /// Override only if you know you need whole-snapshot processing.
    virtual void on_update([[maybe_unused]] const Snapshot& event) {}

    /// Reports the provider section on first appearance, change, or removal. An empty field means removal.
    virtual void on_provider_update([[maybe_unused]] const ProviderUpdate& event) {}

    /// Reports the map section on first appearance, change, or removal. An empty field means removal.
    virtual void on_map_update([[maybe_unused]] const MapUpdate& event) {}

    /// Reports the round section on first appearance, change, or removal. An empty field means removal.
    virtual void on_round_update([[maybe_unused]] const CurrentRoundUpdate& event) {}

    /// Reports the player section on first appearance, change, or removal. An empty field means removal.
    virtual void on_player_update([[maybe_unused]] const PlayerUpdate& event) {}

    /// Reports the all_players section on first appearance, change, or removal. An empty field means removal.
    virtual void on_roster_update([[maybe_unused]] const RosterUpdate& event) {}

    /// Reports the bomb section on first appearance, change, or removal. An empty field means removal.
    virtual void on_bomb_update([[maybe_unused]] const BombUpdate& event) {}

    /// Reports the phase_countdown section on first appearance, change, or removal. An empty field means removal.
    virtual void on_phase_countdown_update([[maybe_unused]] const PhaseCountdownUpdate& event) {}

    /// Reports the grenades section on first appearance, change, or removal. An empty field means removal.
    virtual void on_grenades_update([[maybe_unused]] const GrenadesUpdate& event) {}

    /// Observed player lost or gained health; both readings are in the range 0 to 100.
    virtual void on_health_change([[maybe_unused]] const HealthChange& event) {}

    /// Armor points changed for the same observed player.
    virtual void on_armor_change([[maybe_unused]] const ArmorChange& event) {}

    /// Cash balance changed for the same observed player.
    virtual void on_money_change([[maybe_unused]] const MoneyChange& event) {}

    /// Kill counter increased. One event covers the entire increase; only the killer is known.
    virtual void on_kill([[maybe_unused]] const KillInfo& event) {}

    /// Death counter increased. Only the victim is identified by the scoreboard.
    virtual void on_death([[maybe_unused]] const DeathInfo& event) {}

    /// Assist counter increased. Only the assisting player is identified by the scoreboard.
    virtual void on_assist([[maybe_unused]] const AssistInfo& event) {}

    /// Clip decreased for the same player, weapon name, and slot. Shots can be batched.
    virtual void on_weapon_fire([[maybe_unused]] const WeaponFire& event) {}

    /// A known non-live round phase became LIVE on the same map.
    virtual void on_round_start([[maybe_unused]] const RoundStart& event) {}

    /// Round phase changed between two known readings on the same map.
    virtual void on_round_phase_change([[maybe_unused]] const RoundPhaseChange& event) {}

    /// Map phase changed between two readings of the same named map.
    virtual void on_map_phase_change([[maybe_unused]] const MapPhaseChange& event) {}

    /// A newly completed round appeared in the same map?s round-win history.
    virtual void on_round_result([[maybe_unused]] const RoundResult& event) {}

    /// Round bomb status appeared, changed, or cleared on the same map.
    virtual void on_round_bomb_change([[maybe_unused]] const RoundBombChange& event) {}

    /// Observer bomb state appeared, changed, or cleared between comparable snapshots.
    virtual void on_bomb_state_change([[maybe_unused]] const BombStateChange& event) {}

    /// Observer feed entered PLANTING. Carries the bomb and planter ID when supplied.
    virtual void on_bomb_planting([[maybe_unused]] const BombPlanting& event) {}

    /// Observer feed entered DEFUSING. Carries the bomb and defuser ID when supplied.
    virtual void on_bomb_defusing([[maybe_unused]] const BombDefusing& event) {}

    /// The round feed confirmed a completed plant.
    virtual void on_bomb_planted([[maybe_unused]] const BombPlanted& event) {}

    /// The round feed confirmed a successful defuse.
    virtual void on_bomb_defused([[maybe_unused]] const BombDefused& event) {}

    /// The round feed confirmed a detonation.
    virtual void on_bomb_exploded([[maybe_unused]] const BombExploded& event) {}

    /// Reports configuration and callback errors. Other callbacks continue after an exception.
    virtual void on_error(const ListenerError& error) { std::cerr << error.message << '\n'; }

private:
    detail::Receiver receiver_;
    void report(const ListenerError& error) noexcept {
        try { on_error(error); } catch (...) {}
    }

    template<class Event>
    void emit(void (Listener::*callback)(const Event&), const Event& event) {
        try { (this->*callback)(event); }
        catch (const std::exception& e) { report({ErrorKind::CALLBACK_EXCEPTION, e.what()}); }
        catch (...) { report({ErrorKind::CALLBACK_EXCEPTION, "Unknown callback exception"}); }
    }

    void dispatch(const Snapshot* baseline, const Snapshot& state,
                  const detail::Json& prior_wire, const detail::Json& wire);
    void player_events(const Player& prior, const Player& observed);
};

} // namespace gsi

#include "detail/dispatch.hpp"

