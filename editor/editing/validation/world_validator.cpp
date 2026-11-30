#include "world_validator.h"
#include "world_helpers.h"

std::optional<std::string> WorldValidator::validate(World &world)
{
	// Primero se revisan las reglas básicas ya presentes en el mundo.
	std::string basic_error;
	if (!world.validate(basic_error)) {
		return basic_error;
	}
	std::optional<std::string> error = check_farm(world.get_farm());
	if (error) {
		return error;
	}
	error = check_town(world.get_town());
	if (error) {
		return error;
	}
	error = check_crossings(world.get_farm(), world.get_town());
	if (error) {
		return error;
	}
	error = check_interior(world.get_home_interior_template());
	if (error) {
		return error;
	}
	return check_caverns(world);
}

std::optional<std::string> WorldValidator::check_farm(const Map &farm)
{
	if (farm.get_cabin_count() < 1) {
		return "La granja necesita al menos una cabaña.";
	}
	for (const MapEntity &entity : farm.get_entities()) {
		if (entity.type != EntityType::Cabin) {
			continue;
		}
		const int cabin_height =
			(entity.tile.sprite_height + TILE_SIZE - 1) / TILE_SIZE;
		if (entity.y + cabin_height >= farm.get_height()) {
			return "Hay una cabaña muy pegada al borde inferior de la granja.";
		}
	}
	return std::nullopt;
}

std::optional<std::string> WorldValidator::check_town(const Map &town)
{
	if (!town.is_npc_in_map(NPCName::Marnie) ||
	    !town.is_npc_in_map(NPCName::Clint) ||
	    !town.is_npc_in_map(NPCName::Pierre) ||
	    !town.is_npc_in_map(NPCName::Robin)) {
		return "Faltan NPCs en el pueblo.";
	}
	if (town.count_entities(EntityType::CommunityCenter) != 1) {
		return "El pueblo debe tener exactamente un Centro Comunitario.";
	}
	return std::nullopt;
}

std::optional<std::string> WorldValidator::check_crossings(const Map &farm,
							   const Map &town)
{
	const int farm_height = farm.get_height();
	const int town_height = town.get_height();
	for (int y = farm_height / 3; y < (2 * farm_height) / 3; ++y) {
		int town_y = y;
		if (town_y > town_height - 1) {
			town_y = town_height - 1;
		}
		if (!town.is_spawnable(1, town_y, true)) {
			return "Al cruzar de la granja al pueblo se aparece en un tile "
			       "bloqueado o vacío. Revisá la primera columna del pueblo.";
		}
	}
	for (int y = town_height / 3; y < (2 * town_height) / 3; ++y) {
		int farm_y = y;
		if (farm_y > farm_height - 1) {
			farm_y = farm_height - 1;
		}
		if (!farm.is_spawnable(farm.get_width() - 2, farm_y, true)) {
			return "Al cruzar del pueblo a la granja se aparece en un tile "
			       "bloqueado o vacío. Revisá la última columna de la granja.";
		}
	}
	if (!farm.is_spawnable(1, (farm_height - 1) / 2, true)) {
		return "Al salir de la caverna se aparece en un tile bloqueado o vacío.";
	}
	return std::nullopt;
}

std::optional<std::string> WorldValidator::check_interior(const Map &interior)
{
	if (interior.count_entities(EntityType::Bed) < 1) {
		return "El interior de la cabaña necesita una cama.";
	}
	bool has_door = false;
	bool door_has_space = false;
	for (const MapPortal &portal : interior.get_portals()) {
		if (portal.type != PortalType::FARM) {
			continue;
		}
		has_door = true;
		// Basta con que una puerta tenga piso libre al lado.
		if (WorldHelpers::walkable_neighbor(interior, portal.x,
						    portal.y)) {
			door_has_space = true;
		}
	}
	if (!has_door) {
		return "El interior de la cabaña necesita al menos una puerta de salida.";
	}
	if (!door_has_space) {
		return "Ninguna puerta del interior tiene piso libre al lado.";
	}
	return std::nullopt;
}

std::optional<std::string> WorldValidator::check_caverns(World &world)
{
	const int count = world.get_count_cavern_levels();
	for (int i = 0; i < count; ++i) {
		std::optional<std::string> error = check_cavern_level(
			world.get_cavern_level(i + 1), i, count);
		if (error) {
			return error;
		}
	}
	return std::nullopt;
}

std::optional<std::string> WorldValidator::check_cavern_level(const Map &level,
							      const int index,
							      const int count)
{
	const std::string level_name = "El nivel " + std::to_string(index + 1);
	constexpr int MIN_SPAWN_TILES = 5;
	if (level.count_entities(EntityType::DungeonChest) < 1) {
		return level_name + " necesita al menos un cofre.";
	}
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
		// Los portales de enlace necesitan piso libre junto a ellos.
		bool is_link = portal.type == PortalType::NEXT_LEVEL ||
			       portal.type == PortalType::PREVIOUS_LEVEL;
		if (index == 0 && portal.type == PortalType::FARM) {
			is_link = true;
		}
		if (is_link && !WorldHelpers::walkable_neighbor(level, portal.x,
								portal.y)) {
			return level_name +
			       " tiene una escotilla, escalera o puerta sin piso libre al lado.";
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
		return level_name + " debe tener " +
		       std::to_string(expected_hatches) +
		       " escotilla(s) y tiene " + std::to_string(hatches) + ".";
	}
	if (stairs != expected_stairs) {
		return level_name + " debe tener " +
		       std::to_string(expected_stairs) +
		       " escalera(s) y tiene " + std::to_string(stairs) + ".";
	}
	if (doors < 1) {
		return level_name +
		       " necesita al menos una puerta de salida a la granja.";
	}
	bool has_minerals = false;
	bool has_monsters = false;
	for (const SpawnZone &zone : level.get_spawn_zones()) {
		if (zone.spawn_type == SpawnType::MINERALS) {
			has_minerals = true;
		}
		if (zone.spawn_type == SpawnType::MONSTERS) {
			has_monsters = true;
		}
	}
	if (!has_minerals || !has_monsters) {
		return "El " + level_name +
		       " necesita al menos una zona de minerales y una de monstruos.";
	}
	if (level.count_spawnable_tiles(SpawnType::MINERALS) <
	    MIN_SPAWN_TILES) {
		return "En " + level_name +
		       " la zona de minerales casi no tiene piso caminable libre.";
	}
	if (level.count_spawnable_tiles(SpawnType::MONSTERS) <
	    MIN_SPAWN_TILES) {
		return "En " + level_name +
		       " la zona de monstruos casi no tiene piso caminable libre.";
	}
	return std::nullopt;
}
