# cs2-gsi

A header-only C++17 library for Counter-Strike 2 Game State Integration. Derive from `gsi::Listener` to receive typed events for player stats, round results, and bomb activity. The library runs the local HTTP server, decodes CS2's JSON snapshots, and detects changes between updates.

## Install with CMake

Add this to your project's `CMakeLists.txt` after defining your executable. Replace `my_app` with your target name. Requires CMake 3.24 or newer.

```cmake
include(FetchContent)
FetchContent_Declare(
    cs2_gsi
    GIT_REPOSITORY https://github.com/RequiemB/cs2-gsi.git
    GIT_TAG d604f4c5bffcc3236733aa4fe5535b28e2a790d9
)
FetchContent_MakeAvailable(cs2_gsi)
target_link_libraries(my_app PRIVATE gsi::gsi)
```

If you keep the repository in your source tree, use `add_subdirectory(path/to/cs2-gsi)` and link the same `gsi::gsi` target.

## Listen for player events

```cpp
#include <cs2-gsi>
#include <iostream>

class MatchListener : public gsi::Listener {
    void on_money_change(const gsi::MoneyChange& event) override {
        std::cout << event.player.name.value_or("Unknown player")
                  << ": $" << event.money.previous
                  << " -> $" << event.money.current << '\n';
    }
};

int main() {
    MatchListener listener;
    listener.run();
}
```

Run the application before launching CS2. By default, the listener searches for your CS2 installation, creates `gamestate_integration_cs2_gsi.cfg` if it is missing, and listens on `127.0.0.1:3000`. If the config was created while CS2 was open, restart the game so it loads the file.

The example prints the observed player's name and both balances whenever their money changes. While spectating, that player can be the teammate you are watching.

For more documentation, check out the [wiki](https://github.com/RequiemB/cs2-gsi/wiki).

## Examples

- [Player economy](examples/player_economy.cpp) logs changes to the observed player's balance.
- [Round results](examples/round_results.cpp) prints the winning side and how each round ended.

## License

[MIT](LICENSE)
