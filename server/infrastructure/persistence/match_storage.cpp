#include "match_storage.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

#include "server/infrastructure/config/toml_utils.h"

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
	domain::world::World &world,
	const std::vector<domain::animal::Animal> &animals,
	const std::vector<domain::community::SetStatus> &sets)
{
	std::filesystem::create_directories(saves_dir);
	toml::table root;
	write_match(root, match_id, match_name, world_name, day);
	write_players(root, usernames, world);
	write_tiles(root, world);
	write_decorations(root, world);
	write_animals(root, animals);
	write_community(root, sets);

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
	read_players(root, saved);
	read_tiles(root, saved);
	read_decorations(root, saved);
	read_animals(root, saved);
	read_community(root, saved);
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
			{ "appearance", write_appearance(appearance) },
			{ "gold", player->get_gold() },
			{ "vitals", write_vitals(*player) },
			{ "inventory",
			  write_inventory(player->get_inventory()) },
		};
		player_table.is_inline(true);
		players.push_back(player_table);
	}
	root.insert("players", players);
}

toml::table MatchStorage::write_appearance(
	const Customization::Appearance &appearance) const
{
	return toml::table{ { "hair", appearance.hair },
			    { "shirt", appearance.shirt },
			    { "pants", appearance.pants },
			    { "accessory", appearance.accessory },
			    { "hat", appearance.hat },
			    { "hair_color",
			      toml::table{
				      { "r", appearance.hair_color.r },
				      { "g", appearance.hair_color.g },
				      { "b", appearance.hair_color.b } } } };
}

toml::table
MatchStorage::write_vitals(const domain::player::Player &player) const
{
	return toml::table{
		{ "health", player.get_health() },
		{ "max_health", player.get_max_health() },
		{ "energy", player.get_energy() },
		{ "max_energy", player.get_max_energy() },
	};
}

toml::array MatchStorage::write_inventory(
	const domain::inventory::Inventory &inventory) const
{
	toml::array slots;
	for (std::size_t i = 0; i < inventory.capacity(); i++) {
		const domain::inventory::InventorySlot &slot = inventory.at(i);
		if (slot.empty()) {
			continue;
		}
		toml::table slot_table{ { "slot",
					  static_cast<std::int64_t>(i) },
					{ "id", slot.id.value() },
					{ "quantity", slot.quantity },
					{ "max_stack", slot.max_stack },
					{ "quality", slot.quality } };
		slots.push_back(slot_table);
	}
	return slots;
}

void MatchStorage::write_tiles(toml::table &root,
			       const domain::world::World &world) const
{
	toml::array tilled_tiles;
	for (const auto &map : world.all_maps()) {
		for (const auto &pos : map->tilled_positions()) {
			toml::table tile_table{
				{ "map", map->get_id().value() },
				{ "x", pos.x },
				{ "y", pos.y },
			};
			const domain::farming::Crop *crop = map->crop_at(pos);
			if (crop) {
				tile_table.insert("crop", write_crop(*crop));
			}
			tile_table.is_inline(true);
			tilled_tiles.push_back(tile_table);
		}
	}
	root.insert("tiles", tilled_tiles);
}

toml::table MatchStorage::write_crop(const domain::farming::Crop &crop) const
{
	return toml::table{ { "id", crop.get_definition().id },
			    { "growth_days_done", crop.get_growth_days_done() },
			    { "cycle_days", crop.get_cycle_days() },
			    { "watered_days", crop.get_watered_days() },
			    { "days_ready", crop.get_days_ready() },
			    { "regrowing", crop.is_regrowing() },
			    { "harvested", crop.was_harvested() } };
}

void MatchStorage::write_decorations(toml::table &root,
				     const domain::world::World &world) const
{
	toml::array decorations;
	for (const auto &map : world.all_maps()) {
		for (const auto &placeable : map->get_all_placeables()) {
			if (placeable->get_type().value() == "bed") {
				continue;
			}
			toml::table decoration_table{
				{ "map", map->get_id().value() },
				{ "type", placeable->get_type().value() },
				{ "x", placeable->get_position().coordinate.x },
				{ "y", placeable->get_position().coordinate.y },
			};
			const auto *chest =
				dynamic_cast<const domain::decoration::Chest *>(
					placeable);
			if (chest != nullptr) {
				decoration_table.insert(
					"inventory",
					write_inventory(
						chest->get_inventory()));
			}
			decoration_table.is_inline(true);
			decorations.push_back(decoration_table);
		}
	}
	root.insert("decorations", decorations);
}

