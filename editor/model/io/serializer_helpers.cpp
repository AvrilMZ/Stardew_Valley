#include "serializer_helpers.h"

#include "map.h"
#include "sprite_sheet.h"
#include "utils.h"
#include "common/asset_paths.h"
#include "common/map_sheet.h"
#include <map>
#include <stdexcept>
#include <utility>
#include <iostream>

/*
 * El servidor no debe conocer rutas de imágenes. A partir de la ruta que
 * usa el editor obtenemos el ID de hoja compartido con el cliente.
 */
int SerializerHelpers::asset_id_from_path(const QString &path)
{
	static const std::map<std::string, MapSheet> files = {
		{ "", MapSheet::NONE },
		{ "environment-stardew-valley-tilesets.png",
		  MapSheet::TILESETS },
		{ "tilesets-wallsandfloors.png", MapSheet::WALLS_AND_FLOORS },
		{ "fence.png", MapSheet::FENCE },
		{ "tilesets_furniture.png", MapSheet::FURNITURE },
		{ "environment-trees.png", MapSheet::TREES },
		{ "tilesets_cabins.png", MapSheet::CABINS },
		{ "pelicantown_buildings.png", MapSheet::TOWN_BUILDINGS },
		{ "npc_clint.png", MapSheet::NPC_CLINT },
		{ "npc_marnie.png", MapSheet::NPC_MARNIE },
		{ "npc_pierre.png", MapSheet::NPC_PIERRE },
		{ "npc_robin.png", MapSheet::NPC_ROBIN },
		{ "environment-grass.png", MapSheet::GRASS },
		{ "dungeon_tileset.png", MapSheet::DUNGEON },
		{ "tilesets_farmhouse.png", MapSheet::FARMHOUSE },
		{ "Tilesets-Farm-Buildings.png", MapSheet::FARMBUILDINGS}
	};

	const std::string value = path.toStdString();
	const std::string file = value.substr(value.find_last_of('/') + 1);
	const auto found = files.find(file);
	if (found == files.end()) {
		throw std::runtime_error("No se pudo asignar un ID al asset " +
					 file);
	}
	return static_cast<int>(found->second);
}

QString SerializerHelpers::asset_path_from_id(int id)
{
	static const std::map<MapSheet, std::string> files = {
		{ MapSheet::NONE, "" },
		{ MapSheet::TILESETS,
		  AssetPaths::getAssetsPath(
			  "farm/environment/environment-stardew-valley-tilesets.png") },
		{ MapSheet::WALLS_AND_FLOORS,
		  AssetPaths::getAssetsPath(
			  "farm/environment/tilesets-wallsandfloors.png") },
		{ MapSheet::FENCE,
		  AssetPaths::getAssetsPath("farm/environment/fence.png") },
		{ MapSheet::FURNITURE,
		  AssetPaths::getAssetsPath(
			  "farm/environment/tilesets_furniture.png") },
		{ MapSheet::FARMHOUSE,
		  AssetPaths::getAssetsPath(
			  "farm/environment/tilesets_farmhouse.png") },
		{ MapSheet::TREES,
		  AssetPaths::getAssetsPath(
			  "farm/environment/environment-trees.png") },
		{ MapSheet::CABINS,
		  AssetPaths::getAssetsPath(
			  "farm/environment/tilesets_cabins.png") },
		{ MapSheet::TOWN_BUILDINGS,
		  AssetPaths::getAssetsPath(
			  "market/world/stardewvalley/pelicantown_buildings.png") },
		{ MapSheet::NPC_CLINT,
		  AssetPaths::getAssetsPath("market/npcs/npc_clint.png") },
		{ MapSheet::NPC_MARNIE,
		  AssetPaths::getAssetsPath("market/npcs/npc_marnie.png") },
		{ MapSheet::NPC_PIERRE,
		  AssetPaths::getAssetsPath("market/npcs/npc_pierre.png") },
		{ MapSheet::NPC_ROBIN,
		  AssetPaths::getAssetsPath("market/npcs/npc_robin.png") },
		{ MapSheet::GRASS,
		  AssetPaths::getAssetsPath(
			  "farm/environment/environment-grass.png") },
		{ MapSheet::DUNGEON,
		  AssetPaths::getAssetsPath(
			  "caverns/environment/dungeon_tileset.png") },
		{ MapSheet::FARMBUILDINGS, AssetPaths::getAssetsPath("farm/environment/Tilesets-Farm-Buildings.png")}
	};
	const auto found = files.find(static_cast<MapSheet>(id));
	if (found == files.end()) {
		throw std::runtime_error(
			"No se pudo asignar una ruta al asset con ID " +
			std::to_string(id));
	}
	return QString::fromStdString(found->second);
}

