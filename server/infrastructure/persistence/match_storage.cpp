#include "match_storage.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

#include "server/domain/player/player.h"

namespace infrastructure::persistence
{

MatchStorage::MatchStorage(const std::string &saves_dir)
	: saves_dir(saves_dir)
{
}

void MatchStorage::save(
	const core::MatchId &match_id, const std::string &match_name,
	const std::string &world_name, std::uint32_t day,
	const std::unordered_map<core::PlayerId, std::string> &usernames,
	domain::world::World &world)
{
	std::filesystem::create_directories(saves_dir);
	toml::table root;
	write_match(root, match_id, match_name, world_name, day);
	write_players(root, usernames, world);

	const std::string final_path =
		saves_dir + "/" + match_id.value() + ".toml";
	const std::string tmp_path = final_path + ".tmp";

	std::ofstream file(tmp_path);
	file << root; // Se vuelca el contenido al toml
	file.close(); // Se termina de escribir en el disco

	if (!file) {
		throw SaveError(match_id.value());
	}
	std::filesystem::rename(tmp_path, final_path);
}

std::vector<SavedMatch> MatchStorage::load_all() const
{
	std::vector<SavedMatch> result;
	if (!std::filesystem::exists(saves_dir)) {
		return result;
	}

	for (const auto &entry :
	     std::filesystem::directory_iterator(saves_dir)) {
		if (entry.path().extension() != ".toml") {
			continue;
		}
		try {
			result.push_back(load_file(entry.path().string()));
		} catch (const toml::parse_error &error) {
			std::cerr << "Partida ignorada (TOML inválido): "
				  << entry.path() << std::endl;
		}
	}
	return result;
}

SavedMatch MatchStorage::load_file(const std::string &path) const
{
	const toml::table root = toml::parse_file(path);
	SavedMatch saved{};
	read_match(root, saved);
	return saved;
}

void MatchStorage::write_match(toml::table &root, const core::MatchId &match_id,
			       const std::string &match_name,
			       const std::string &world_name,
			       std::uint32_t day) const
{
	root.insert("match", toml::table{ { "id", match_id.value() },
					  { "name", match_name },
					  { "world", world_name },
					  { "day", day } });
}

void MatchStorage::read_match(const toml::table &root, SavedMatch &saved) const
{
	saved.id = core::MatchId{ root["match"]["id"].value_or(std::string{}) };
	saved.name = root["match"]["name"].value_or(std::string{});
	saved.world = root["match"]["world"].value_or(std::string{});
	saved.day = root["match"]["day"].value_or(std::uint32_t{ 1 });
}

void MatchStorage::write_players(
	toml::table &root,
	const std::unordered_map<core::PlayerId, std::string> &usernames,
	domain::world::World &world) const
{
	toml::array players;
	for (const auto &[id, username] : usernames) {
		domain::player::Player *player = world.find_player(id);
		if (!player) {
			player = world.find_disconnected_player(id);
		}
		if (!player) {
			continue;
		}
		const Customization::Character &character =
			player->get_character();
		const Customization::Appearance &appearance =
			character.appearance;

		toml::table player_table{
			{ "username", username },
			{ "id", id.value() },
			{ "name", character.name },
			{ "hair", appearance.hair },
			{ "shirt", appearance.shirt },
			{ "pants", appearance.pants },
			{ "accessory", appearance.accessory },
			{ "hat", appearance.hat },
			{ "hair_color",
			  toml::table{ { "r", appearance.hair_color.r },
				       { "g", appearance.hair_color.g },
				       { "b", appearance.hair_color.b } } }
		};
		player_table.is_inline(true);
		players.push_back(player_table);
	}
	root.insert("players", players);
}

} // namespace infrastructure::persistence