void MatchStorage::write_animals(
	toml::table &root,
	const std::vector<domain::animal::Animal> &animals_to_save) const
{
	toml::array animals;
	for (const auto &animal : animals_to_save) {
		toml::table animal_table{
			{ "species", animal.get_species().value() },
			{ "days_since_production",
			  animal.get_days_since_production() },
			{ "pending_products", animal.pending_products() },
		};
		animal_table.is_inline(true);
		animals.push_back(animal_table);
	}
	root.insert("animals", animals);
}

void MatchStorage::write_community(
	toml::table &root,
	const std::vector<domain::community::SetStatus> &sets) const
{
	toml::array community_sets;
	for (const auto &set : sets) {
		if (set.definition == nullptr) {
			continue;
		}
		toml::table set_table{
			{ "id", set.definition->id },
			{ "completed", set.complete },
			{ "claimed", set.claimed },
		};
		toml::array requirements;
		for (const auto &sv_req : set.requirements) {
			toml::table requirement_table{
				{ "current", sv_req.current },
				{ "completed", sv_req.complete },
			};
			requirements.push_back(requirement_table);
		}
		set_table.insert("requirements", requirements);
		set_table.is_inline(true);
		community_sets.push_back(set_table);
	}
	root.insert("community_sets", community_sets);
}

void MatchStorage::read_match(const toml::table &root, SavedMatch &saved) const
{
	saved.id = core::MatchId{ root["match"]["id"].value_or(std::string{}) };
	saved.name = root["match"]["name"].value_or(std::string{});
	saved.world = root["match"]["world"].value_or(std::string{});
	saved.day = root["match"]["day"].value_or(std::uint32_t{ 1 });
}

void MatchStorage::read_players(const toml::table &root,
				SavedMatch &saved) const
{
	config::TomlUtils::for_each_table(
		root, "players",
		[this, &saved](const toml::table &player_table) {
			SavedPlayer player{};
			player.username = player_table["username"].value_or(
				std::string{});
			player.id = core::PlayerId{ player_table["id"].value_or(
				std::uint16_t{ 0 }) };
			player.character.name =
				player_table["name"].value_or(std::string{});
			player.character.appearance =
				read_appearance(player_table);
			player.gold = player_table["gold"].value_or(
				std::int32_t{ 0 });
			player.vitals = read_vitals(player_table);
			player.inventory = read_inventory(player_table);
			saved.players.push_back(player);
		});
}

Customization::Appearance
MatchStorage::read_appearance(const toml::table &player_table) const
{
	Customization::Appearance appearance{};
	appearance.hair = static_cast<Customization::Hair>(
		player_table["appearance"]["hair"].value_or(std::uint8_t{ 0 }));
	appearance.shirt = static_cast<Customization::Shirt>(
		player_table["appearance"]["shirt"].value_or(
			std::uint8_t{ 0 }));
	appearance.pants = static_cast<Customization::Pants>(
		player_table["appearance"]["pants"].value_or(
			std::uint8_t{ 0 }));
	appearance.accessory = static_cast<Customization::Accessory>(
		player_table["appearance"]["accessory"].value_or(
			std::uint8_t{ 0 }));
	appearance.hat = static_cast<Customization::Hat>(
		player_table["appearance"]["hat"].value_or(std::uint8_t{ 0 }));
	appearance.hair_color.r =
		player_table["appearance"]["hair_color"]["r"].value_or(
			std::uint8_t{ 0 });
	appearance.hair_color.g =
		player_table["appearance"]["hair_color"]["g"].value_or(
			std::uint8_t{ 0 });
	appearance.hair_color.b =
		player_table["appearance"]["hair_color"]["b"].value_or(
			std::uint8_t{ 0 });
	return appearance;
}

domain::player::Vitals
MatchStorage::read_vitals(const toml::table &player_table) const
{
	domain::player::Vitals vitals{};
	vitals.health = player_table["vitals"]["health"].value_or(0);
	vitals.max_health = player_table["vitals"]["max_health"].value_or(0);
	vitals.energy = player_table["vitals"]["energy"].value_or(0);
	vitals.max_energy = player_table["vitals"]["max_energy"].value_or(0);
	return vitals;
}

