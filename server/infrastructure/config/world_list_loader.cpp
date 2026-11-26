#include "world_list_loader.h"

#include <charconv>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace infrastructure::config
{
namespace
{
constexpr std::string_view WORLD_SECTION{ "world" };

std::string_view trim(const std::string_view value)
{
	const std::size_t first = value.find_first_not_of(" \t\r\n");
	if (first == std::string_view::npos) {
		return {};
	}
	const std::size_t last = value.find_last_not_of(" \t\r\n");
	return value.substr(first, last - first + 1);
}

std::optional<std::string> parse_string(const std::string_view value)
{
	const std::string_view text = trim(value);
	if (text.size() < 2) {
		return std::nullopt;
	}
	const char quote = text.front();
	if (quote != '\'' && quote != '"') {
		return std::nullopt;
	}
	const std::size_t end = text.find(quote, 1);
	if (end == std::string_view::npos) {
		return std::nullopt;
	}
	return std::string{ text.substr(1, end - 1) };
}

std::optional<uint32_t> parse_uint(const std::string_view value)
{
	std::string_view text = trim(value);
	const std::size_t comment = text.find('#');
	if (comment != std::string_view::npos) {
		text = trim(text.substr(0, comment));
	}
	if (!text.empty() && text.front() == '+') {
		text.remove_prefix(1);
	}

	std::string digits;
	digits.reserve(text.size());
	for (const char digit : text) {
		if (digit != '_') {
			digits.push_back(digit);
		}
	}

	uint32_t result{};
	const auto [end, error] = std::from_chars(
		digits.data(), digits.data() + digits.size(), result);
	if (error != std::errc{} || end != digits.data() + digits.size()) {
		return std::nullopt;
	}
	return result;
}
} // namespace

std::vector<WorldEntry>
WorldListLoader::load(const std::string &maps_dir,
		      const uint32_t max_players_limit) const
{
	std::vector<WorldEntry> worlds;
	for (const auto &file : std::filesystem::directory_iterator(maps_dir)) {
		if (file.path().extension() != ".toml") {
			continue;
		}
		const std::string path = file.path().string();
		const std::optional<WorldMetadata> metadata =
			read_metadata(path);
		if (!metadata.has_value()) {
			std::cerr << "Mapa ignorado (falta [world] válido): "
				  << path << std::endl;
			continue;
		}

		uint32_t limit = metadata->max_players;
		if (limit > max_players_limit) {
			limit = max_players_limit;
		}
		worlds.push_back(WorldEntry{ .name = metadata->name,
					     .max_players = limit,
					     .path = path });
	}
	if (worlds.empty()) {
		throw WorldLoadError("No hay mapas válidos en " + maps_dir);
	}
	return worlds;
}

std::optional<WorldListLoader::WorldMetadata>
WorldListLoader::read_metadata(const std::string &path) const
{
	std::ifstream file(path);
	if (!file) {
		return std::nullopt;
	}

	bool in_world = false;
	std::optional<std::string> name;
	std::optional<uint32_t> max_players;
	std::string line;
	while (std::getline(file, line) && !(name && max_players)) {
		const std::string_view text = trim(line);
		if (text.empty() || text.front() == '#') {
			continue;
		}
		if (text.front() == '[') {
			const std::size_t close = text.find(']');
			in_world = close != std::string_view::npos &&
				   trim(text.substr(1, close - 1)) ==
					   WORLD_SECTION;
			continue;
		}
		if (!in_world) {
			continue;
		}

		const std::size_t equals = text.find('=');
		if (equals == std::string_view::npos) {
			continue;
		}
		const std::string_view key = trim(text.substr(0, equals));
		const std::string_view value = text.substr(equals + 1);
		if (key == "name") {
			name = parse_string(value);
		} else if (key == "max_players") {
			max_players = parse_uint(value);
		}
	}

	if (!name.has_value() || name->empty() || !max_players.has_value() ||
	    *max_players == 0) {
		return std::nullopt;
	}
	return WorldMetadata{ .name = *name, .max_players = *max_players };
}
} // namespace infrastructure::config
