#pragma once

#include "../models.hpp"
#include <nlohmann/json.hpp>
#include <charconv>
#include <cmath>
#include <limits>
#include <locale>
#include <sstream>
#include <string_view>

namespace gsi::detail {

using Json = nlohmann::json;

inline const Json& field(const Json& object, const char* key) {
    static const Json missing;
    const auto it = object.find(key);
    return it == object.end() ? missing : *it;
}

inline std::optional<std::string> text(const Json& value) {
    if (value.is_string()) return value.get<std::string>();
    return {};
}

inline std::optional<int> integer(const Json& value) {
    if (!value.is_number_integer()) return {};
    if (value.is_number_unsigned() && value.get<std::uint64_t>() > std::numeric_limits<int>::max()) return {};
    const auto number = value.get<std::int64_t>();
    if (number < std::numeric_limits<int>::min() || number > std::numeric_limits<int>::max()) return {};
    return static_cast<int>(number);
}

inline std::optional<int> index(std::string_view value) {
    int result{};
    const auto end = value.data() + value.size();
    const auto parsed = std::from_chars(value.data(), end, result);
    if (parsed.ec == std::errc{} && parsed.ptr == end && result >= 0) return result;
    return {};
}

inline std::optional<bool> boolean(const Json& value) {
    if (value.is_boolean()) return value.get<bool>();
    return {};
}

inline std::optional<SteamId> steam_id(const Json& value) {
    if (auto id = text(value); id && !id->empty()) return SteamId{*id};
    return {};
}

inline std::optional<UnixTime> timestamp(const Json& value) {
    if (value.is_number_integer() && (!value.is_number_unsigned() ||
        value.get<std::uint64_t>() <= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))
        return UnixTime{std::chrono::seconds{value.get<std::int64_t>()}};
    return {};
}

inline std::optional<Seconds> seconds(const Json& value) {
    double count{};
    if (value.is_number()) count = value.get<double>();
    else if (auto number = text(value)) {
        std::istringstream input(*number);
        input.imbue(std::locale::classic());
        if (!(input >> count) || !(input >> std::ws).eof()) return {};
    } else return {};
    if (std::isfinite(count)) return Seconds{count};
    return {};
}

template<class Vector>
std::optional<Vector> vector3(const Json& value) {
    const auto coordinates = text(value);
    if (!coordinates) return {};
    std::istringstream input(*coordinates);
    input.imbue(std::locale::classic());
    char first{}, second{};
    Vector v;
    if (input >> v.x >> first >> v.y >> second >> v.z && first == ',' && second == ',' &&
        (input >> std::ws).eof() && std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z)) return v;
    return {};
}

template<class Enum> std::optional<Enum> category(const Json& value);

template<> inline std::optional<MapPhase> category(const Json& value) {
    const auto* name = value.get_ptr<const std::string*>();
    if (!name) return {};
    if (*name == "warmup") return MapPhase::WARMUP;
    if (*name == "live") return MapPhase::LIVE;
    if (*name == "intermission") return MapPhase::INTERMISSION;
    if (*name == "gameover") return MapPhase::GAMEOVER;
    return MapPhase::UNKNOWN;
}

template<> inline std::optional<RoundPhase> category(const Json& value) {
    const auto* name = value.get_ptr<const std::string*>();
    if (!name) return {};
    if (*name == "freezetime") return RoundPhase::FREEZETIME;
    if (*name == "live") return RoundPhase::LIVE;
    if (*name == "over") return RoundPhase::OVER;
    return RoundPhase::UNKNOWN;
}

template<> inline std::optional<Team> category(const Json& value) {
    const auto* name = value.get_ptr<const std::string*>();
    if (!name) return {};
    if (*name == "CT") return Team::CT;
    if (*name == "T") return Team::T;
    return Team::UNKNOWN;
}

template<> inline std::optional<Activity> category(const Json& value) {
    const auto* name = value.get_ptr<const std::string*>();
    if (!name) return {};
    if (*name == "menu") return Activity::MENU;
    if (*name == "playing") return Activity::PLAYING;
    if (*name == "textinput") return Activity::TEXTINPUT;
    return Activity::UNKNOWN;
}

