#include "world_loader.h"

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "server/domain/decoration/bed.h"
#include "server/domain/world/map.h"
#include "server/domain/world/map_element.h"
#include "server/domain/world/tile.h"

namespace infrastructure::config
{
void TomlWorldLoader::load(domain::world::World &world,
			   const std::string &path) const
{
	toml::table root;
	try {
		root = toml::parse_file(path);
	} catch (const toml::parse_error &error) {
		throw WorldLoadError(path + ": TOML inválido: " +
				     std::string{ error.description() });
	}

	const toml::table &farm_data =
		require_table(root, "farm", path, "farm");
	const toml::table &town_data =
		require_table(root, "town", path, "town");
	const toml::array &levels =
		require_array(root, "cavern_levels", path, "cavern_levels");

	std::vector<HomeSpec> home_specs;
	const toml::node *home_array_node = root.get("home_interiors");
	const toml::node *home_table_node = root.get("home_interior");
	if (home_array_node != nullptr) {
		const toml::array *home_array = home_array_node->as_array();
		if (home_array == nullptr) {
			fail(path, "home_interiors",
			     "'home_interiors' debe ser un arreglo");
		}
		for (std::size_t index = 0; index < home_array->size();
		     ++index) {
			const toml::table *home_data =
				(*home_array)[index].as_table();
			const std::string context =
				"home_interiors[" + std::to_string(index) + "]";
			if (home_data == nullptr) {
				fail(path, context, "debe ser una tabla");
			}
			home_specs.push_back(HomeSpec{
				.table = home_data,
				.name = "Home Interior " +
					std::to_string(index + 1),
				.context = context,
			});
		}
	} else if (home_table_node != nullptr) {
		const toml::table *home_data = home_table_node->as_table();
		if (home_data == nullptr) {
			fail(path, "home_interior",
			     "'home_interior' debe ser una tabla");
		}
		home_specs.push_back(HomeSpec{
			.table = home_data,
			.name = "Home Interior",
			.context = "home_interior",
		});
	} else {
		fail(path, "home_interiors",
		     "falta '[home_interior]' o '[[home_interiors]]'");
	}

	const std::size_t home_count = home_specs.size();
	const std::size_t total_maps =
		2U + home_count +
		levels.size(); // granja, interiores, pueblo, cavernas
	const std::size_t max_maps =
		static_cast<std::size_t>(
			std::numeric_limits<std::uint16_t>::max()) +
		1U;
	if (total_maps > max_maps) {
		fail(path, "world", "hay demasiados mapas");
	}

	const core::MapId farm_id{ 0 };
	const core::MapId town_id{ static_cast<std::uint16_t>(1U +
							      home_count) };
	const std::uint16_t first_cavern_id =
		static_cast<std::uint16_t>(2U + home_count);

	std::unordered_map<std::string, core::MapId> map_ids;
	map_ids.reserve(total_maps);
	map_ids.emplace("farm", farm_id);
	map_ids.emplace("town", town_id);
	for (std::size_t index = 0; index < home_count; ++index) {
		map_ids.emplace(
			"home_interior_" + std::to_string(index + 1),
			core::MapId{ static_cast<std::uint16_t>(1U + index) });
	}
	if (home_count > 0) {
		map_ids.emplace("home_interior", core::MapId{ 1 });
	}
	for (std::size_t index = 0; index < levels.size(); ++index) {
		map_ids.emplace("cavern_" + std::to_string(index + 1),
				core::MapId{ static_cast<std::uint16_t>(
					first_cavern_id + index) });
	}

	core::PlaceableId next_placeable_id{ 1 };
	std::vector<std::unique_ptr<domain::world::Map> > maps;
	maps.reserve(total_maps);

	maps.push_back(parse_map(farm_data,
				 MapSpec{ .id = farm_id,
					  .name = "Farm",
					  .type = domain::world::MapType::Farm,
					  .context = "farm" },
				 path, map_ids, next_placeable_id));

	for (std::size_t index = 0; index < home_count; ++index) {
		maps.push_back(parse_map(
			*home_specs[index].table,
			MapSpec{ .id = core::MapId{ static_cast<std::uint16_t>(
					 1U + index) },
				 .name = home_specs[index].name,
				 .type = domain::world::MapType::HomeInterior,
				 .context = home_specs[index].context },
			path, map_ids, next_placeable_id));
	}

	maps.push_back(parse_map(town_data,
				 MapSpec{ .id = town_id,
					  .name = "Town",
					  .type = domain::world::MapType::Town,
					  .context = "town" },
				 path, map_ids, next_placeable_id));

	for (std::size_t index = 0; index < levels.size(); ++index) {
		const toml::table *level_data = levels[index].as_table();
		const std::string context =
			"cavern_levels[" + std::to_string(index) + "]";
		if (level_data == nullptr) {
			fail(path, context, "debe ser una tabla");
		}

		maps.push_back(parse_map(
			*level_data,
			MapSpec{ .id = core::MapId{ static_cast<std::uint16_t>(
					 first_cavern_id + index) },
				 .name = "Cavern Level " +
					 std::to_string(index + 1),
				 .type = domain::world::MapType::Cavern,
				 .context = context },
			path, map_ids, next_placeable_id));
	}

	world.clear_maps();
	for (std::unique_ptr<domain::world::Map> &map : maps) {
		world.add_map(std::move(map));
	}
}

void TomlWorldLoader::fail(const std::string &path,
			   const std::string_view context,
			   const std::string &message) const
{
	std::string full = path;
	if (!context.empty()) {
		full += ": ";
		full += context;
	}
	full += ": " + message;
	throw WorldLoadError{ full };
}

const toml::table &TomlWorldLoader::require_table(
	const toml::table &table, const std::string_view key,
	const std::string &path, const std::string_view context) const
{
	const toml::node *node = table.get(key);
	if (node == nullptr) {
		fail(path, context, "falta '" + std::string{ key } + "'");
	}
	const toml::table *value = node->as_table();
	if (value == nullptr) {
		fail(path, context,
		     "'" + std::string{ key } + "' debe ser una tabla");
	}
	return *value;
}

const toml::array &TomlWorldLoader::require_array(
	const toml::table &table, const std::string_view key,
	const std::string &path, const std::string_view context) const
{
	const toml::node *node = table.get(key);
	if (node == nullptr) {
		fail(path, context, "falta '" + std::string{ key } + "'");
	}
	const toml::array *value = node->as_array();
	if (value == nullptr) {
		fail(path, context,
		     "'" + std::string{ key } + "' debe ser un arreglo");
	}
	return *value;
}

std::string TomlWorldLoader::require_string(const toml::table &table,
					    const std::string_view key,
					    const std::string &path,
					    const std::string_view context,
					    const bool allow_empty) const
{
	const toml::node *node = table.get(key);
	if (node == nullptr) {
		fail(path, context, "falta '" + std::string{ key } + "'");
	}
	const std::optional<std::string> value = node->value<std::string>();
	if (!value) {
		fail(path, context,
		     "'" + std::string{ key } + "' debe ser una cadena");
	}
	if (!allow_empty && value->empty()) {
		fail(path, context,
		     "'" + std::string{ key } + "' no puede estar vacío");
	}
	return *value;
}

int TomlWorldLoader::require_int(const toml::table &table,
				 const std::string_view key,
				 const std::string &path,
				 const std::string_view context) const
{
	const toml::node *node = table.get(key);
	if (node == nullptr) {
		fail(path, context, "falta '" + std::string{ key } + "'");
	}
	const std::optional<int> value = node->value<int>();
	if (!value) {
		fail(path, context,
		     "'" + std::string{ key } + "' debe ser un entero");
	}
	return *value;
}

int TomlWorldLoader::optional_int(const toml::table &table,
				  const std::string_view key,
				  const std::string &path,
				  const std::string_view context,
				  const int fallback) const
{
	const toml::node *node = table.get(key);
	if (node == nullptr) {
		return fallback;
	}
	const std::optional<int> value = node->value<int>();
	if (!value) {
		fail(path, context,
		     "'" + std::string{ key } + "' debe ser un entero");
	}
	return *value;
}

TomlWorldLoader::ParsedTile
TomlWorldLoader::parse_tile(const toml::table &table, const std::string &path,
			    const std::string_view context) const
{
	ParsedTile parsed;
	parsed.coordinate = math::Coordinate{
		require_int(table, "x", path, context),
		require_int(table, "y", path, context),
	};

	parsed.tile.asset_path =
		require_string(table, "asset_path", path, context, true);
	parsed.tile.sprite_x = require_int(table, "sprite_x", path, context);
	parsed.tile.sprite_y = require_int(table, "sprite_y", path, context);
	parsed.tile.sprite_width =
		optional_int(table, "sprite_width", path, context, 16);
	parsed.tile.sprite_height =
		optional_int(table, "sprite_height", path, context, 16);

	return parsed;
}

domain::world::MapElementType
TomlWorldLoader::parse_entity_type(const std::string_view value,
				   const std::string &path,
				   const std::string_view context) const
{
	const std::string normalized = to_lower(value);
	if (normalized == "generic") {
		return domain::world::MapElementType::Generic;
	}
	if (normalized == "cabin") {
		return domain::world::MapElementType::Cabin;
	}
	if (normalized == "bed") {
		return domain::world::MapElementType::Bed;
	}
	if (normalized == "npc") {
		return domain::world::MapElementType::Npc;
	}
	if (normalized == "market") {
		return domain::world::MapElementType::Market;
	}
	if (normalized == "communitycenter" ||
	    normalized == "community_center" ||
	    normalized == "community center") {
		return domain::world::MapElementType::CommunityCenter;
	}
	if (normalized == "portal") {
		return domain::world::MapElementType::Portal;
	}

	fail(path, context,
	     "tipo de entidad desconocido '" + std::string{ value } + "'");
}

core::MapId TomlWorldLoader::resolve_portal_target(
	const std::string_view destination_map, const int destination_level,
	const std::unordered_map<std::string, core::MapId> &map_ids,
	const std::string &path, const std::string_view context) const
{
	const std::string normalized = to_lower(destination_map);

	std::string key;
	if (normalized == "farm") {
		key = "farm";
	} else if (normalized == "town") {
		key = "town";
	} else if (normalized == "homeinterior" ||
		   normalized == "home_interior" ||
		   normalized == "home interior" || normalized == "home") {
		if (destination_level > 0) {
			key = "home_interior_" +
			      std::to_string(destination_level);
		} else if (map_ids.contains("home_interior")) {
			key = "home_interior";
		} else {
			// TODO: Cambiar a multiples interiores
			key = "home_interior_1";
		}
	} else if (normalized == "cavern" || normalized == "caverna" ||
		   normalized == "cave") {
		key = "cavern_" + std::to_string(destination_level > 0 ?
							 destination_level :
							 1);
	} else {
		key = normalized;
	}

	const auto found = map_ids.find(key);
	if (found == map_ids.end()) {
		fail(path, context,
		     "mapa destino desconocido '" +
			     std::string{ destination_map } + "'");
	}
	return found->second;
}

void TomlWorldLoader::parse_portals(
	const toml::table &table, const std::string &path,
	const std::string_view context,
	const std::unordered_map<std::string, core::MapId> &map_ids,
	domain::world::Map &map) const
{
	const toml::node *node = table.get("portals");
	if (node == nullptr) {
		return;
	}

	const toml::array *portals = node->as_array();
	if (portals == nullptr) {
		fail(path, context, "'portals' debe ser un arreglo");
	}

	for (std::size_t index = 0; index < portals->size(); ++index) {
		const std::string portal_context = std::string{ context } +
						   ".portals[" +
						   std::to_string(index) + "]";
		const toml::table *portal_data = (*portals)[index].as_table();
		if (portal_data == nullptr) {
			fail(path, portal_context, "debe ser una tabla");
		}

		const math::Coordinate position{
			require_int(*portal_data, "x", path, portal_context),
			require_int(*portal_data, "y", path, portal_context),
		};
		const std::string destination_map = require_string(
			*portal_data, "destination_map", path, portal_context);
		const int destination_level =
			optional_int(*portal_data, "destination_level", path,
				     portal_context, -1);
		const int destination_x = require_int(
			*portal_data, "destination_x", path, portal_context);
		const int destination_y = require_int(
			*portal_data, "destination_y", path, portal_context);

		const core::MapId target_map = resolve_portal_target(
			destination_map, destination_level, map_ids, path,
			portal_context);

		map.add_element(domain::world::MapElement{
			.type = domain::world::MapElementType::Portal,
			.position = position,
			.tile = domain::world::Tile{},
			.collidable = false,
			.target =
				domain::world::MapPosition{
					.map_id = target_map,
					.coordinate =
						math::Coordinate{
							destination_x,
							destination_y },
				},
		});
	}
}

bool TomlWorldLoader::is_collidable(
	const domain::world::MapElementType type) const noexcept
{
	return type != domain::world::MapElementType::Portal;
}

std::optional<math::Coordinate> TomlWorldLoader::find_bed_spawn(
	const domain::world::Map &map,
	const domain::world::MapElement &bed) const noexcept
{
	const int left = bed.position.x;
	const int top = bed.position.y;
	const int right = left;
	const int bottom = top;

	const auto free_tile = [&map](const int x, const int y) {
		return map.is_walkable(math::Coordinate{ static_cast<int>(x),
							 static_cast<int>(y) });
	};

	// El spawn debe quedar fuera de la cama. Empiezo por el pie (la parte
	// desde la que se sube) y después pruebo los laterales y la cabecera.
	for (int x = left; x <= right; ++x) {
		if (free_tile(x, bottom + 1)) {
			return math::Coordinate{ x, bottom + 1 };
		}
	}
	for (int y = top; y <= bottom; ++y) {
		if (free_tile(left - 1, y)) {
			return math::Coordinate{ left - 1, y };
		}
	}
	for (int y = top; y <= bottom; ++y) {
		if (free_tile(right + 1, y)) {
			return math::Coordinate{ right + 1, y };
		}
	}
	for (int x = left; x <= right; ++x) {
		if (free_tile(x, top - 1)) {
			return math::Coordinate{ x, top - 1 };
		}
	}

	// Sin espacio alrededor de la cama, uso el spawn por defecto del mapa
	// (centro) antes que una esquina que puede quedar fuera de la sala.
	return map.find_default_spawn();
}

std::unique_ptr<domain::world::Map> TomlWorldLoader::parse_map(
	const toml::table &table, const MapSpec &spec, const std::string &path,
	const std::unordered_map<std::string, core::MapId> &map_ids,
	core::PlaceableId &next_placeable_id) const
{
	constexpr int MAX_MAP_TILES = 4000000;
	const core::ItemId BED_ITEM_ID{ "bed" };

	const int width = require_int(table, "width", path, spec.context);
	const int height = require_int(table, "height", path, spec.context);
	if (width <= 0 || height <= 0) {
		fail(path, spec.context,
		     "'width' y 'height' deben ser mayores que cero");
	}

	const int tile_count =
		static_cast<int>(width) * static_cast<int>(height);
	if (tile_count > MAX_MAP_TILES) {
		fail(path, spec.context,
		     "el mapa es demasiado grande (máximo " +
			     std::to_string(MAX_MAP_TILES) + " tiles)");
	}

	auto map = std::make_unique<domain::world::Map>(
		spec.id, spec.name, width, height, spec.type);

	const toml::array &tiles =
		require_array(table, "tiles", path, spec.context);
	for (std::size_t index = 0; index < tiles.size(); ++index) {
		const toml::table *tile_data = tiles[index].as_table();
		const std::string context =
			spec.context + ".tiles[" + std::to_string(index) + "]";
		if (tile_data == nullptr) {
			fail(path, context, "debe ser una tabla");
		}

		const ParsedTile parsed = parse_tile(*tile_data, path, context);

		domain::world::Tile tile = parsed.tile;
		tile.properties.walkable = true;
		tile.properties.tillable = spec.type ==
					   domain::world::MapType::Farm;
		map->set_tile(parsed.coordinate, std::move(tile));
	}

	const toml::array &overlays =
		require_array(table, "overlays", path, spec.context);
	for (std::size_t index = 0; index < overlays.size(); ++index) {
		const toml::table *overlay_data = overlays[index].as_table();
		const std::string context = spec.context + ".overlays[" +
					    std::to_string(index) + "]";
		if (overlay_data == nullptr) {
			fail(path, context, "debe ser una tabla");
		}

		const ParsedTile parsed =
			parse_tile(*overlay_data, path, context);

		map->set_overlay(parsed.coordinate, parsed.tile);
	}

	const toml::array &walls =
		require_array(table, "walls", path, spec.context);
	for (std::size_t index = 0; index < walls.size(); ++index) {
		const toml::table *wall_data = walls[index].as_table();
		const std::string context =
			spec.context + ".walls[" + std::to_string(index) + "]";
		if (wall_data == nullptr) {
			fail(path, context, "debe ser una tabla");
		}

		const ParsedTile parsed = parse_tile(*wall_data, path, context);
		domain::world::MapElement element{
			.type = domain::world::MapElementType::Wall,
			.position = parsed.coordinate,
			.tile = parsed.tile,
			.collidable = true,
		};
		map->add_element(std::move(element));
	}

	std::vector<PendingBed> pending_beds;
	const toml::array &entities =
		require_array(table, "entities", path, spec.context);
	for (std::size_t index = 0; index < entities.size(); ++index) {
		const toml::table *entity_data = entities[index].as_table();
		const std::string context = spec.context + ".entities[" +
					    std::to_string(index) + "]";
		if (entity_data == nullptr) {
			fail(path, context, "debe ser una tabla");
		}

		const ParsedTile parsed =
			parse_tile(*entity_data, path, context);
		const std::string type_name =
			require_string(*entity_data, "type", path, context);
		const domain::world::MapElementType element_type =
			parse_entity_type(type_name, path, context);

		std::optional<std::string> npc_id;
		if (element_type == domain::world::MapElementType::Npc) {
			for (const std::string_view key :
			     { "npc_id", "id", "name" }) {
				const toml::node *node = entity_data->get(key);
				if (node == nullptr) {
					continue;
				}
				const std::optional<std::string> value =
					node->value<std::string>();
				if (!value || value->empty()) {
					fail(path, context,
					     "'" + std::string{ key } +
						     "' debe ser una cadena no vacía");
				}
				npc_id = to_lower(*value);
				break;
			}
		}

		std::optional<domain::world::MapPosition> target;
		if (element_type == domain::world::MapElementType::Portal) {
			const std::string target_map = require_string(
				*entity_data, "target_map", path, context);
			const auto found = map_ids.find(target_map);
			if (found == map_ids.end()) {
				fail(path, context,
				     "mapa destino desconocido '" + target_map +
					     "'");
			}
			target = domain::world::MapPosition{
				.map_id = found->second,
				.coordinate =
					math::Coordinate{
						require_int(*entity_data,
							    "target_x", path,
							    context),
						require_int(*entity_data,
							    "target_y", path,
							    context),
					},
			};
		}

		domain::world::MapElement element{
			.type = element_type,
			.position = parsed.coordinate,
			.tile = parsed.tile,
			.collidable = is_collidable(element_type),
			.target = target,
			.npc_id = std::move(npc_id),
		};
		if (element_type == domain::world::MapElementType::Bed) {
			pending_beds.push_back(PendingBed{
				.element = element, .context = context });
		}
		map->add_element(std::move(element));
	}

	const toml::node *npcs_node = table.get("npcs");
	if (npcs_node != nullptr) {
		const toml::array *npcs = npcs_node->as_array();
		if (npcs == nullptr) {
			fail(path, spec.context, "'npcs' debe ser un arreglo");
		}
		for (std::size_t index = 0; index < npcs->size(); ++index) {
			const std::string context = spec.context + ".npcs[" +
						    std::to_string(index) + "]";
			const toml::table *npc_data = (*npcs)[index].as_table();
			if (npc_data == nullptr) {
				fail(path, context, "debe ser una tabla");
			}

			const ParsedTile parsed =
				parse_tile(*npc_data, path, context);
			const std::string name = require_string(
				*npc_data, "name", path, context);

			domain::world::MapElement element{
				.type = domain::world::MapElementType::Npc,
				.position = parsed.coordinate,
				.tile = parsed.tile,
				.collidable = is_collidable(
					domain::world::MapElementType::Npc),
				.npc_id = to_lower(name),
			};
			map->add_element(std::move(element));
		}
	}

	parse_portals(table, path, spec.context, map_ids, *map);

	for (const PendingBed &pending : pending_beds) {
		const std::optional<math::Coordinate> spawn =
			find_bed_spawn(*map, pending.element);

		auto bed = std::make_unique<domain::decoration::Bed>(
			next_placeable_id, BED_ITEM_ID,
			domain::world::MapPosition{
				.map_id = spec.id,
				.coordinate = pending.element.position },
			spawn.value_or(pending.element.position));
		++next_placeable_id;
		if (!map->add_placeable(std::move(bed))) {
			fail(path, pending.context,
			     "no se pudo registrar la cama");
		}
	}

	return map;
}

std::string TomlWorldLoader::to_lower(const std::string_view value)
{
	std::string result;
	result.reserve(value.size());
	for (const char character : value) {
		result.push_back(static_cast<char>(
			std::tolower(static_cast<unsigned char>(character))));
	}
	return result;
}
} // namespace infrastructure::config