std::string SerializerHelpers::entity_type_to_string(const EntityType type)
{
	switch (type) {
	case EntityType::Generic:
		return "Generic";
	case EntityType::Cabin:
		return "Cabin";
	case EntityType::Bed:
		return "Bed";
	case EntityType::CommunityCenter:
		return "CommunityCenter";
	case EntityType::DungeonChest:
		return "DungeonChest";
	case EntityType::PierreShop:
		return "PierreShop";
	case EntityType::ClintShop:
		return "ClintShop";
	case EntityType::Cowshed:
		return "Cowshed";
	case EntityType::Henhouse:
		return "Henhouse";
	default:
		throw std::runtime_error("Tipo de entidad inválido");
	}
}

EntityType SerializerHelpers::string_to_entity_type(const std::string &value)
{
	if (value == "Generic") {
		return EntityType::Generic;
	}
	if (value == "Cabin") {
		return EntityType::Cabin;
	}
	if (value == "Bed") {
		return EntityType::Bed;
	}
	if (value == "CommunityCenter") {
		return EntityType::CommunityCenter;
	}
	if (value == "DungeonChest") {
		return EntityType::DungeonChest;
	}
	if (value == "PierreShop") {
		return EntityType::PierreShop;
	}
	if (value == "ClintShop") {
		return EntityType::ClintShop;
	}
	if (value == "Cowshed") {
		return EntityType::Cowshed;
	}
	if (value == "Henhouse") {
		return EntityType::Henhouse;
	}
	throw std::runtime_error("Tipo de entidad inválido");
}
std::string SerializerHelpers::portal_type_to_string(const PortalType type)
{
	switch (type) {
	case PortalType::NONE:
		return "NONE";
	case PortalType::PREVIOUS_LEVEL:
		return "PREVIOUS_LEVEL";
	case PortalType::NEXT_LEVEL:
		return "NEXT_LEVEL";
	case PortalType::FARM:
		return "FARM";
	}
	throw std::runtime_error("Tipo de portal inválido");
}
PortalType SerializerHelpers::string_to_portal_type(const std::string &value)
{
	if (value == "NONE") {
		return PortalType::NONE;
	}
	if (value == "PREVIOUS_LEVEL") {
		return PortalType::PREVIOUS_LEVEL;
	}
	if (value == "NEXT_LEVEL") {
		return PortalType::NEXT_LEVEL;
	}
	if (value == "FARM") {
		return PortalType::FARM;
	}
	throw std::runtime_error("Tipo de portal desconocido");
}

std::string SerializerHelpers::npc_name_to_string(const NPCName name)
{
	switch (name) {
	case NPCName::Marnie:
		return "Marnie";
	case NPCName::Clint:
		return "Clint";
	case NPCName::Pierre:
		return "Pierre";
	case NPCName::Robin:
		return "Robin";
	case NPCName::NONE:
		return "";
	}
	return "";
}

NPCName SerializerHelpers::string_to_npc_name(const std::string &value)
{
	if (value == "Marnie") {
		return NPCName::Marnie;
	}
	if (value == "Clint") {
		return NPCName::Clint;
	}
	if (value == "Pierre") {
		return NPCName::Pierre;
	}
	if (value == "Robin") {
		return NPCName::Robin;
	}
	return NPCName::NONE;
}

std::string SerializerHelpers::spawn_type_to_string(const SpawnType type)
{
	switch (type) {
	case SpawnType::MINERALS:
		return "MINERALS";
	case SpawnType::MONSTERS:
		return "MONSTERS";
	}
	throw std::runtime_error("Tipo de spawn inválido");
}

SpawnType SerializerHelpers::string_to_spawn_type(const std::string &value)
{
	if (value == "MINERALS") {
		return SpawnType::MINERALS;
	}
	if (value == "MONSTERS") {
		return SpawnType::MONSTERS;
	}
	throw std::runtime_error("Tipo de spawn desconocido");
}