template<> inline std::optional<GameMode> category(const Json& value) {
    const auto* name = value.get_ptr<const std::string*>();
    if (!name) return {};
    if (*name == "competitive") return GameMode::COMPETITIVE;
    if (*name == "casual") return GameMode::CASUAL;
    if (*name == "deathmatch") return GameMode::DEATHMATCH;
    if (*name == "wingman" || *name == "scrimcomp2v2") return GameMode::WINGMAN;
    if (*name == "gungameprogressive") return GameMode::GUNGAMEPROGRESSIVE;
    if (*name == "custom") return GameMode::CUSTOM;
    return GameMode::UNKNOWN;
}

template<> inline std::optional<WeaponState> category(const Json& value) {
    const auto* name = value.get_ptr<const std::string*>();
    if (!name) return {};
    if (*name == "active") return WeaponState::ACTIVE;
    if (*name == "holstered") return WeaponState::HOLSTERED;
    if (*name == "reloading") return WeaponState::RELOADING;
    return WeaponState::UNKNOWN;
}

template<> inline std::optional<WeaponType> category(const Json& value) {
    const auto* name = value.get_ptr<const std::string*>();
    if (!name) return {};
    if (*name == "Pistol") return WeaponType::PISTOL;
    if (*name == "Submachine Gun") return WeaponType::SUBMACHINE_GUN;
    if (*name == "Shotgun") return WeaponType::SHOTGUN;
    if (*name == "Rifle") return WeaponType::RIFLE;
    if (*name == "SniperRifle") return WeaponType::SNIPER_RIFLE;
    if (*name == "Machine Gun") return WeaponType::MACHINE_GUN;
    if (*name == "Knife") return WeaponType::KNIFE;
    if (*name == "Grenade") return WeaponType::GRENADE;
    if (*name == "C4") return WeaponType::C4;
    if (*name == "Equipment") return WeaponType::EQUIPMENT;
    return WeaponType::UNKNOWN;
}

template<> inline std::optional<RoundBombStatus> category(const Json& value) {
    const auto* name = value.get_ptr<const std::string*>();
    if (!name) return {};
    if (*name == "planted") return RoundBombStatus::PLANTED;
    if (*name == "defused") return RoundBombStatus::DEFUSED;
    if (*name == "exploded") return RoundBombStatus::EXPLODED;
    return RoundBombStatus::UNKNOWN;
}

template<> inline std::optional<BombState> category(const Json& value) {
    const auto* name = value.get_ptr<const std::string*>();
    if (!name) return {};
    if (*name == "carried") return BombState::CARRIED;
    if (*name == "dropped") return BombState::DROPPED;
    if (*name == "planting") return BombState::PLANTING;
    if (*name == "planted") return BombState::PLANTED;
    if (*name == "defusing") return BombState::DEFUSING;
    if (*name == "defused") return BombState::DEFUSED;
    if (*name == "exploded") return BombState::EXPLODED;
    return BombState::UNKNOWN;
}

template<> inline std::optional<CountdownPhase> category(const Json& value) {
    const auto* name = value.get_ptr<const std::string*>();
    if (!name) return {};
    if (*name == "warmup") return CountdownPhase::WARMUP;
    if (*name == "freezetime") return CountdownPhase::FREEZETIME;
    if (*name == "live") return CountdownPhase::LIVE;
    if (*name == "over") return CountdownPhase::OVER;
    if (*name == "bomb") return CountdownPhase::BOMB;
    if (*name == "defuse") return CountdownPhase::DEFUSE;
    if (*name == "paused") return CountdownPhase::PAUSED;
    if (*name == "timeout_ct") return CountdownPhase::TIMEOUT_CT;
    if (*name == "timeout_t") return CountdownPhase::TIMEOUT_T;
    if (*name == "intermission") return CountdownPhase::INTERMISSION;
    if (*name == "gameover") return CountdownPhase::GAMEOVER;
    return CountdownPhase::UNKNOWN;
}

