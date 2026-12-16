#pragma once

namespace gsi {

inline void Listener::run() {
    std::optional<Snapshot> baseline;
    detail::Json prior_wire;
    receiver_.run([&](detail::Json wire) {
        auto state = detail::decode(wire);
        const bool new_client = baseline && baseline->provider && state.provider &&
            baseline->provider->steam_id && state.provider->steam_id &&
            !(*baseline->provider->steam_id == *state.provider->steam_id);
        if (new_client) {
            baseline.reset();
            prior_wire = nullptr;
        }
        dispatch(baseline ? &*baseline : nullptr, state, prior_wire, wire);
        baseline = std::move(state);
        prior_wire = std::move(wire);
    }, [this](const ListenerError& error) { report(error); });
}

inline void Listener::dispatch(const Snapshot* baseline, const Snapshot& state,
                               const detail::Json& prior_wire, const detail::Json& wire) {
    emit(&Listener::on_update, state);

    const auto changed = [&](const char* section) {
        return detail::field(prior_wire, section) != detail::field(wire, section);
    };
    if (changed("provider")) emit(&Listener::on_provider_update, ProviderUpdate{state.provider});
    if (changed("map")) emit(&Listener::on_map_update, MapUpdate{state.map});
    if (changed("round")) emit(&Listener::on_round_update, CurrentRoundUpdate{state.round});
    if (changed("player")) emit(&Listener::on_player_update, PlayerUpdate{state.player});
    if (changed("allplayers")) emit(&Listener::on_roster_update, RosterUpdate{state.all_players});
    if (changed("bomb")) emit(&Listener::on_bomb_update, BombUpdate{state.bomb});
    if (changed("phase_countdowns")) emit(&Listener::on_phase_countdown_update, PhaseCountdownUpdate{state.phase_countdown});
    if (changed("grenades")) emit(&Listener::on_grenades_update, GrenadesUpdate{state.grenades});

    if (!baseline) return;
    const auto& prior = *baseline;
    if (prior.map && state.map && prior.map->name != state.map->name) return;
    if (prior.player && state.player && prior.player->steam_id && state.player->steam_id &&
        *prior.player->steam_id == *state.player->steam_id)
        player_events(*prior.player, *state.player);

    const auto old_bomb = prior.bomb ? prior.bomb->state : std::nullopt;
    const auto new_bomb = state.bomb ? state.bomb->state : std::nullopt;
    if (old_bomb != new_bomb) {
        emit(&Listener::on_bomb_state_change, BombStateChange{{old_bomb, new_bomb}});
        if (new_bomb == BombState::PLANTING)
            emit(&Listener::on_bomb_planting, BombPlanting{*state.bomb});
        if (new_bomb == BombState::DEFUSING)
            emit(&Listener::on_bomb_defusing, BombDefusing{*state.bomb});
    }

    if (!prior.map || !state.map || !state.map->name) return;
    const auto& map = *state.map;
    if (prior.map->phase && map.phase && prior.map->phase != map.phase)
        emit(&Listener::on_map_phase_change, MapPhaseChange{map, {*prior.map->phase, *map.phase}});

    // A reset of the round counter establishes a fresh match history on the same map.
    if (prior.map->current_round && map.current_round && *map.current_round < *prior.map->current_round) return;
    for (const auto& entry : map.round_wins) {
        if (prior.map->round_wins.count(entry.first) == 0)
            emit(&Listener::on_round_result, RoundResult{map, entry.second});
    }
    if (prior.round && state.round) {
        const auto& round = *state.round;
        if (prior.round->phase && round.phase && prior.round->phase != round.phase) {
            emit(&Listener::on_round_phase_change, RoundPhaseChange{map, {*prior.round->phase, *round.phase}});
            if (*round.phase == RoundPhase::LIVE && *prior.round->phase != RoundPhase::UNKNOWN)
                emit(&Listener::on_round_start, RoundStart{map, round});
        }
        if (prior.round->bomb != round.bomb) {
            emit(&Listener::on_round_bomb_change, RoundBombChange{{prior.round->bomb, round.bomb}});
            if (round.bomb == RoundBombStatus::PLANTED)
                emit(&Listener::on_bomb_planted, BombPlanted{map, round});
            if (round.bomb == RoundBombStatus::DEFUSED)
                emit(&Listener::on_bomb_defused, BombDefused{map, round});
            if (round.bomb == RoundBombStatus::EXPLODED)
                emit(&Listener::on_bomb_exploded, BombExploded{map, round});
        }
    }

}

inline void Listener::player_events(const Player& prior, const Player& observed) {
    if (prior.state && observed.state) {
        const auto& a = *prior.state;
        const auto& b = *observed.state;
        if (a.health && b.health && a.health != b.health &&
            *a.health >= 0 && *a.health <= 100 && *b.health >= 0 && *b.health <= 100)
            emit(&Listener::on_health_change, HealthChange{observed, {*a.health, *b.health}});
        if (a.armor && b.armor && a.armor != b.armor)
            emit(&Listener::on_armor_change, ArmorChange{observed, {*a.armor, *b.armor}});
        if (a.money && b.money && a.money != b.money)
            emit(&Listener::on_money_change, MoneyChange{observed, {*a.money, *b.money}});
    }
    if (prior.match_stats && observed.match_stats) {
        const auto& a = *prior.match_stats;
        const auto& b = *observed.match_stats;
        if (a.kills && b.kills && *b.kills > *a.kills)
            emit(&Listener::on_kill, KillInfo{observed, {}, {}, {*a.kills, *b.kills}});
        if (a.deaths && b.deaths && *b.deaths > *a.deaths)
            emit(&Listener::on_death, DeathInfo{observed, {}, {}, {*a.deaths, *b.deaths}});
        if (a.assists && b.assists && *b.assists > *a.assists)
            emit(&Listener::on_assist, AssistInfo{{*a.assists, *b.assists}, observed, {}, {}, {}});
    }
    if (!prior.weapons || !observed.weapons) return;
    for (const auto& entry : *observed.weapons) {
        const auto slot = prior.weapons->find(entry.first);
        if (slot == prior.weapons->end()) continue;
        const auto& old = slot->second;
        const auto& weapon = entry.second;
        if (weapon.name && old.name == weapon.name && old.ammo_clip && weapon.ammo_clip &&
            *weapon.ammo_clip >= 0 && *weapon.ammo_clip < *old.ammo_clip)
            emit(&Listener::on_weapon_fire, WeaponFire{observed, weapon, {*old.ammo_clip, *weapon.ammo_clip}});
    }
}

} // namespace gsi