std::string SerializerHelpers::map_type_to_string(const MapType type)
{
	switch (type) {
	case MapType::Farm:
		return "Farm";
	case MapType::Town:
		return "Town";
	case MapType::HomeInterior:
		return "HomeInterior";
	case MapType::Cavern:
		return "Cavern";
	}
	throw std::runtime_error("Tipo de mapa inválido");
}

MapType SerializerHelpers::string_to_map_type(const std::string &value)
{
	if (value == "Farm") {
		return MapType::Farm;
	}
	if (value == "Town") {
		return MapType::Town;
	}
	if (value == "HomeInterior") {
		return MapType::HomeInterior;
	}
	if (value == "Cavern") {
		return MapType::Cavern;
	}
	throw std::runtime_error("Tipo de mapa desconocido");
}

void SerializerHelpers::add_properties(toml::table &t, const TileProperties &p)
{
	if (p.walkable)
		t.insert("walkable", true);
	if (p.tillable)
		t.insert("tillable", true);
	if (p.plantable)
		t.insert("plantable", true);
	if (p.interactable)
		t.insert("interactable", true);
	if (p.spawn_zone)
		t.insert("spawn_zone", true);
	if (p.mineral_zone)
		t.insert("mineral_zone", true);
}

toml::table SerializerHelpers::tile_to_toml(const Tile &tile, int x, int y)
{
	toml::table t;
	t.insert("x", x);
	t.insert("y", y);
	const int asset = SerializerHelpers::asset_id_from_path(tile.asset_path);
	if (asset != static_cast<int>(MapSheet::NONE)) {
		t.insert("asset_id", asset);
	}
	if (tile.sprite_x != 0) {
		t.insert("sprite_x", tile.sprite_x);
	}
	if (tile.sprite_y != 0) {
		t.insert("sprite_y", tile.sprite_y);
	}
	if (tile.sprite_width != TILE_SIZE) {
		t.insert("sprite_width", tile.sprite_width);
	}
	if (tile.sprite_height != TILE_SIZE) {
		t.insert("sprite_height", tile.sprite_height);
	}
	add_properties(t, tile.properties);
	t.is_inline(true);
	return t;
}

toml::table SerializerHelpers::cell_to_toml(const Cell &cell)
{
	toml::table t;
	t.insert("x", cell.x);
	t.insert("y", cell.y);
	add_properties(t, cell.properties);
	t.is_inline(true);
	return t;
}

toml::table SerializerHelpers::entity_to_toml(const MapEntity &entity,
					    const SpriteSheet &sheet)
{
	toml::table t = tile_to_toml(entity.tile, entity.x, entity.y);
	t.insert("type", entity_type_to_string(entity.type));

	/*
	 * La caja física es dato de juego.
	 */
	const TileOption *option = sheet.find_tile(entity.tile);
	const Collision *collision = &entity.tile.collision;
	if (option != nullptr) {
		collision = &option->tile.collision;
	}
	if (collision->footprint_w != 1 || collision->footprint_h != 1 ||
	    collision->offset_x != 0 || collision->offset_y != 0) {
		t.insert("footprint_width", collision->footprint_w);
		t.insert("footprint_height", collision->footprint_h);
		t.insert("footprint_offset_x", collision->offset_x);
		t.insert("footprint_offset_y", collision->offset_y);
	}
	t.is_inline(true);
	return t;
}

std::vector<Cell> SerializerHelpers::expand_cells(const Tile &tile, int x, int y,
						 const SpriteSheet &sheet)
{
	std::vector<Cell> result;
	const TileOption *option = sheet.find_tile(tile);
	if (!option) {
		std::cerr << "\n========== SPRITE NO ENCONTRADO ==========\n";
		std::cerr << "Posicion del tile en el mapa:\n";
		std::cerr << "X: " << x << "\n";
		std::cerr << "Y: " << y << "\n";

		std::cerr << "Asset path: "
				<< tile.asset_path.toStdString() << "\n";

		std::cerr << "Sprite X: " << tile.sprite_x << "\n";
		std::cerr << "Sprite Y: " << tile.sprite_y << "\n";
		std::cerr << "Sprite Width: " << tile.sprite_width << "\n";
		std::cerr << "Sprite Height: " << tile.sprite_height << "\n";

		std::cerr << "==========================================\n";
		throw std::runtime_error(
			"No se encontró la definición del sprite");
	}
	for (std::size_t i = 0; i < option->cells.size(); ++i) {
		const TileCell &definition = option->cells[i];
		Cell cell;
		cell.x = x + definition.offset_x / TILE_SIZE;
		cell.y = y + definition.offset_y / TILE_SIZE;
		cell.properties = definition.properties;
		result.push_back(cell);
	}
	return result;
}