template<> inline std::optional<GrenadeType> category(const Json& value) {
    const auto* name = value.get_ptr<const std::string*>();
    if (!name) return {};
    if (*name == "smoke") return GrenadeType::SMOKE;
    if (*name == "flashbang") return GrenadeType::FLASHBANG;
    if (*name == "he") return GrenadeType::HE;
    if (*name == "frag") return GrenadeType::HE;
    if (*name == "decoy") return GrenadeType::DECOY;
    if (*name == "molotov") return GrenadeType::MOLOTOV;
    if (*name == "incendiary") return GrenadeType::INCENDIARY;
    if (*name == "firebomb") return GrenadeType::INCENDIARY;
    return GrenadeType::UNKNOWN;
}

inline std::optional<Provider> provider(const Json& object) {
    if (!object.is_object()) return {};
    Provider result;
    result.name = text(field(object, "name"));
    result.app_id = integer(field(object, "appid"));
    result.version = integer(field(object, "version"));
    result.steam_id = steam_id(field(object, "steamid"));
    result.timestamp = timestamp(field(object, "timestamp"));
    return result;
}

inline std::optional<TeamScore> team_score(const Json& object) {
    if (!object.is_object()) return {};
    TeamScore result;
    result.score = integer(field(object, "score"));
    result.consecutive_round_losses = integer(field(object, "consecutive_round_losses"));
    result.timeouts_remaining = integer(field(object, "timeouts_remaining"));
    result.matches_won_this_series = integer(field(object, "matches_won_this_series"));
    result.name = text(field(object, "name"));
    return result;
}

inline std::optional<Map> map(const Json& object) {
    if (!object.is_object()) return {};
    Map result;
    result.name = text(field(object, "name"));
    result.mode = category<GameMode>(field(object, "mode"));
    result.phase = category<MapPhase>(field(object, "phase"));
    result.current_round = integer(field(object, "round"));
    result.num_matches_to_win_series = integer(field(object, "num_matches_to_win_series"));
    if (auto ct = team_score(field(object, "team_ct"))) result.teams.emplace(Team::CT, *ct);
    if (auto t = team_score(field(object, "team_t"))) result.teams.emplace(Team::T, *t);
    const auto& wins = field(object, "round_wins");
    if (wins.is_object()) for (const auto& item : wins.items()) {
        const auto number = index(item.key());
        const auto outcome = text(item.value());
        if (!number || *number == 0 || !outcome) continue;
        Round round{*number, Team::UNKNOWN, WinMethod::UNKNOWN};
        const auto split = outcome->find("_win_");
        if (split != std::string::npos) {
            const auto side = outcome->substr(0, split);
            if (side == "ct") round.winning_team = Team::CT;
            if (side == "t") round.winning_team = Team::T;
            const auto method = outcome->substr(split + 5);
            if (method == "elimination") round.win_method = WinMethod::ELIMINATION;
            if (method == "defuse") round.win_method = WinMethod::DEFUSE;
            if (method == "bomb") round.win_method = WinMethod::BOMB;
            if (method == "time" || method == "timeout") round.win_method = WinMethod::TIMEOUT;
        }
        result.round_wins.emplace(*number, round);
    }
    return result;
}

inline std::optional<CurrentRound> round(const Json& object) {
    if (!object.is_object()) return {};
    CurrentRound result;
    result.phase = category<RoundPhase>(field(object, "phase"));
    result.winning_team = category<Team>(field(object, "win_team"));
    result.bomb = category<RoundBombStatus>(field(object, "bomb"));
    return result;
}

inline std::optional<PlayerState> player_state(const Json& object) {
    if (!object.is_object()) return {};
    PlayerState result;
    result.health = integer(field(object, "health"));
    result.armor = integer(field(object, "armor"));
    result.helmet = boolean(field(object, "helmet"));
    result.defuse_kit = boolean(field(object, "defusekit"));
    result.money = integer(field(object, "money"));
    result.equipment_value = integer(field(object, "equip_value"));
    result.flashed = integer(field(object, "flashed"));
    result.smoked = integer(field(object, "smoked"));
    result.burning = integer(field(object, "burning"));
    result.round_kills = integer(field(object, "round_kills"));
    result.round_headshot_kills = integer(field(object, "round_killhs"));
    result.health_c4_preview = integer(field(object, "health_c4_preview"));
    return result;
}

inline std::optional<MatchStats> stats(const Json& object) {
    if (!object.is_object()) return {};
    MatchStats result;
    result.kills = integer(field(object, "kills"));
    result.deaths = integer(field(object, "deaths"));
    result.assists = integer(field(object, "assists"));
    result.mvps = integer(field(object, "mvps"));
    result.score = integer(field(object, "score"));
    return result;
}

