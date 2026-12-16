#ifndef CS2_GSI_CONFIG_HPP
#define CS2_GSI_CONFIG_HPP

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_set>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifdef _MSC_VER
#pragma comment(lib, "advapi32.lib")
#endif
#endif

namespace gsi {

inline constexpr const char* default_cfg_filename = "gamestate_integration_cs2_gsi.cfg";

namespace detail {

inline std::string escape_vdf_string(std::string_view value) {
	std::string escaped;
	escaped.reserve(value.size());
	for (char ch : value) {
		if (ch == '\\' || ch == '"') {
			escaped.push_back('\\');
		}
		escaped.push_back(ch);
	}
	return escaped;
}

inline std::string normalize_path_key(const std::filesystem::path& path) {
	std::string key = path.lexically_normal().generic_string();
	while (key.size() > 1 && key.back() == '/') {
		if (key.size() == 3 && key[1] == ':') {
			break;
		}
		key.pop_back();
	}
#ifdef _WIN32
	for (char& ch : key) {
		ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
	}
#endif
	return key;
}

inline bool is_digits(std::string_view text) noexcept {
	if (text.empty()) {
		return false;
	}
	for (unsigned char ch : text) {
		if (!std::isdigit(ch)) {
			return false;
		}
	}
	return true;
}

inline bool read_file_bytes(const std::filesystem::path& path, std::string& out) {
	std::ifstream file(path, std::ios::binary | std::ios::ate);
	if (!file) {
		return false;
	}
	const std::ifstream::pos_type end_pos = file.tellg();
	if (end_pos < 0) {
		return false;
	}
	out.resize(static_cast<std::size_t>(end_pos));
	file.seekg(0, std::ios::beg);
	if (!out.empty() && !file.read(out.data(), static_cast<std::streamsize>(out.size()))) {
		return false;
	}
	return true;
}

inline bool next_vdf_string(std::string_view content, std::size_t& pos, std::string& token) {
	const std::size_t n = content.size();
	while (pos < n) {
		if (content[pos] == '/' && pos + 1 < n && content[pos + 1] == '/') {
			pos += 2;
			while (pos < n && content[pos] != '\n') {
				++pos;
			}
			continue;
		}
		if (content[pos] != '"') {
			++pos;
			continue;
		}
		token.clear();
		++pos;
		while (pos < n) {
			const char ch = content[pos++];
			if (ch == '\\' && pos < n) {
				token.push_back(content[pos++]);
				continue;
			}
			if (ch == '"') {
				return true;
			}
			token.push_back(ch);
		}
		return true;
	}
	return false;
}

template<typename Callback>
inline void scan_library_folders(const std::filesystem::path& vdf_path, Callback&& on_library) {
	std::string content;
	if (!read_file_bytes(vdf_path, content)) {
		return;
	}
	std::string key;
	std::string value;
	key.reserve(32);
	value.reserve(128);
	std::size_t pos = 0;
	if (!next_vdf_string(content, pos, key)) {
		return;
	}
	while (next_vdf_string(content, pos, value)) {
		if (!value.empty()
			&& (key == "path" || (is_digits(key) && value.find_first_of("/\\:") != std::string::npos))) {
			if (!on_library(std::filesystem::path(value))) {
				return;
			}
			if (!next_vdf_string(content, pos, key)) {
				return;
			}
		} else {
			key.swap(value);
		}
	}
}

inline std::vector<std::filesystem::path> parse_library_folders(const std::filesystem::path& vdf_path) {
	std::vector<std::filesystem::path> libraries;
	std::unordered_set<std::string> seen;
	scan_library_folders(vdf_path, [&](std::filesystem::path path) {
		std::string norm = normalize_path_key(path);
		if (!norm.empty() && seen.insert(std::move(norm)).second) {
			libraries.push_back(std::move(path));
		}
		return true;
	});
	return libraries;
}

#ifdef _WIN32
inline std::optional<std::filesystem::path> read_registry_path(HKEY root, const wchar_t* subkey, const wchar_t* value_name) {
	HKEY key = nullptr;
	if (RegOpenKeyExW(root, subkey, 0, KEY_READ, &key) != ERROR_SUCCESS) {
		return std::nullopt;
	}
	DWORD type = 0;
	DWORD size = 0;
	LONG status = RegQueryValueExW(key, value_name, nullptr, &type, nullptr, &size);
	if (status != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ) || size < sizeof(wchar_t)) {
		RegCloseKey(key);
		return std::nullopt;
	}
	std::wstring buffer(size / sizeof(wchar_t), L'\0');
	status = RegQueryValueExW(key, value_name, nullptr, &type, reinterpret_cast<LPBYTE>(buffer.data()), &size);
	RegCloseKey(key);
	if (status != ERROR_SUCCESS) {
		return std::nullopt;
	}
	while (!buffer.empty() && buffer.back() == L'\0') {
		buffer.pop_back();
	}
	if (buffer.empty()) {
		return std::nullopt;
	}
	return std::filesystem::path(std::move(buffer));
}
#endif

inline std::optional<std::filesystem::path> cs2_cfg_in_library(const std::filesystem::path& lib) {
	std::error_code ec;
	auto cfg_dir = lib / "steamapps" / "common" / "Counter-Strike Global Offensive" / "game" / "csgo" / "cfg";
	if (std::filesystem::is_directory(cfg_dir, ec)) {
		return cfg_dir;
	}
	return std::nullopt;
}

inline bool write_cfg_if_missing(
	const std::filesystem::path& cfg_dir,
	int port,
	std::string_view token,
	std::ostream& out);

} // namespace detail