TileProperties SerializerHelpers::properties_from_toml(const toml::table &data)
{
	TileProperties properties;
	properties.walkable = data["walkable"].value_or(false);
	properties.tillable = data["tillable"].value_or(false);
	properties.plantable = data["plantable"].value_or(false);
	properties.interactable = data["interactable"].value_or(false);
	properties.spawn_zone = data["spawn_zone"].value_or(false);
	properties.mineral_zone = data["mineral_zone"].value_or(false);
	return properties;
}

Tile SerializerHelpers::tile_from_toml(const toml::table &data,
				     const TileLayer layer)
{
	Tile tile{};
	tile.sprite_x = data["sprite_x"].value_or(0);
	tile.sprite_y = data["sprite_y"].value_or(0);
	tile.sprite_width = data["sprite_width"].value_or(TILE_SIZE);
	tile.sprite_height = data["sprite_height"].value_or(TILE_SIZE);
	if (tile.sprite_width <= 0 || tile.sprite_height <= 0) {
		throw std::runtime_error("Dimensiones de sprite inválidas");
	}
	tile.asset_path = asset_path_from_id(data["asset_id"].value_or(0));
	tile.layer = layer;
	tile.properties = properties_from_toml(data);
	tile.collision.footprint_w = data["footprint_width"].value_or(1);
	tile.collision.footprint_h = data["footprint_height"].value_or(1);
	tile.collision.offset_x = data["footprint_offset_x"].value_or(0);
	tile.collision.offset_y = data["footprint_offset_y"].value_or(0);
	return tile;
}

toml::table SerializerHelpers::map_to_toml(const Map &map,
					 const SpriteSheet &sheet)
{
	toml::array tiles;
	toml::array overlays;
	for (int y = 0; y < map.get_height(); ++y) {
		for (int x = 0; x < map.get_width(); ++x) {
			tiles.push_back(tile_to_toml(map.get_tile(x, y), x, y));
			if (map.has_overlay_at(x, y)) {
				overlays.push_back(
					tile_to_toml(map.get_overlay(x, y), x, y));
			}
		}
	}
	const auto &map_walls = map.get_walls();
	toml::array walls;
	toml::array cells;
	for (const MapEntity &wall : map_walls) {
		walls.push_back(tile_to_toml(wall.tile, wall.x, wall.y));
	}
	for (const MapEntity &wall : map_walls) {
		auto cells_wall = expand_cells(wall.tile, wall.x, wall.y, sheet);
		for (Cell &cell : cells_wall) {
			const Tile &ground = map.get_tile(cell.x, cell.y);
			cell.properties.spawn_zone =
				ground.properties.spawn_zone;
			cell.properties.mineral_zone =
				ground.properties.mineral_zone;
			cells.push_back(cell_to_toml(cell));
		}
	}
	const auto &map_entities = map.get_entities();
	toml::array entities;
	for (const MapEntity &entity : map_entities) {
		entities.push_back(entity_to_toml(entity, sheet));
		auto cells_entity =
			expand_cells(entity.tile, entity.x, entity.y, sheet);
		for (Cell &cell : cells_entity) {
			const Tile &ground = map.get_tile(cell.x, cell.y);
			cell.properties.spawn_zone =
				ground.properties.spawn_zone;
			cell.properties.mineral_zone =
				ground.properties.mineral_zone;
			cells.push_back(cell_to_toml(cell));
		}
	}
	const auto &map_npcs = map.get_npcs();
	toml::array npcs;
	for (const NPC &npc : map_npcs) {
		toml::table npc_data = tile_to_toml(npc.tile, npc.x, npc.y);
		npc_data.insert("name", npc_name_to_string(npc.name));
		npcs.push_back(std::move(npc_data));
		const auto cells_npc =
			expand_cells(npc.tile, npc.x, npc.y, sheet);
		for (const Cell &cell : cells_npc) {
			cells.push_back(cell_to_toml(cell));
		}
	}
	const auto &map_portals = map.get_portals();
	toml::array portals;
	for (const MapPortal &portal : map_portals) {
		toml::table table{
			{ "x", portal.x },
			{ "y", portal.y },
			{ "destination_map",
			  map_type_to_string(portal.destination_map) },
			{ "destination_level", portal.destination_level },
			{ "destination_cabin", portal.destination_cabin },
			{ "destination_x", portal.destination_x },
			{ "destination_y", portal.destination_y },
			{ "portal_type", portal_type_to_string(portal.type) }
		};
		table.is_inline(true);
		portals.push_back(std::move(table));
	}
	const auto &zones = map.get_spawn_zones();
	toml::array spawn_zones;
	for (const SpawnZone &zone : zones) {
		toml::table table{ { "type",
				     spawn_type_to_string(zone.spawn_type) },
				   { "x", zone.x },
				   { "y", zone.y },
				   { "width", zone.width },
				   { "height", zone.height } };
		table.is_inline(true);
		spawn_zones.push_back(std::move(table));
	}
	return toml::table{ { "width", map.get_width() },
			    { "height", map.get_height() },
			    { "tiles", std::move(tiles) },
			    { "overlays", std::move(overlays) },
			    { "walls", std::move(walls) },
			    { "entities", std::move(entities) },
			    { "cells", std::move(cells) },
			    { "npcs", std::move(npcs) },
			    { "portals", std::move(portals) },
			    { "spawn_zones", std::move(spawn_zones) } };
}

