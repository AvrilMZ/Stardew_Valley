#include "world.h"
#include "world_helpers.h"
#include <string>
#include <vector>
#include <utility>
#include <stdexcept>
#include <optional>

World::World(const std::string &name)
	: name(name)
	, farm(MAP_WIDTH, MAP_HEIGHT, MapType::Farm)
	, town(MAP_WIDTH, MAP_HEIGHT, MapType::Town)
	, home_interior(HOME_INTERIOR_WIDTH, HOME_INTERIOR_HEIGHT,
			MapType::HomeInterior)
{
	generate_cavern_levels();
}

void World::swap(World &other) noexcept
{
	using std::swap;
	swap(name, other.name);
	swap(farm, other.farm);
	swap(town, other.town);
	swap(home_interior, other.home_interior);
	swap(home_interiors, other.home_interiors);
	swap(cavern_levels, other.cavern_levels);
}

void World::configure_farm_town_portals()
{
	int farm_h = farm.get_height();
	int town_h = town.get_height();
	int x_right_limit = farm.get_width() - 1;
	int start_farm = (farm_h) / 3;
	int end_farm = (2 * farm_h) / 3;
	for (int y = start_farm; y < end_farm; y++) {
		int town_y = y;
		if (town_y > town_h - 1) {
			town_y = town_h - 1;
		}
		farm.add_portal(
			{ x_right_limit, y, MapType::Town, -1, -1, 1, town_y });
	}
	int start_town = (town_h) / 3;
	int end_town = (2 * town_h) / 3;
	for (int y = start_town; y < end_town; y++) {
		int farm_y = y;
		if (farm_y > farm_h - 1) {
			farm_y = farm_h - 1;
		}
		town.add_portal({ 0, y, MapType::Farm, -1, -1,
				  x_right_limit - 1, farm_y });
	}
}

void World::configure_cabin_portals()
{
	const auto &entities = farm.get_entities();
	int cabin_index = 0;
	for (const MapEntity &entity : entities) {
		if (entity.type != EntityType::Cabin) {
			continue;
		}
		const int cabin_width =
			(entity.tile.sprite_width + TILE_SIZE - 1) / TILE_SIZE;
		const int cabin_height =
			(entity.tile.sprite_height + TILE_SIZE - 1) / TILE_SIZE;
		// La puerta queda al pie de la cabaña, en su centro.
		int door_x = entity.x + cabin_width / 2;
		int door_y = entity.y + cabin_height;
		if (door_y >= farm.get_height()) {
			throw std::runtime_error(
				"La puerta de la cabaña queda fuera del mapa");
		}
		// Buscamos las salidas del interior para conectarlas a la granja.
		Map &interior = get_home_interior(cabin_index);
		std::vector<MapPortal> doors;
		for (const MapPortal &portal : interior.get_portals()) {
			if (portal.type == PortalType::FARM) {
				doors.push_back(portal);
			}
		}
		if (doors.empty()) {
			throw std::runtime_error(
				"No existen puertas dentro de la cabaña");
		}
		for (MapPortal door : doors) {
			door.destination_map = MapType::Farm;
			door.destination_level = -1;
			door.destination_cabin = -1;
			door.destination_x = door_x;
			door.destination_y = door_y;
			interior.add_portal(door);
		}
		std::optional<std::pair<int, int> > spawn;
		for (const MapPortal &door : doors) {
			spawn = WorldHelpers::walkable_neighbor(interior,
								door.x, door.y);
			if (spawn) {
				break;
			}
		}
		if (!spawn) {
			throw std::runtime_error(
				"No se encontró una posición caminable junto a la puerta");
		}
		farm.add_portal({ door_x, door_y, MapType::HomeInterior, -1,
				  cabin_index, spawn->first, spawn->second });
		cabin_index++;
	}
}

void World::configure_farm_cavern_portals()
{
	int middle_y = (farm.get_height() - 1) / 2;
	for (Map &level : cavern_levels) {
		std::vector<MapPortal> doors;
		for (const MapPortal &portal : level.get_portals()) {
			if (portal.type == PortalType::FARM) {
				doors.push_back(portal);
			}
		}
		for (MapPortal door : doors) {
			door.destination_map = MapType::Farm;
			door.destination_level = -1;
			door.destination_cabin = -1;
			door.destination_x = 1;
			door.destination_y = middle_y;
			level.add_portal(door);
		}
	}
	const Map &first = cavern_levels[0];
	for (const MapPortal &p : first.get_portals()) {
		if (p.type != PortalType::FARM) {
			continue;
		}
		auto spawn = WorldHelpers::walkable_neighbor(first, p.x, p.y);
		if (spawn) {
			farm.add_portal({ 0, middle_y, MapType::Cavern, 1, -1,
					  spawn->first, spawn->second });
			return;
		}
	}
	throw std::runtime_error(
		"El nivel 1 no tiene una puerta con un tile caminable al lado");
}

