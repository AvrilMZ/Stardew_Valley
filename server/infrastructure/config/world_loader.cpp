#include "world_loader.h"

#include "common/string_utils.h"
#include "server/infrastructure/config/toml_utils.h"

#include <algorithm>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "server/domain/decoration/bed.h"
#include "server/domain/world/map/map.h"
#include "server/domain/world/map/map_element.h"
#include "server/domain/world/map/tile.h"

namespace infrastructure::config
{
math::Coordinate TomlWorldLoader::get_coordinate(const toml::table &table)
{
	return math::Coordinate{ TomlUtils::get_int(table, "x"),
				 TomlUtils::get_int(table, "y") };
}

TileProperties TomlWorldLoader::parse_properties(const toml::table &table)
{
	return TileProperties{
		.walkable = TomlUtils::get_bool(table, "walkable"),
		.tillable = TomlUtils::get_bool(table, "tillable"),
		.plantable = TomlUtils::get_bool(table, "plantable"),
		.interactable = TomlUtils::get_bool(table, "interactable"),
		.spawn_zone = TomlUtils::get_bool(table, "spawn_zone"),
		.mineral_zone = TomlUtils::get_bool(table, "mineral_zone"),
	};
}

domain::world::Tile TomlWorldLoader::parse_tile(const toml::table &table)
{
	domain::world::Tile tile;
	tile.asset_id = static_cast<MapSheet>(TomlUtils::get_int(
		table, "asset_id", static_cast<int>(MapSheet::NONE)));
	tile.sprite_x = TomlUtils::get_int(table, "sprite_x");
	tile.sprite_y = TomlUtils::get_int(table, "sprite_y");
	tile.sprite_width = TomlUtils::get_int(table, "sprite_width", 16);
	tile.sprite_height = TomlUtils::get_int(table, "sprite_height", 16);
	tile.properties = parse_properties(table);
	return tile;
}

domain::world::MapElementType
TomlWorldLoader::parse_entity_type(const std::string_view value)
{
	const std::string normalized =
		StringUtils::to_lower(std::string{ value });
	if (normalized == "cabin") {
		return domain::world::MapElementType::Cabin;
	}
	if (normalized == "bed") {
		return domain::world::MapElementType::Bed;
	}
	if (normalized == "npc") {
		return domain::world::MapElementType::Npc;
	}
	if (normalized == "communitycenter") {
		return domain::world::MapElementType::CommunityCenter;
	}
	if (normalized == "portal") {
		return domain::world::MapElementType::Portal;
	}
	if (normalized == "dungeonchest") {
		return domain::world::MapElementType::DungeonChest;
	}
	if (normalized == "cowshed") {
		return domain::world::MapElementType::Cowshed;
	}
	if (normalized == "henhouse") {
		return domain::world::MapElementType::Henhouse;
	}
	return domain::world::MapElementType::Generic;
}

std::vector<TomlWorldLoader::HomeSpec>
TomlWorldLoader::read_home_specs(const toml::table &root)
{
	std::vector<HomeSpec> homes;
	if (const toml::array *array = root["home_interiors"].as_array()) {
		for (std::size_t index = 0; index < array->size(); ++index) {
			if (const toml::table *data =
				    (*array)[index].as_table()) {
				homes.push_back(HomeSpec{
					.data = data,
					.name = "Home Interior " +
						std::to_string(index + 1),
				});
			}
		}
		return homes;
	}
	if (const toml::table *data = root["home_interior"].as_table()) {
		homes.push_back(HomeSpec{
			.data = data,
			.name = "Home Interior",
		});
	}
	return homes;
}

std::vector<const toml::table *>
TomlWorldLoader::read_cavern_levels(const toml::table &root)
{
	std::vector<const toml::table *> levels;
	if (const toml::array *array = root["cavern_levels"].as_array()) {
		for (const toml::node &node : *array) {
			if (const toml::table *data = node.as_table()) {
				levels.push_back(data);
			}
		}
	}
	return levels;
}

std::optional<core::MapId> TomlWorldLoader::resolve_portal_target(
	const std::string_view destination_map, const int destination_level,
	const int destination_cabin, const MapIds &map_ids)
{
	const std::string normalized =
		StringUtils::to_lower(std::string{ destination_map });
	std::string key = normalized;

	if (normalized == "homeinterior") {
		if (destination_cabin >= 0) {
			key = "home_interior_" +
			      std::to_string(destination_cabin + 1);
		} else if (destination_level > 0) {
			key = "home_interior_" +
			      std::to_string(destination_level);
		} else {
			key = "home_interior";
		}
	} else if (normalized == "cavern") {
		key = "cavern_" + std::to_string(destination_level > 0 ?
							 destination_level :
							 1);
	}

	const auto found = map_ids.find(key);
	if (found == map_ids.end()) {
		return std::nullopt;
	}
	return found->second;
}

void TomlWorldLoader::add_cells(const toml::table &table,
				domain::world::Map &map)
{
	TomlUtils::for_each_table(
		table, "cells", [&map](const toml::table &cell) {
			map.add_cell(domain::world::MapCell{
				.position = get_coordinate(cell),
				.properties = parse_properties(cell),
			});
		});
}

void TomlWorldLoader::add_walls(const toml::table &table,
				domain::world::Map &map)
{
	TomlUtils::for_each_table(
		table, "walls", [&map](const toml::table &wall) {
			const math::Coordinate position = get_coordinate(wall);
			domain::world::Tile tile = parse_tile(wall);
			if (!tile.properties.walkable) {
				map.add_cell(domain::world::MapCell{
					.position = position,
					.properties = tile.properties,
				});
			}
			map.add_element(domain::world::MapElement{
				.type = domain::world::MapElementType::Wall,
				.position = position,
				.tile = std::move(tile),
			});
		});
}

void TomlWorldLoader::add_overlays(const toml::table &table,
				   domain::world::Map &map)
{
	TomlUtils::for_each_table(
		table, "overlays", [&map](const toml::table &overlay) {
			const math::Coordinate position =
				get_coordinate(overlay);
			domain::world::Tile tile = parse_tile(overlay);
			if (!tile.properties.walkable) {
				map.add_cell(domain::world::MapCell{
					.position = position,
					.properties = tile.properties,
				});
			}
			map.set_overlay(position, std::move(tile));
		});
}

std::optional<std::string>
TomlWorldLoader::read_npc_id(const toml::table &table,
			     const std::string_view key)
{
	const std::string value = TomlUtils::get_string(table, key);
	if (value.empty()) {
		return std::nullopt;
	}
	return StringUtils::to_lower(value);
}

std::optional<std::string>
TomlWorldLoader::parse_npc_id(const toml::table &table)
{
	for (const std::string_view key : { "npc_id", "id", "name" }) {
		if (std::optional<std::string> id = read_npc_id(table, key)) {
			return id;
		}
	}
	return std::nullopt;
}

void TomlWorldLoader::add_entities(const toml::table &table,
				   const MapIds &map_ids,
				   domain::world::Map &map,
				   std::vector<domain::world::MapElement> &beds)
{
	TomlUtils::for_each_table(
		table, "entities", [&](const toml::table &entity) {
			const domain::world::MapElementType type =
				parse_entity_type(
					TomlUtils::get_string(entity, "type"));

			domain::world::MapElement element{
				.type = type,
				.position = get_coordinate(entity),
				.tile = parse_tile(entity),
				.footprint =
					math::Coordinate{
						TomlUtils::get_int(
							entity,
							"footprint_width", 1),
						TomlUtils::get_int(
							entity,
							"footprint_height",
							1) },
				.footprint_offset =
					math::Coordinate{
						TomlUtils::get_int(
							entity,
							"footprint_offset_x",
							0),
						TomlUtils::get_int(
							entity,
							"footprint_offset_y",
							0) },
			};

			if (type == domain::world::MapElementType::Npc) {
				element.npc_id = parse_npc_id(entity);
			} else if (type ==
				   domain::world::MapElementType::Portal) {
				const std::optional<core::MapId> target =
					resolve_portal_target(
						TomlUtils::get_string(
							entity, "target_map"),
						-1, -1, map_ids);
				if (!target) {
					return;
				}
				element.target = domain::world::MapPosition{
					.map_id = *target,
					.coordinate =
						math::Coordinate{
							TomlUtils::get_int(
								entity,
								"target_x"),
							TomlUtils::get_int(
								entity,
								"target_y"),
						},
				};
			}

			if (type == domain::world::MapElementType::Bed) {
				beds.push_back(element);
			}
			map.add_element(std::move(element));
		});
}

void TomlWorldLoader::add_npcs(const toml::table &table,
			       domain::world::Map &map)
{
	TomlUtils::for_each_table(
		table, "npcs", [&map](const toml::table &npc) {
			map.add_element(domain::world::MapElement{
				.type = domain::world::MapElementType::Npc,
				.position = get_coordinate(npc),
				.tile = parse_tile(npc),
				.npc_id = parse_npc_id(npc),
			});
		});
}

void TomlWorldLoader::add_portals(const toml::table &table,
				  const MapIds &map_ids,
				  domain::world::Map &map)
{
	TomlUtils::for_each_table(table, "portals", [&](const toml::table &portal) {
		const std::optional<core::MapId> target = resolve_portal_target(
			TomlUtils::get_string(portal, "destination_map"),
			TomlUtils::get_int(portal, "destination_level", -1),
			TomlUtils::get_int(portal, "destination_cabin", -1),
			map_ids);
		if (!target) {
			return;
		}
		map.add_element(domain::world::MapElement{
			.type = domain::world::MapElementType::Portal,
			.position = get_coordinate(portal),
			.target =
				domain::world::MapPosition{
					.map_id = *target,
					.coordinate =
						math::Coordinate{
							TomlUtils::get_int(
								portal,
								"destination_x"),
							TomlUtils::get_int(
								portal,
								"destination_y"),
						},
				},
		});
	});
}

void TomlWorldLoader::add_spawn_zones(const toml::table &table,
				      domain::world::Map &map)
{
	TomlUtils::for_each_table(
		table, "spawn_zones", [&map](const toml::table &zone) {
			const std::string type = StringUtils::to_lower(
				TomlUtils::get_string(zone, "type"));
			const domain::world::SpawnZoneType spawn_type =
				(type == "monsters" || type == "monstruos") ?
					domain::world::SpawnZoneType::Monsters :
					domain::world::SpawnZoneType::Minerals;
			(void)map.add_spawn_zone(domain::world::SpawnZone{
				.type = spawn_type,
				.origin = get_coordinate(zone),
				.width = TomlUtils::get_int(zone, "width"),
				.height = TomlUtils::get_int(zone, "height"),
			});
		});
}

std::optional<math::Coordinate>
TomlWorldLoader::find_bed_spawn(const domain::world::Map &map,
				const domain::world::MapElement &bed)
{
	const int max_radius = std::max(map.get_width(), map.get_height());
	for (int radius = 1; radius <= max_radius; ++radius) {
		for (int dy = -radius; dy <= radius; ++dy) {
			for (int dx = -radius; dx <= radius; ++dx) {
				if (std::max(std::abs(dx), std::abs(dy)) !=
				    radius) {
					continue;
				}
				const math::Coordinate candidate{
					bed.position.x + dx,
					bed.position.y + dy,
				};
				if (map.is_walkable(candidate)) {
					return candidate;
				}
			}
		}
	}
	return map.find_default_spawn();
}

void TomlWorldLoader::add_beds(
	domain::world::Map &map, const core::MapId map_id,
	const std::vector<domain::world::MapElement> &beds,
	core::PlaceableId &next_placeable_id)
{
	const core::ItemId BED_ITEM_ID{ "bed" };
	for (const domain::world::MapElement &bed : beds) {
		const core::PlaceableId placeable_id = next_placeable_id;
		++next_placeable_id;
		(void)map.add_placeable(
			std::make_unique<domain::decoration::Bed>(
				placeable_id, BED_ITEM_ID,
				domain::world::MapPosition{
					.map_id = map_id,
					.coordinate = bed.position,
				},
				find_bed_spawn(map, bed).value_or(
					bed.position)));
	}
}

std::unique_ptr<domain::world::Map>
TomlWorldLoader::parse_map(const toml::table &table, const MapSpec &spec,
			   const MapIds &map_ids,
			   core::PlaceableId &next_placeable_id)
{
	auto map = std::make_unique<domain::world::Map>(
		spec.id, spec.name, TomlUtils::get_int(table, "width"),
		TomlUtils::get_int(table, "height"), spec.type,
		spec.cavern_level);

	TomlUtils::for_each_table(
		table, "tiles", [&map, &spec](const toml::table &tile) {
			domain::world::Tile parsed = parse_tile(tile);
			parsed.properties.tillable =
				parsed.properties.tillable &&
				parsed.properties.walkable &&
				spec.type == domain::world::MapType::Farm;
			parsed.properties.plantable =
				parsed.properties.plantable &&
				parsed.properties.walkable;
			map->set_tile(get_coordinate(tile), std::move(parsed));
		});

	add_overlays(table, *map);
	add_walls(table, *map);
	add_cells(table, *map);

	std::vector<domain::world::MapElement> beds;
	add_entities(table, map_ids, *map, beds);
	add_npcs(table, *map);
	add_portals(table, map_ids, *map);
	add_spawn_zones(table, *map);
	add_beds(*map, spec.id, beds, next_placeable_id);

	return map;
}

void TomlWorldLoader::load(domain::world::World &world,
			   const toml::table &root) const
{
	const std::vector<HomeSpec> homes = read_home_specs(root);
	const std::vector<const toml::table *> caverns =
		read_cavern_levels(root);

	const std::uint16_t home_count =
		static_cast<std::uint16_t>(homes.size());
	const core::MapId farm_id{ 0 };
	const core::MapId town_id{ static_cast<std::uint16_t>(1U +
							      home_count) };
	const std::uint16_t first_cavern_id =
		static_cast<std::uint16_t>(2U + home_count);

	MapIds map_ids;
	map_ids.emplace("farm", farm_id);
	map_ids.emplace("town", town_id);
	for (std::size_t index = 0; index < homes.size(); ++index) {
		map_ids.emplace(
			"home_interior_" + std::to_string(index + 1),
			core::MapId{ static_cast<std::uint16_t>(1U + index) });
	}
	if (!homes.empty()) {
		map_ids.emplace("home_interior", core::MapId{ 1 });
	}
	for (std::size_t index = 0; index < caverns.size(); ++index) {
		map_ids.emplace("cavern_" + std::to_string(index + 1),
				core::MapId{ static_cast<std::uint16_t>(
					first_cavern_id + index) });
	}

	core::PlaceableId next_placeable_id{ 1 };
	std::vector<std::unique_ptr<domain::world::Map> > maps;

	if (const toml::table *farm = root["farm"].as_table()) {
		maps.push_back(parse_map(
			*farm,
			MapSpec{ .id = farm_id,
				 .name = "Farm",
				 .type = domain::world::MapType::Farm },
			map_ids, next_placeable_id));
	}

	for (std::size_t index = 0; index < homes.size(); ++index) {
		maps.push_back(parse_map(
			*homes[index].data,
			MapSpec{ .id = core::MapId{ static_cast<std::uint16_t>(
					 1U + index) },
				 .name = homes[index].name,
				 .type = domain::world::MapType::HomeInterior },
			map_ids, next_placeable_id));
	}

	if (const toml::table *town = root["town"].as_table()) {
		maps.push_back(parse_map(
			*town,
			MapSpec{ .id = town_id,
				 .name = "Town",
				 .type = domain::world::MapType::Town },
			map_ids, next_placeable_id));
	}

	for (std::size_t index = 0; index < caverns.size(); ++index) {
		maps.push_back(parse_map(
			*caverns[index],
			MapSpec{ .id = core::MapId{ static_cast<std::uint16_t>(
					 first_cavern_id + index) },
				 .name = "Cavern Level " +
					 std::to_string(index + 1),
				 .type = domain::world::MapType::Cavern,
				 .cavern_level = static_cast<int>(index) + 1 },
			map_ids, next_placeable_id));
	}

	world.clear_maps();
	for (std::unique_ptr<domain::world::Map> &map : maps) {
		world.add_map(std::move(map));
	}
}

void TomlWorldLoader::load(domain::world::World &world,
			   const std::string &path) const
{
	load(world, toml::parse_file(path));
}
} // namespace infrastructure::config