void SerializerHelpers::load_map(const toml::table &data, Map &map,
				const SpriteSheet &sheet)
{
	(void)sheet;
	auto width = data["width"].value<int>();
	auto height = data["height"].value<int>();
	if (!width || !height || *width < MIN_MAP_SIZE ||
	    *height < MIN_MAP_SIZE || *width > MAX_MAP_SIZE ||
	    *height > MAX_MAP_SIZE) {
		throw std::runtime_error(
			"Las dimensiones del mapa son inválidas");
	}
	// Las dimensiones se validan antes de modificar el mapa.
	map.resize(*width, *height);
	auto tiles = data["tiles"].as_array();
	auto overlays = data["overlays"].as_array();
	if (!tiles || !overlays) {
		throw std::runtime_error("Faltan tiles u overlays en el mapa");
	}
	const std::size_t expected = static_cast<std::size_t>(*width) *
				     static_cast<std::size_t>(*height);
	if (tiles->size() != expected) {
		throw std::runtime_error(
			"La cantidad de tiles del mapa es incorrecta");
	}

	for (const auto &node : *tiles) {
		auto tile_data = node.as_table();
		if (!tile_data) {
			throw std::runtime_error("Formato de tile inválido");
		}
		auto x = (*tile_data)["x"].value<int>();
		auto y = (*tile_data)["y"].value<int>();
		if (!x || !y || *x < 0 || *x >= *width || *y < 0 ||
		    *y >= *height) {
			throw std::runtime_error(
				"Coordenadas de tile inválidas");
		}
		Tile tile = tile_from_toml(*tile_data, TileLayer::Ground);
		map.set_tile(*x, *y, tile);
	}

	for (const auto &node : *overlays) {
		auto tile_data = node.as_table();
		if (!tile_data) {
			throw std::runtime_error("Formato de overlay inválido");
		}
		auto x = (*tile_data)["x"].value<int>();
		auto y = (*tile_data)["y"].value<int>();
		if (!x || !y || *x < 0 || *x >= *width || *y < 0 ||
		    *y >= *height) {
			throw std::runtime_error(
				"Coordenadas de overlay inválidas");
		}
		Tile tile = SerializerHelpers::tile_from_toml(*tile_data,
							    TileLayer::Overlay);
		map.set_overlay(*x, *y, tile);
	}
	auto walls = data["walls"].as_array();
	if (walls) {
		for (const auto &wall : *walls) {
			auto wall_data = wall.as_table();
			if (!wall_data) {
				throw std::runtime_error(
					"Formato de pared inválido");
			}
			auto x = (*wall_data)["x"].value<int>();
			auto y = (*wall_data)["y"].value<int>();
			if (!x || !y) {
				throw std::runtime_error(
					"Coordenadas de la pared inválidas");
			}
			Tile tile = SerializerHelpers::tile_from_toml(
				*wall_data, TileLayer::Wall);
			map.add_wall(*x, *y, tile);
		}
	}
	auto entities = data["entities"].as_array();
	if (!entities) {
		throw std::runtime_error("Faltan las entidades en el mapa");
	}
	for (const auto &node : *entities) {
		auto entity_data = node.as_table();
		if (!entity_data) {
			throw std::runtime_error("Formato de entidad inválido");
		}
		auto x = (*entity_data)["x"].value<int>();
		auto y = (*entity_data)["y"].value<int>();
		if (!x || !y) {
			throw std::runtime_error(
				"Coordenadas de entidad inválidas");
		}
		Tile tile = tile_from_toml(*entity_data, TileLayer::Entity);
		auto type = (*entity_data)["type"].value<std::string>();
		if (!type) {
			throw std::runtime_error(
				"Falta el tipo de entidad en el TOML");
		}
		EntityType entity_type = string_to_entity_type(*type);
		map.add_entity(*x, *y, tile, entity_type);
	}
	auto npcs = data["npcs"].as_array();
	if (npcs) {
		for (const auto &node : *npcs) {
			auto npc_data = node.as_table();
			if (!npc_data) {
				throw std::runtime_error(
					"Formato de NPC inválido");
			}
			auto x = (*npc_data)["x"].value<int>();
			auto y = (*npc_data)["y"].value<int>();
			auto name = (*npc_data)["name"].value<std::string>();
			if (!x || !y || !name) {
				throw std::runtime_error(
					"Datos de NPC incompletos");
			}
			Tile tile = tile_from_toml(*npc_data, TileLayer::NPC);
			NPCName npc_name = string_to_npc_name(*name);
			map.add_npc(*x, *y, tile, npc_name);
		}
	}
	auto portals = data["portals"].as_array();
	if (!portals) {
		throw std::runtime_error("Faltan los portales en el mapa");
	}
	for (const auto &node : *portals) {
		auto portal_data = node.as_table();
		if (!portal_data) {
			throw std::runtime_error("Formato de portal inválido");
		}
		auto x = (*portal_data)["x"].value<int>();
		auto y = (*portal_data)["y"].value<int>();
		auto destination_map =
			(*portal_data)["destination_map"].value<std::string>();
		auto destination_level =
			(*portal_data)["destination_level"].value<int>();
		auto destination_cabin =
			(*portal_data)["destination_cabin"].value<int>();
		auto destination_x = (*portal_data)["destination_x"].value<int>();
		auto destination_y = (*portal_data)["destination_y"].value<int>();
		if (!x || !y || !destination_map || !destination_level ||
		    !destination_cabin || !destination_x || !destination_y) {
			throw std::runtime_error(
				"Hay un portal con datos incompletos");
		}
		PortalType portal_type = PortalType::NONE;
		if (auto type_name =
			    (*portal_data)["portal_type"].value<std::string>()) {
			portal_type = string_to_portal_type(*type_name);
		}
		MapPortal portal{ *x,
				  *y,
				  string_to_map_type(*destination_map),
				  *destination_level,
				  *destination_cabin,
				  *destination_x,
				  *destination_y,
				  portal_type };
		map.add_portal(portal);
	}
	auto spawn_zones = data["spawn_zones"].as_array();
	if (spawn_zones) {
		for (const auto &node : *spawn_zones) {
			auto spawn_zone = node.as_table();
			if (!spawn_zone) {
				throw std::runtime_error(
					"Formato de zona de spawneo incompletos");
			}
			auto x = (*spawn_zone)["x"].value<int>();
			auto y = (*spawn_zone)["y"].value<int>();
			auto spawn_width = (*spawn_zone)["width"].value<int>();
			auto spawn_height = (*spawn_zone)["height"].value<int>();
			auto type = (*spawn_zone)["type"].value<std::string>();
			if (!x || !y || !type || !spawn_width || !spawn_height) {
				throw std::runtime_error(
					"Datos de zona de spawneo incompletos");
			}
			if (*spawn_width <= 0 || *spawn_height <= 0 || *x < 0 ||
			    *y < 0 || *x + *spawn_width > map.get_width() ||
			    *y + *spawn_height > map.get_height()) {
				throw std::runtime_error(
					"Dimensiones o coordenadas de zona de spawneo inválidas");
			}
			SpawnType spawn_type = string_to_spawn_type(*type);
			SpawnZone zone{ spawn_type, *x, *y, *spawn_width,
					*spawn_height };
			map.add_spawn_zone(zone);
		}
	}
}