inline std::optional<Weapon> weapon(const Json& object) {
    if (!object.is_object()) return {};
    Weapon result;
    result.name = text(field(object, "name"));
    result.paintkit = text(field(object, "paintkit"));
    result.type = category<WeaponType>(field(object, "type"));
    result.state = category<WeaponState>(field(object, "state"));
    result.ammo_clip = integer(field(object, "ammo_clip"));
    result.ammo_clip_max = integer(field(object, "ammo_clip_max"));
    result.ammo_reserve = integer(field(object, "ammo_reserve"));
    return result;
}

inline std::optional<Player> player(const Json& object) {
    if (!object.is_object()) return {};
    Player result;
    result.steam_id = steam_id(field(object, "steamid"));
    result.name = text(field(object, "name"));
    result.clan = text(field(object, "clan"));
    result.team = category<Team>(field(object, "team"));
    result.activity = category<Activity>(field(object, "activity"));
    result.observer_slot = integer(field(object, "observer_slot"));
    result.state = player_state(field(object, "state"));
    result.match_stats = stats(field(object, "match_stats"));
    result.position = vector3<Position>(field(object, "position"));
    result.forward = vector3<Direction>(field(object, "forward"));
    const auto& weapons = field(object, "weapons");
    if (weapons.is_object()) {
        auto& inventory = result.weapons.emplace();
        for (const auto& item : weapons.items()) {
            if (item.key().compare(0, 7, "weapon_") != 0) continue;
            auto slot = index(std::string_view(item.key()).substr(7));
            auto equipped = weapon(item.value());
            if (slot && equipped) inventory.emplace(*slot, std::move(*equipped));
        }
    }
    return result;
}

inline std::optional<Bomb> bomb(const Json& object) {
    if (!object.is_object()) return {};
    Bomb result;
    result.state = category<BombState>(field(object, "state"));
    result.player = steam_id(field(object, "player"));
    result.position = vector3<Position>(field(object, "position"));
    result.countdown = seconds(field(object, "countdown"));
    return result;
}

inline std::optional<PhaseCountdown> phase_countdown(const Json& object) {
    if (!object.is_object()) return {};
    PhaseCountdown result;
    result.phase = category<CountdownPhase>(field(object, "phase"));
    result.remaining = seconds(field(object, "phase_ends_in"));
    return result;
}

inline std::optional<Grenade> grenade(const Json& object) {
    if (!object.is_object()) return {};
    Grenade result;
    result.type = category<GrenadeType>(field(object, "type"));
    result.owner = steam_id(field(object, "owner"));
    result.position = vector3<Position>(field(object, "position"));
    result.velocity = vector3<Velocity>(field(object, "velocity"));
    result.lifetime = seconds(field(object, "lifetime"));
    result.effect_time = seconds(field(object, "effect_time"));
    const auto& flames = field(object, "flames");
    if (flames.is_object()) for (const auto& item : flames.items()) {
        if (auto location = vector3<Position>(item.value())) result.flames.emplace(item.key(), *location);
    }
    return result;
}

inline Snapshot decode(const Json& object) {
    Snapshot result;
    result.provider = provider(field(object, "provider"));
    result.map = map(field(object, "map"));
    result.round = round(field(object, "round"));
    result.player = player(field(object, "player"));
    result.bomb = bomb(field(object, "bomb"));
    result.phase_countdown = phase_countdown(field(object, "phase_countdowns"));
    const auto& roster = field(object, "allplayers");
    if (roster.is_object()) {
        auto& players = result.all_players.emplace();
        for (const auto& entry : roster.items()) {
            if (auto member = player(entry.value())) {
                SteamId id{entry.key()};
                member->steam_id = id;
                players.emplace(id, std::move(*member));
            }
        }
    }
    const auto& entities = field(object, "grenades");
    if (entities.is_object()) {
        auto& grenades = result.grenades.emplace();
        for (const auto& entry : entities.items()) {
            if (auto entity = grenade(entry.value())) grenades.emplace(entry.key(), std::move(*entity));
        }
    }
    return result;
}

} // namespace gsi::detail