inline std::string build_cfg_content(int port = 3000, std::string_view token = {}) {
	static constexpr std::string_view head = "\"cs2-gsi\"\n{\n\t\"uri\" \"http://127.0.0.1:";
	static constexpr std::string_view mid =
		"/\"\n"
		"\t\"timeout\" \"5.0\"\n"
		"\t\"buffer\" \"0.1\"\n"
		"\t\"throttle\" \"0.1\"\n"
		"\t\"heartbeat\" \"10.0\"\n";
	static constexpr std::string_view tail =
		"\t\"data\"\n"
		"\t{\n"
		"\t\t\"provider\" \"1\"\n"
		"\t\t\"map\" \"1\"\n"
		"\t\t\"map_round_wins\" \"1\"\n"
		"\t\t\"round\" \"1\"\n"
		"\t\t\"player_id\" \"1\"\n"
		"\t\t\"player_state\" \"1\"\n"
		"\t\t\"player_weapons\" \"1\"\n"
		"\t\t\"player_match_stats\" \"1\"\n"
		"\t\t\"player_position\" \"1\"\n"
		"\t\t\"allplayers_id\" \"1\"\n"
		"\t\t\"allplayers_state\" \"1\"\n"
		"\t\t\"allplayers_weapons\" \"1\"\n"
		"\t\t\"allplayers_match_stats\" \"1\"\n"
		"\t\t\"allplayers_position\" \"1\"\n"
		"\t\t\"phase_countdowns\" \"1\"\n"
		"\t\t\"grenades\" \"1\"\n"
		"\t\t\"bomb\" \"1\"\n"
		"\t}\n"
		"}\n";

	char port_buf[16];
	const int port_len = std::snprintf(port_buf, sizeof(port_buf), "%d", port);
	const std::string escaped_token = token.empty() ? std::string{} : detail::escape_vdf_string(token);

	std::string result;
	result.reserve(head.size() + 16 + mid.size() + tail.size() + (token.empty() ? 0 : escaped_token.size() + 32));
	result.append(head);
	if (port_len > 0) {
		result.append(port_buf, static_cast<std::size_t>(port_len));
	}
	result.append(mid);
	if (!escaped_token.empty()) {
		result.append("\t\"auth\"\n\t{\n\t\t\"token\" \"");
		result.append(escaped_token);
		result.append("\"\n\t}\n");
	}
	result.append(tail);
	return result;
}

inline bool detail::write_cfg_if_missing(
	const std::filesystem::path& cfg_dir,
	int port,
	std::string_view token,
	std::ostream& out) {
	const auto cfg_path = cfg_dir / default_cfg_filename;
	std::error_code ec;
	if (std::filesystem::exists(cfg_path, ec)) {
		return !ec;
	}
	if (ec) {
		return false;
	}

	std::ofstream file(cfg_path, std::ios::binary);
	if (!file) {
		return false;
	}
	const std::string content = build_cfg_content(port, token);
	file.write(content.data(), static_cast<std::streamsize>(content.size()));
	file.flush();
	if (!file.good()) {
		return false;
	}
	out << "[INFO] " << default_cfg_filename << " not found in " << cfg_dir.string() << "; created it\n";
	return true;
}