std::vector<SavedSlot>
MatchStorage::read_inventory(const toml::table &player_table) const
{
	std::vector<SavedSlot> slots;
	config::TomlUtils::for_each_table(
		player_table, "inventory",
		[&slots](const toml::table &slot_table) {
			SavedSlot saved_slot{};
			saved_slot.slot = static_cast<std::size_t>(
				slot_table["slot"].value_or(std::int64_t{ 0 }));
			saved_slot.content.id = core::ItemId{
				slot_table["id"].value_or(std::string{})
			};
			saved_slot.content.quantity =
				slot_table["quantity"].value_or(
					std::uint16_t{ 0 });
			saved_slot.content.max_stack =
				slot_table["max_stack"].value_or(
					std::uint16_t{ 1 });
			saved_slot.content.quality = static_cast<Quality>(
				slot_table["quality"].value_or(
					std::uint8_t{ 0 }));
			slots.push_back(saved_slot);
		});
	return slots;
}

void MatchStorage::read_tiles(const toml::table &root, SavedMatch &saved) const
{
	config::TomlUtils::for_each_table(
		root, "tiles", [this, &saved](const toml::table &tile_table) {
			SavedTile tile{};
			tile.map = core::MapId{ tile_table["map"].value_or(
				std::uint16_t{ 0 }) };
			const int x = tile_table["x"].value_or(0);
			const int y = tile_table["y"].value_or(0);
			tile.position = math::Coordinate(x, y);
			const toml::table *crop_table =
				tile_table["crop"].as_table();
			if (crop_table) {
				tile.crop = read_crop(*crop_table);
			}
			saved.tiles.push_back(tile);
		});
}

SavedCrop MatchStorage::read_crop(const toml::table &crop_table) const
{
	SavedCrop crop{};
	crop.id = crop_table["id"].value_or(std::string{});
	crop.state.growth_days_done =
		crop_table["growth_days_done"].value_or(std::int32_t{ 0 });
	crop.state.cycle_days =
		crop_table["cycle_days"].value_or(std::int32_t{ 0 });
	crop.state.watered_days =
		crop_table["watered_days"].value_or(std::int32_t{ 0 });
	crop.state.days_ready =
		crop_table["days_ready"].value_or(std::int32_t{ 0 });
	crop.state.regrowing = crop_table["regrowing"].value_or(false);
	crop.state.harvested = crop_table["harvested"].value_or(false);
	return crop;
}

void MatchStorage::read_decorations(const toml::table &root,
				    SavedMatch &saved) const
{
	config::TomlUtils::for_each_table(
		root, "decorations",
		[this, &saved](const toml::table &decoration_table) {
			SavedDecoration decoration{};
			decoration.map =
				core::MapId{ decoration_table["map"].value_or(
					std::uint16_t{ 0 }) };
			const int x = decoration_table["x"].value_or(0);
			const int y = decoration_table["y"].value_or(0);
			decoration.type = core::ItemId{
				decoration_table["type"].value_or(std::string{})
			};
			decoration.position = math::Coordinate(x, y);
			decoration.inventory = read_inventory(decoration_table);
			saved.decorations.push_back(decoration);
		});
}

void MatchStorage::read_animals(const toml::table &root,
				SavedMatch &saved) const
{
	config::TomlUtils::for_each_table(
		root, "animals", [&saved](const toml::table &animal_table) {
			SavedAnimal animal{};
			animal.species = core::AnimalId{
				animal_table["species"].value_or(std::string{})
			};
			animal.state.days_since_production =
				animal_table["days_since_production"].value_or(
					std::uint32_t{ 0 });
			animal.state.pending_products =
				animal_table["pending_products"].value_or(
					std::uint32_t{ 0 });
			saved.animals.push_back(animal);
		});
}

void MatchStorage::read_community(const toml::table &root,
				  SavedMatch &saved) const
{
	config::TomlUtils::for_each_table(
		root, "community_sets", [&saved](const toml::table &set_table) {
			SavedSet set{};
			set.id = set_table["id"].value_or(std::string{});
			set.progress.complete =
				set_table["completed"].value_or(false);
			set.progress.claimed =
				set_table["claimed"].value_or(false);
			config::TomlUtils::for_each_table(
				set_table, "requirements",
				[&set](const toml::table &requirement_table) {
					domain::community::RequirementProgress
						requirement{};
					requirement.current =
						requirement_table["current"]
							.value_or(std::int32_t{
								0 });
					requirement.complete =
						requirement_table["completed"]
							.value_or(false);
					set.progress.requirements.push_back(
						requirement);
				});
			saved.community_sets.push_back(set);
		});
}

} // namespace infrastructure::persistence