std::pair<std::optional<MapPortal>, std::optional<MapPortal> >
World::get_cavern_portals(const int level) const
{
	std::optional<MapPortal> hatch, stairs;
	for (const MapPortal &portal : cavern_levels[level].get_portals()) {
		if (portal.type == PortalType::NEXT_LEVEL) {
			hatch = portal;
		}
		if (portal.type == PortalType::PREVIOUS_LEVEL) {
			stairs = portal;
		}
	}
	return { hatch, stairs };
}

void World::configure_caverns_levels_portals()
{
	for (int i = 0; i < get_count_cavern_levels() - 1; ++i) {
		Map &current = cavern_levels[i];
		Map &next = cavern_levels[i + 1];
		auto current_hatch = get_cavern_portals(i).first;
		auto next_stairs = get_cavern_portals(i + 1).second;
		if (!current_hatch || !next_stairs) {
			throw std::runtime_error(
				"Nivel " + std::to_string(i) +
				" sin escotilla o el siguiente sin escalera");
		}
		auto down_spawn = WorldHelpers::walkable_neighbor(
			next, next_stairs->x, next_stairs->y);
		auto up_spawn = WorldHelpers::walkable_neighbor(
			current, current_hatch->x, current_hatch->y);
		if (!down_spawn || !up_spawn) {
			continue;
		}
		current.add_portal({ current_hatch->x, current_hatch->y,
				     MapType::Cavern, i + 2, -1,
				     down_spawn->first, down_spawn->second,
				     current_hatch->type });
		next.add_portal({ next_stairs->x, next_stairs->y,
				  MapType::Cavern, i + 1, -1, up_spawn->first,
				  up_spawn->second, next_stairs->type });
	}
}

void World::configure_cavern_spawn_zones(const int level)
{
	Map &cavern = cavern_levels[level - 1];
	cavern.clear_spawn_zones();
	int spawn_width = (cavern.get_width() / 4);
	int spawn_height = (cavern.get_height() / 3) - 2;
	int margin_y = (cavern.get_height() / 3);
	int monster_x = (cavern.get_width() / 4);
	cavern.add_spawn_zone({ SpawnType::MONSTERS, monster_x, margin_y,
				spawn_width, spawn_height });
	int mineral_x = (cavern.get_width() / 2);
	cavern.add_spawn_zone({ SpawnType::MINERALS, mineral_x, margin_y,
				spawn_width, spawn_height });
}

void World::configure_spawn_flags()
{
	for (Map &level : cavern_levels) {
		level.apply_spawn_zones();
	}
}

void World::generate_home_interiors()
{
	int cabin_count = farm.get_cabin_count();
	home_interiors.clear();
	for (int i = 0; i < cabin_count; ++i) {
		home_interiors.push_back(home_interior);
	}
}

void World::generate_cavern_levels()
{
	while (cavern_levels.size() < 10) {
		int level = static_cast<int>(cavern_levels.size()) + 1;
		cavern_levels.emplace_back(MAP_WIDTH, MAP_HEIGHT,
					   MapType::Cavern);
		configure_cavern_spawn_zones(level);
	}
}

void World::configure_portals()
{
	generate_home_interiors();
	farm.clear_portals();
	town.clear_portals();
	for (Map &interior : home_interiors) {
		WorldHelpers::keep_farm_markers(interior);
	}
	for (Map &level : cavern_levels) {
		std::vector<MapPortal> keep;
		for (const MapPortal &portal : level.get_portals()) {
			if (portal.type != PortalType::NONE) {
				keep.push_back(portal);
			}
		}
		level.clear_portals();
		for (const MapPortal &p : keep) {
			level.add_portal(p);
		}
	}
	configure_cabin_portals();
	configure_farm_town_portals();
	configure_farm_cavern_portals();
	configure_caverns_levels_portals();
	configure_spawn_flags();
}

void World::set_name(const std::string &new_name)
{
	name = new_name;
}

const std::string &World::get_name() const
{
	return name;
}

Map &World::get_farm()
{
	return farm;
}

Map &World::get_town()
{
	return town;
}

Map &World::get_home_interior_template()
{
	return home_interior;
}

Map &World::get_cavern_level(const int level)
{
	if (level < 1 || level > 10) {
		throw std::out_of_range("No existe ese nivel de caverna");
	}
	return cavern_levels[level - 1];
}

int World::get_count_cavern_levels() const
{
	return static_cast<int>(cavern_levels.size());
}

