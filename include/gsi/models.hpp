// Counter-Strike 2 Game State Integration domain models (C++17).
#pragma once

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>

namespace gsi {

// An empty optional means the feed omitted the field. UNKNOWN is a present
// categorical value outside the known vocabulary.
enum class MapPhase { WARMUP, LIVE, INTERMISSION, GAMEOVER, UNKNOWN };
enum class RoundPhase { FREEZETIME, LIVE, OVER, UNKNOWN };
enum class Team { CT, T, UNKNOWN };
enum class WinMethod { ELIMINATION, DEFUSE, BOMB, TIMEOUT, UNKNOWN };
enum class Activity { MENU, PLAYING, TEXTINPUT, UNKNOWN };
enum class GameMode { COMPETITIVE, CASUAL, DEATHMATCH, WINGMAN, GUNGAMEPROGRESSIVE, CUSTOM, UNKNOWN }; // Premier isn't included here because CS2 treats premier as a competitive match.
enum class WeaponState { ACTIVE, HOLSTERED, RELOADING, UNKNOWN };
enum class WeaponType {
    PISTOL, SUBMACHINE_GUN, SHOTGUN, RIFLE, SNIPER_RIFLE, MACHINE_GUN,
    KNIFE, GRENADE, C4, EQUIPMENT, UNKNOWN
};
enum class RoundBombStatus { PLANTED, DEFUSED, EXPLODED, UNKNOWN };
enum class BombState { CARRIED, DROPPED, PLANTING, PLANTED, DEFUSING, DEFUSED, EXPLODED, UNKNOWN };
enum class CountdownPhase {
    WARMUP, FREEZETIME, LIVE, OVER, BOMB, DEFUSE, PAUSED, TIMEOUT_CT,
    TIMEOUT_T, INTERMISSION, GAMEOVER, UNKNOWN
};
enum class GrenadeType { SMOKE, FLASHBANG, HE, DECOY, MOLOTOV, INCENDIARY, UNKNOWN };

struct SteamId {
    std::string value;
    friend bool operator<(const SteamId& a, const SteamId& b) { return a.value < b.value; }
    friend bool operator==(const SteamId& a, const SteamId& b) { return a.value == b.value; }
};

struct Position { double x{}, y{}, z{}; };
struct Direction { double x{}, y{}, z{}; };
struct Velocity { double x{}, y{}, z{}; };
using Seconds = std::chrono::duration<double>;
using UnixTime = std::chrono::time_point<std::chrono::system_clock, std::chrono::seconds>;

struct Provider {
    std::optional<std::string> name;
    std::optional<int> app_id;
    std::optional<int> version;
    std::optional<SteamId> steam_id;
    std::optional<UnixTime> timestamp;
};

struct TeamScore {
    std::optional<int> score;
    std::optional<int> consecutive_round_losses;
    std::optional<int> timeouts_remaining;
    std::optional<int> matches_won_this_series;
    std::optional<std::string> name;
};

struct Round {
    int number{}; // One-based completed round in map.round_wins.
    std::optional<Team> winning_team;
    std::optional<WinMethod> win_method;
};

struct Map {
    std::optional<std::string> name; // Includes custom and workshop map names.
    std::optional<GameMode> mode;
    std::optional<MapPhase> phase;
    std::optional<int> current_round; // Raw map.round counter starts at zero.
    std::optional<int> num_matches_to_win_series;
    std::map<Team, TeamScore> teams;
    std::map<int, Round> round_wins; // Key is the one-based round number.
};

struct CurrentRound {
    std::optional<RoundPhase> phase;
    std::optional<Team> winning_team;
    std::optional<RoundBombStatus> bomb;
};

struct PlayerState {
    std::optional<int> health, armor;
    std::optional<bool> helmet, defuse_kit;
    std::optional<int> money, equipment_value;
    std::optional<int> flashed, smoked, burning;
    std::optional<int> round_kills, round_headshot_kills;
    std::optional<int> health_c4_preview;
};

struct MatchStats {
    std::optional<int> kills, deaths, assists, mvps, score;
};

struct Weapon {
    std::optional<std::string> name, paintkit;
    std::optional<WeaponType> type;
    std::optional<WeaponState> state;
    std::optional<int> ammo_clip, ammo_clip_max, ammo_reserve;
};

// Keys are the numeric suffixes of weapon_N slots, not weapon identities.
using Inventory = std::map<int, Weapon>;

struct Player {
    std::optional<SteamId> steam_id;
    std::optional<std::string> name, clan;
    std::optional<Team> team;
    std::optional<Activity> activity;
    std::optional<int> observer_slot;
    std::optional<PlayerState> state;
    std::optional<MatchStats> match_stats;
    std::optional<Inventory> weapons;
    std::optional<Position> position;
    std::optional<Direction> forward;
};

// Observer data is modeled separately from the ordinary round.bomb status.
struct Bomb {
    std::optional<BombState> state;
    std::optional<SteamId> player;
    std::optional<Position> position;
    std::optional<Seconds> countdown;
};

struct PhaseCountdown {
    std::optional<CountdownPhase> phase;
    std::optional<Seconds> remaining;
};

struct Grenade {
    std::optional<GrenadeType> type;
    std::optional<SteamId> owner;
    std::optional<Position> position;
    std::optional<Velocity> velocity;
    std::optional<Seconds> lifetime, effect_time;
    std::map<std::string, Position> flames;
};

using Roster = std::map<SteamId, Player>;
using Grenades = std::map<std::string, Grenade>;

struct Snapshot {
    std::optional<Provider> provider;
    std::optional<Map> map;
    std::optional<CurrentRound> round;
    std::optional<Player> player; // Observed player, possibly different from provider.steam_id.
    std::optional<Roster> all_players;
    std::optional<Bomb> bomb;
    std::optional<PhaseCountdown> phase_countdown;
    std::optional<Grenades> grenades; // Keyed by entity identifier.
};

// Typed changes between snapshots.
template<class T>
struct Change { T previous; T current; };

struct HealthChange { Player player; Change<int> health; };
struct ArmorChange { Player player; Change<int> armor; };
struct MoneyChange { Player player; Change<int> money; };

struct KillInfo { Player killer; std::optional<Player> victim; std::optional<Weapon> weapon; Change<int> match_kills; };
struct DeathInfo { Player victim; std::optional<Player> killer; std::optional<Weapon> weapon; Change<int> match_deaths; };
struct AssistInfo {
    Change<int> match_assists;
    Player assister;
    std::optional<Player> killer, victim;
    std::optional<Weapon> weapon;
};

struct WeaponFire { Player shooter; Weapon weapon; Change<int> clip; };
struct RoundStart { Map map; CurrentRound round; };
struct RoundPhaseChange { Map map; Change<RoundPhase> phase; };
struct MapPhaseChange { Map map; Change<MapPhase> phase; };
struct RoundBombChange { Change<std::optional<RoundBombStatus>> status; };
struct BombStateChange { Change<std::optional<BombState>> state; };


struct BombPlanting { Bomb bomb; };
struct BombDefusing { Bomb bomb; };
struct BombPlanted { Map map; CurrentRound round; };
struct BombDefused { Map map; CurrentRound round; };
struct BombExploded { Map map; CurrentRound round; };

struct RoundResult { Map map; Round completed_round; };

struct ListenerOptions {
    int port = 3000;
    std::string auth_token;
    bool auto_create_config = true;
    std::optional<std::filesystem::path> game_directory;
};

enum class ErrorKind { CONFIGURATION, CALLBACK_EXCEPTION };
struct ListenerError { ErrorKind kind; std::string message; };

struct ProviderUpdate { std::optional<Provider> provider; };
struct MapUpdate { std::optional<Map> map; };
struct CurrentRoundUpdate { std::optional<CurrentRound> round; };
struct PlayerUpdate { std::optional<Player> player; };
struct RosterUpdate { std::optional<Roster> all_players; };
struct BombUpdate { std::optional<Bomb> bomb; };
struct PhaseCountdownUpdate { std::optional<PhaseCountdown> phase_countdown; };
struct GrenadesUpdate { std::optional<Grenades> grenades; };

} // namespace gsi

