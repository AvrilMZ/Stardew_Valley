#include "match_storage.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

namespace infrastructure::persistence
{

MatchStorage::MatchStorage(const std::string &saves_dir)
	: saves_dir(saves_dir)
{
}

void MatchStorage::save(const core::MatchId &match_id,
			const std::string &match_name,
			const std::string &world_name, std::uint32_t day)
{
	std::filesystem::create_directories(saves_dir);
	toml::table root;
	write_match(root, match_id, match_name, world_name, day);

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

void MatchStorage::read_match(const toml::table &root, SavedMatch &saved) const
{
	saved.id = core::MatchId{ root["match"]["id"].value_or(std::string{}) };
	saved.name = root["match"]["name"].value_or(std::string{});
	saved.world = root["match"]["world"].value_or(std::string{});
	saved.day = root["match"]["day"].value_or(std::uint32_t{ 1 });
}

} // namespace infrastructure::persistence