int World::get_max_players() const
{
	return farm.get_cabin_count();
}

Map &World::get_home_interior(const int cabin_index)
{
	if (cabin_index < 0 ||
	    cabin_index >= static_cast<int>(home_interiors.size())) {
		throw std::out_of_range("No existe ese interior de cabaña");
	}
	return home_interiors[cabin_index];
}
int World::get_home_interior_count() const
{
	return static_cast<int>(home_interiors.size());
}

bool World::has_all_npcs() const
{
	return town.is_npc_in_map(NPCName::Marnie) &&
	       town.is_npc_in_map(NPCName::Clint) &&
	       town.is_npc_in_map(NPCName::Pierre) &&
	       town.is_npc_in_map(NPCName::Robin);
}

bool World::validate(std::string &error) const
{
	return validate_town(error) && validate_farm(error) &&
	       validate_home(error) && validate_caverns(error);
}

bool World::validate_town(std::string &error) const
{
	if (!has_all_npcs()) {
		error = "Faltan NPCs en el pueblo (Marnie, Clint, Pierre y Robin).";
		return false;
	}
	return true;
}

bool World::validate_farm(std::string &error) const
{
	if (farm.get_cabin_count() < 1) {
		error = "La granja necesita al menos una cabaña.";
		return false;
	}
	for (const MapEntity &entity : farm.get_entities()) {
		if (entity.type != EntityType::Cabin) {
			continue;
		}
		const int cabin_height =
			(entity.tile.sprite_height + TILE_SIZE - 1) / TILE_SIZE;
		if (entity.y + cabin_height >= farm.get_height()) {
			error = "Hay una cabaña muy pegada al borde inferior de la granja";
			return false;
		}
	}
	return true;
}

bool World::validate_home(std::string &error) const
{
	bool has_farm_door = false;
	for (const MapPortal &portal : home_interior.get_portals()) {
		if (portal.type == PortalType::FARM) {
			has_farm_door = true;
		}
	}
	if (!has_farm_door) {
		error = "El interior de la cabaña necesita al menos una puerta de salida.";
		return false;
	}
	return true;
}

bool World::validate_caverns(std::string &error) const
{
	const int count = get_count_cavern_levels();
	for (int i = 0; i < count; ++i) {
		if (!validate_cavern_level(i, cavern_levels[i], count, error)) {
			return false;
		}
	}
	return true;
}

bool World::validate_cavern_level(int index, const Map &level, int count,
				  std::string &error) const
{
	const std::string level_name = "nivel " + std::to_string(index + 1);
	int hatches = 0;
	int stairs = 0;
	int doors = 0;
	for (const MapPortal &portal : level.get_portals()) {
		if (portal.type == PortalType::NEXT_LEVEL) {
			hatches++;
		}
		if (portal.type == PortalType::PREVIOUS_LEVEL) {
			stairs++;
		}
		if (portal.type == PortalType::FARM) {
			doors++;
		}
	}
	int expected_hatches = 0;
	if (index < count - 1) {
		expected_hatches = 1;
	}
	int expected_stairs = 0;
	if (index > 0) {
		expected_stairs = 1;
	}
	if (hatches != expected_hatches) {
		error = "El " + level_name + " debe tener " +
			std::to_string(expected_hatches) +
			" escotilla(s) y tiene " + std::to_string(hatches) +
			".";
		return false;
	}
	if (stairs != expected_stairs) {
		error = "El " + level_name + " debe tener " +
			std::to_string(expected_stairs) +
			" escalera(s) y tiene " + std::to_string(stairs) + ".";
		return false;
	}
	bool has_minerals = false;
	bool has_monsters = false;
	for (const SpawnZone &zone : level.get_spawn_zones()) {
		has_minerals |= (zone.spawn_type == SpawnType::MINERALS);
		has_monsters |= (zone.spawn_type == SpawnType::MONSTERS);
	}
	if (!has_minerals || !has_monsters) {
		error = "El " + level_name +
			" necesita al menos una zona de minerales y una de monstruos.";
		return false;
	}
	if (doors < 1) {
		error = "El " + level_name +
			" necesita al menos una puerta de salida a la granja.";
		return false;
	}
	constexpr int MIN_SPAWN_TILES = 5;
	if (level.count_spawnable_tiles(SpawnType::MINERALS) <
	    MIN_SPAWN_TILES) {
		error = "En el " + level_name +
			" la zona de minerales casi no tiene piso caminable libre.";
		return false;
	}
	if (level.count_spawnable_tiles(SpawnType::MONSTERS) <
	    MIN_SPAWN_TILES) {
		error = "En el " + level_name +
			" la zona de monstruos casi no tiene piso caminable libre.";
		return false;
	}
	return true;
}