inline std::optional<std::filesystem::path> resolve_cfg_dir(const std::filesystem::path& game_or_cfg_dir) {
	std::error_code ec;
	auto nested = game_or_cfg_dir / "game" / "csgo" / "cfg";
	if (std::filesystem::is_directory(nested, ec)) {
		return nested;
	}
	nested = game_or_cfg_dir / "csgo" / "cfg";
	if (std::filesystem::is_directory(nested, ec)) {
		return nested;
	}
	if (std::filesystem::is_directory(game_or_cfg_dir, ec)) {
		return game_or_cfg_dir;
	}
	return std::nullopt;
}

inline std::optional<std::filesystem::path> find_cs2_cfg_dir_in_libraries(
	const std::vector<std::filesystem::path>& library_roots) {
	for (const auto& lib : library_roots) {
		if (auto cfg_dir = detail::cs2_cfg_in_library(lib)) {
			return cfg_dir;
		}
	}
	return std::nullopt;
}

inline std::optional<std::filesystem::path> find_cs2_cfg_dir() {
	std::unordered_set<std::string> seen_roots;
	std::unordered_set<std::string> seen_libs;
	std::optional<std::filesystem::path> found;
	std::error_code ec;

	auto check_library = [&](const std::filesystem::path& lib) -> bool {
		std::string key = detail::normalize_path_key(lib);
		if (key.empty() || !seen_libs.insert(std::move(key)).second) {
			return true;
		}
		if (auto cfg_dir = detail::cs2_cfg_in_library(lib)) {
			found = std::move(cfg_dir);
			return false;
		}
		return true;
	};

	auto check_steam_root = [&](const std::filesystem::path& steam_root) -> bool {
		std::string key = detail::normalize_path_key(steam_root);
		if (key.empty() || !seen_roots.insert(std::move(key)).second) {
			return false;
		}
		if (!std::filesystem::is_directory(steam_root, ec)) {
			return false;
		}
		if (!check_library(steam_root)) {
			return true;
		}
		detail::scan_library_folders(steam_root / "steamapps" / "libraryfolders.vdf", check_library);
		return found.has_value();
	};

#ifdef _WIN32
	if (auto path = detail::read_registry_path(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath")) {
		if (check_steam_root(*path)) {
			return found;
		}
	}
	if (auto path = detail::read_registry_path(HKEY_LOCAL_MACHINE, L"SOFTWARE\\WOW6432Node\\Valve\\Steam", L"InstallPath")) {
		if (check_steam_root(*path)) {
			return found;
		}
	}
	if (auto path = detail::read_registry_path(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Valve\\Steam", L"InstallPath")) {
		if (check_steam_root(*path)) {
			return found;
		}
	}
	for (const char* fallback : {
			"C:/Program Files (x86)/Steam",
			"D:/Program Files (x86)/Steam",
			"C:/Program Files/Steam",
			"D:/Program Files/Steam",
			"C:/Steam",
			"D:/Steam"
		}) {
		if (check_steam_root(std::filesystem::path(fallback))) {
			return found;
		}
	}
#else
	if (const char* home = std::getenv("HOME")) {
		const std::filesystem::path home_path(home);
#ifdef __APPLE__
		if (check_steam_root(home_path / "Library" / "Application Support" / "Steam")) {
			return found;
		}
#else
		for (const auto& candidate : {
				home_path / ".steam" / "steam",
				home_path / ".local" / "share" / "Steam",
				home_path / ".var" / "app" / "com.valvesoftware.Steam" / ".local" / "share" / "Steam"
			}) {
			if (check_steam_root(candidate)) {
				return found;
			}
		}
#endif
	}
#endif
	return std::nullopt;
}

inline bool ensure_cfg(
	const std::filesystem::path& game_or_cfg_dir,
	int port = 3000,
	std::string_view token = {},
	std::ostream& out = std::cout) {
	const auto cfg_dir = resolve_cfg_dir(game_or_cfg_dir);
	if (!cfg_dir) {
		return false;
	}
	return detail::write_cfg_if_missing(*cfg_dir, port, token, out);
}

inline bool ensure_cfg(int port = 3000, std::string_view token = {}, std::ostream& out = std::cout) {
	const auto cfg_dir = find_cs2_cfg_dir();
	if (!cfg_dir) {
		return false;
	}
	return detail::write_cfg_if_missing(*cfg_dir, port, token, out);
}

} // namespace gsi

#endif
