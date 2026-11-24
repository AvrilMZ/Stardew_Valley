#include "match_storage.h"

#include <filesystem>
#include <fstream>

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

} // namespace infrastructure::persistence
