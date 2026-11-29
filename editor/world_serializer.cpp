#include "world_serializer.h"
#include "common/asset_paths.h"
#include "common/map_sheet.h"
#include "utils.h"
#include <toml++/toml.hpp>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>
#include <sstream>
#include <utility>
#include <QString>
#include <vector>
#include <algorithm>
#include <iterator>

namespace
{
/*
* El servidor no debe conocer rutas de imágenes. A partir de la ruta que
* usa el editor obtenemos el ID de hoja compartido con el cliente.
*/
int assetIdFromPath(const QString &path)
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
		{ "tilesets_farmhouse.png", MapSheet::FARMHOUSE }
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

QString assetPathFromId(int id)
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
			  "caverns/environment/dungeon_tileset.png") }
	};
	const auto found = files.find(static_cast<MapSheet>(id));
	if (found == files.end()) {
		throw std::runtime_error(
			"No se pudo asignar una ruta al asset con ID " +
			std::to_string(id));
	}
	return QString::fromStdString(found->second);
}

std::string entityTypeToString(EntityType type)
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
	default:
		throw std::runtime_error("Tipo de entidad inválido");
	}
}

EntityType stringToEntityType(const std::string &value)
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
	throw std::runtime_error("Tipo de entidad inválido");
}
std::string portalTypeToString(PortalType type)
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
PortalType stringToPortalType(const std::string &value)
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

std::string npcNameToString(NPCName name)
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

NPCName stringToNPCName(const std::string &value)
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

std::string spawnTypeToString(SpawnType type)
{
	switch (type) {
	case SpawnType::MINERALS:
		return "MINERALS";
	case SpawnType::MONSTERS:
		return "MONSTERS";
	}
	throw std::runtime_error("Tipo de spawn inválido");
}

SpawnType stringToSpawnType(const std::string &value)
{
	if (value == "MINERALS") {
		return SpawnType::MINERALS;
	}
	if (value == "MONSTERS") {
		return SpawnType::MONSTERS;
	}
	throw std::runtime_error("Tipo de spawn desconocido");
}

std::string mapTypeToString(MapType type)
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
MapType stringToMapType(const std::string &value)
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
void addProperties(toml::table &t, const TileProperties &p)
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

toml::table tileToToml(const Tile &tile, int x, int y)
{
	toml::table t;
	t.insert("x", x);
	t.insert("y", y);
	const int asset = assetIdFromPath(tile.assetPath);
	if (asset != static_cast<int>(MapSheet::NONE)) {
		t.insert("asset_id", asset);
	}
	if (tile.spriteX != 0) {
		t.insert("sprite_x", tile.spriteX);
	}
	if (tile.spriteY != 0) {
		t.insert("sprite_y", tile.spriteY);
	}
	if (tile.spriteWidth != TILE_SIZE) {
		t.insert("sprite_width", tile.spriteWidth);
	}
	if (tile.spriteHeight != TILE_SIZE) {
		t.insert("sprite_height", tile.spriteHeight);
	}
	addProperties(t, tile.properties);
	t.is_inline(true);
	return t;
}

toml::table cellToToml(const Cell &cell)
{
	toml::table t;
	t.insert("x", cell.x);
	t.insert("y", cell.y);
	addProperties(t, cell.properties);
	t.is_inline(true);
	return t;
}

toml::table entityToToml(const MapEntity &entity, const SpriteSheet &sheet)
{
	toml::table t = tileToToml(entity.tile, entity.x, entity.y);
	t.insert("type", entityTypeToString(entity.type));

	// La caja física es dato de juego.
	const TileOption *option = sheet.findTile(entity.tile);
	const Collision &collision = option != nullptr ?
					     option->tile.collision :
					     entity.tile.collision;
	if (collision.footprintW != 1 || collision.footprintH != 1 ||
	    collision.offsetX != 0 || collision.offsetY != 0) {
		t.insert("footprint_width", collision.footprintW);
		t.insert("footprint_height", collision.footprintH);
		t.insert("footprint_offset_x", collision.offsetX);
		t.insert("footprint_offset_y", collision.offsetY);
	}
	t.is_inline(true);
	return t;
}

std::vector<Cell> expandCells(const Tile &tile, int x, int y,
			      const SpriteSheet &sheet)
{
	std::vector<Cell> result;
	const TileOption *option = sheet.findTile(tile);
	if (!option) {
		throw std::runtime_error(
			"No se encontró la definición del sprite");
	}
	for (std::size_t i = 0; i < option->cells.size(); ++i) {
		const TileCell &definition = option->cells[i];
		Cell cell;
		cell.x = x + definition.offsetX / TILE_SIZE;
		cell.y = y + definition.offsetY / TILE_SIZE;
		cell.properties = definition.properties;
		result.push_back(std::move(cell));
	}
	return result;
}

TileProperties propertiesFromToml(const toml::table &data)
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

Tile tileFromToml(const toml::table &data, TileLayer layer)
{
	Tile tile{};
	tile.spriteX = data["sprite_x"].value_or(0);
	tile.spriteY = data["sprite_y"].value_or(0);
	tile.spriteWidth = data["sprite_width"].value_or(TILE_SIZE);
	tile.spriteHeight = data["sprite_height"].value_or(TILE_SIZE);
	if (tile.spriteWidth <= 0 || tile.spriteHeight <= 0) {
		throw std::runtime_error("Dimensiones de sprite inválidas");
	}
	tile.assetPath = assetPathFromId(data["asset_id"].value_or(0));
	tile.layer = layer;
	tile.properties = propertiesFromToml(data);
	tile.collision.footprintW = data["footprint_width"].value_or(1);
	tile.collision.footprintH = data["footprint_height"].value_or(1);
	tile.collision.offsetX = data["footprint_offset_x"].value_or(0);
	tile.collision.offsetY = data["footprint_offset_y"].value_or(0);
	return tile;
}

toml::table mapToToml(const Map &map, const SpriteSheet &sheet)
{
	toml::array tiles;
	toml::array overlays;
	for (int y = 0; y < map.getHeight(); ++y) {
		for (int x = 0; x < map.getWidth(); ++x) {
			tiles.push_back(tileToToml(map.getTile(x, y), x, y));
			if (map.hasOverlayAt(x, y)) {
				overlays.push_back(
					tileToToml(map.getOverlay(x, y), x, y));
			}
		}
	}
	const auto &mapWalls = map.getWalls();
	toml::array walls;
	toml::array cells;
	std::transform((mapWalls).begin(), (mapWalls).end(),
		       std::back_inserter(walls), [](const auto &wall) {
			       return tileToToml(wall.tile, wall.x, wall.y);
		       });
	for (const MapEntity &wall : mapWalls) {
		auto cells_wall = expandCells(wall.tile, wall.x, wall.y, sheet);
		for (Cell &cell : cells_wall) {
			const Tile &ground = map.getTile(cell.x, cell.y);
			cell.properties.spawn_zone =
				ground.properties.spawn_zone;
			cell.properties.mineral_zone =
				ground.properties.mineral_zone;
			cells.push_back(cellToToml(cell));
		}
	}
	const auto &mapEntities = map.getEntities();
	toml::array entities;
	for (const MapEntity &entity : mapEntities) {
		entities.push_back(entityToToml(entity, sheet));
		auto cells_entity =
			expandCells(entity.tile, entity.x, entity.y, sheet);
		for (Cell &cell : cells_entity) {
			const Tile &ground = map.getTile(cell.x, cell.y);
			cell.properties.spawn_zone =
				ground.properties.spawn_zone;
			cell.properties.mineral_zone =
				ground.properties.mineral_zone;
			cells.push_back(cellToToml(cell));
		}
	}
	const auto &mapNPCs = map.getNPCs();
	toml::array npcs;
	for (const NPC &npc : mapNPCs) {
		toml::table npcData = tileToToml(npc.tile, npc.x, npc.y);
		npcData.insert("name", npcNameToString(npc.name));
		npcs.push_back(std::move(npcData));
		const auto cells_npc =
			expandCells(npc.tile, npc.x, npc.y, sheet);
		std::transform(cells_npc.begin(), cells_npc.end(),
			       std::back_inserter(cells), [](const Cell &cell) {
				       return cellToToml(cell);
			       });
	}
	const auto &mapPortals = map.getPortals();
	toml::array portals;
	std::transform(
		mapPortals.begin(), mapPortals.end(),
		std::back_inserter(portals), [](const MapPortal &portal) {
			toml::table table{
				{ "x", portal.x },
				{ "y", portal.y },
				{ "destination_map",
				  mapTypeToString(portal.destinationMap) },
				{ "destination_level",
				  portal.destinationLevel },
				{ "destination_cabin",
				  portal.destinationCabin },
				{ "destination_x", portal.destinationX },
				{ "destination_y", portal.destinationY },
				{ "portal_type",
				  portalTypeToString(portal.type) }
			};
			table.is_inline(true);
			return table;
		});
	const auto &zones = map.getSpawnZones();
	toml::array spawnZones;
	std::transform(
		zones.begin(), zones.end(), std::back_inserter(spawnZones),
		[](const SpawnZone &zone) {
			toml::table table{ { "type", spawnTypeToString(
							     zone.spawnType) },
					   { "x", zone.x },
					   { "y", zone.y },
					   { "width", zone.width },
					   { "height", zone.height } };
			table.is_inline(true);
			return table;
		});
	return toml::table{ { "width", map.getWidth() },
			    { "height", map.getHeight() },
			    { "tiles", std::move(tiles) },
			    { "overlays", std::move(overlays) },
			    { "walls", std::move(walls) },
			    { "entities", std::move(entities) },
			    { "cells", std::move(cells) },
			    { "npcs", std::move(npcs) },
			    { "portals", std::move(portals) },
			    { "spawn_zones", std::move(spawnZones) } };
}

void loadMap(const toml::table &data, Map &map, const SpriteSheet &sheet)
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
		auto tileData = node.as_table();
		if (!tileData) {
			throw std::runtime_error("Formato de tile inválido");
		}
		auto x = (*tileData)["x"].value<int>();
		auto y = (*tileData)["y"].value<int>();
		if (!x || !y || *x < 0 || *x >= *width || *y < 0 ||
		    *y >= *height) {
			throw std::runtime_error(
				"Coordenadas de tile inválidas");
		}
		Tile tile = tileFromToml(*tileData, TileLayer::Ground);
		map.setTile(*x, *y, tile);
	}

	for (const auto &node : *overlays) {
		auto tileData = node.as_table();
		if (!tileData) {
			throw std::runtime_error("Formato de overlay inválido");
		}
		auto x = (*tileData)["x"].value<int>();
		auto y = (*tileData)["y"].value<int>();
		if (!x || !y || *x < 0 || *x >= *width || *y < 0 ||
		    *y >= *height) {
			throw std::runtime_error(
				"Coordenadas de overlay inválidas");
		}
		Tile tile = tileFromToml(*tileData, TileLayer::Overlay);
		map.setOverlay(*x, *y, tile);
	}
	auto walls = data["walls"].as_array();
	if (walls) {
		for (const auto &wall : *walls) {
			auto wallData = wall.as_table();
			if (!wallData) {
				throw std::runtime_error(
					"Formato de pared inválido");
			}
			auto x = (*wallData)["x"].value<int>();
			auto y = (*wallData)["y"].value<int>();
			if (!x || !y) {
				throw std::runtime_error(
					"Coordenadas de la pared inválidas");
			}
			Tile tile = tileFromToml(*wallData, TileLayer::Wall);
			map.addWall(*x, *y, tile);
		}
	}
	auto entities = data["entities"].as_array();
	if (!entities) {
		throw std::runtime_error("Faltan las entidades en el mapa");
	}
	for (const auto &node : *entities) {
		auto entityData = node.as_table();
		if (!entityData) {
			throw std::runtime_error("Formato de entidad inválido");
		}
		auto x = (*entityData)["x"].value<int>();
		auto y = (*entityData)["y"].value<int>();
		if (!x || !y) {
			throw std::runtime_error(
				"Coordenadas de entidad inválidas");
		}
		Tile tile = tileFromToml(*entityData, TileLayer::Entity);
		auto type = (*entityData)["type"].value<std::string>();
		if (!type) {
			throw std::runtime_error(
				"Falta el tipo de entidad en el TOML");
		}
		EntityType entityType = stringToEntityType(*type);
		map.addEntity(*x, *y, tile, entityType);
	}
	auto npcs = data["npcs"].as_array();
	if (npcs) {
		for (const auto &node : *npcs) {
			auto npcData = node.as_table();
			if (!npcData) {
				throw std::runtime_error(
					"Formato de NPC inválido");
			}
			auto x = (*npcData)["x"].value<int>();
			auto y = (*npcData)["y"].value<int>();
			auto name = (*npcData)["name"].value<std::string>();
			if (!x || !y || !name) {
				throw std::runtime_error(
					"Datos de NPC incompletos");
			}
			Tile tile = tileFromToml(*npcData, TileLayer::NPC);
			NPCName npcName = stringToNPCName(*name);
			map.addNPC(*x, *y, tile, npcName);
		}
	}
	auto portals = data["portals"].as_array();
	if (!portals) {
		throw std::runtime_error("Faltan los portales en el mapa");
	}
	for (const auto &node : *portals) {
		auto portalData = node.as_table();
		if (!portalData) {
			throw std::runtime_error("Formato de portal inválido");
		}
		auto x = (*portalData)["x"].value<int>();
		auto y = (*portalData)["y"].value<int>();
		auto destinationMap =
			(*portalData)["destination_map"].value<std::string>();
		auto destinationLevel =
			(*portalData)["destination_level"].value<int>();
		auto destinationCabin =
			(*portalData)["destination_cabin"].value<int>();
		auto destinationX = (*portalData)["destination_x"].value<int>();
		auto destinationY = (*portalData)["destination_y"].value<int>();
		if (!x || !y || !destinationMap || !destinationLevel ||
		    !destinationCabin || !destinationX || !destinationY) {
			throw std::runtime_error(
				"Hay un portal con datos incompletos");
		}
		PortalType portalType = PortalType::NONE;
		if (auto typeName =
			    (*portalData)["portal_type"].value<std::string>()) {
			portalType = stringToPortalType(*typeName);
		}
		MapPortal portal{ *x,
				  *y,
				  stringToMapType(*destinationMap),
				  *destinationLevel,
				  *destinationCabin,
				  *destinationX,
				  *destinationY,
				  portalType };
		map.addPortal(portal);
	}
	auto spawn_zones = data["spawn_zones"].as_array();
	if (spawn_zones) {
		for (const auto &node : *spawn_zones) {
			auto spawnZone = node.as_table();
			if (!spawnZone) {
				throw std::runtime_error(
					"Formato de zona de spawneo incompletos");
			}
			auto x = (*spawnZone)["x"].value<int>();
			auto y = (*spawnZone)["y"].value<int>();
			auto spawnWidth = (*spawnZone)["width"].value<int>();
			auto spawnHeight = (*spawnZone)["height"].value<int>();
			auto type = (*spawnZone)["type"].value<std::string>();
			if (!x || !y || !type || !spawnWidth || !spawnHeight) {
				throw std::runtime_error(
					"Datos de zona de spawneo incompletos");
			}
			if (*spawnWidth <= 0 || *spawnHeight <= 0 || *x < 0 ||
			    *y < 0 || *x + *spawnWidth > map.getWidth() ||
			    *y + *spawnHeight > map.getHeight()) {
				throw std::runtime_error(
					"Dimensiones o coordenadas de zona de spawneo inválidas");
			}
			SpawnType spawnType = stringToSpawnType(*type);
			SpawnZone zone{ spawnType, *x, *y, *spawnWidth,
					*spawnHeight };
			map.addSpawnZone(zone);
		}
	}
}
} // namespace

void WorldSerializer::save(World &world, const SpriteSheet &sheet,
			   const std::string &path)
{
	std::string error;
	if (!world.validate(error)) {
		throw std::runtime_error(error);
	}
	world.generateHomeInteriors();
	world.configurePortals();

	toml::table worldTable;
	worldTable.insert("name", world.getName());
	worldTable.insert("max_players", world.getMaxPlayers());

	toml::table root;
	root.insert("farm", mapToToml(world.getFarm(), sheet));
	root.insert("town", mapToToml(world.getTown(), sheet));
	toml::array interiors;
	for (int i = 0; i < world.getHomeInteriorCount(); ++i) {
		toml::table interior =
			mapToToml(world.getHomeInterior(i), sheet);
		interior.insert("number", i);
		interiors.push_back(std::move(interior));
	}
	root.insert("home_interiors", std::move(interiors));
	toml::array levels;
	for (int i = 1; i <= world.getCountCavernLevels(); ++i) {
		toml::table level = mapToToml(world.getCavernLevel(i), sheet);
		level.insert("number", i);
		levels.push_back(std::move(level));
	}
	root.insert("cavern_levels", std::move(levels));
	std::ofstream file(path);
	if (!file) {
		throw std::runtime_error(
			"No se pudo abrir el archivo para guardar");
	}

	std::ostringstream worldStream;
	worldStream << toml::toml_formatter{
		worldTable, toml::toml_formatter::default_flags &
				    ~toml::format_flags::indentation
	};

	std::ostringstream rootStream;
	rootStream << toml::toml_formatter{
		root, toml::toml_formatter::default_flags &
			      ~toml::format_flags::indentation
	};

	file << "[world]\n" << worldStream.str() << "\n\n" << rootStream.str();
	if (!file) {
		throw std::runtime_error("Error al escribir el archivo TOML");
	}
}

World WorldSerializer::load(const std::string &path, const SpriteSheet &sheet)
{
	toml::table root;
	try {
		root = toml::parse_file(path);
	} catch (const toml::parse_error &error) {
		throw std::runtime_error("TOML inválido: " +
					 std::string(error.description()));
	}
	auto worldData = root["world"].as_table();
	if (!worldData) {
		throw std::runtime_error("Falta la sección [world]");
	}
	auto name = (*worldData)["name"].value<std::string>();
	auto maxPlayers = (*worldData)["max_players"].value<int>();
	if (!name || name->empty() || !maxPlayers || *maxPlayers < 0) {
		throw std::runtime_error("Nombre o versión de mundo inválidos");
	}
	World world(*name);
	auto farm = root["farm"].as_table();
	auto town = root["town"].as_table();
	auto home = root["home_interior"].as_table();
	auto homesInteriors = root["home_interiors"].as_array();
	if (!home && homesInteriors && !homesInteriors->empty()) {
		home = (*homesInteriors)[0].as_table();
	}
	auto levels = root["cavern_levels"].as_array();
	if (!farm || !home || !homesInteriors || !town || !levels) {
		throw std::runtime_error("Faltan mapas obligatorios del mundo");
	}
	if (levels->size() != 10) {
		throw std::runtime_error(
			"El mundo debe tener diez niveles de caverna");
	}
	loadMap(*farm, world.getFarm(), sheet);
	loadMap(*town, world.getTown(), sheet);
	loadMap(*home, world.getHomeInteriorTemplate(), sheet);
	world.generateHomeInteriors();
	if (homesInteriors->size() !=
	    static_cast<std::size_t>(world.getHomeInteriorCount())) {
		throw std::runtime_error(
			"La cantidad de interiores no coincide con las cabañas");
	}
	for (std::size_t i = 0; i < homesInteriors->size(); ++i) {
		auto interior = (*homesInteriors)[i].as_table();
		if (!interior) {
			throw std::runtime_error("Interior de cabaña inválido");
		}
		auto number = (*interior)["number"].value<int>();
		if (!number || *number != static_cast<int>(i)) {
			throw std::runtime_error(
				"Numeración de interiores inválida");
		}
		loadMap(*interior, world.getHomeInterior(static_cast<int>(i)),
			sheet);
	}
	for (std::size_t i = 0; i < levels->size(); ++i) {
		auto level = (*levels)[i].as_table();
		if (!level) {
			throw std::runtime_error("Nivel de caverna inválido");
		}
		auto number = (*level)["number"].value<int>();
		if (!number || *number != static_cast<int>(i + 1)) {
			throw std::runtime_error(
				"Numeración de niveles inválida");
		}
		loadMap(*level, world.getCavernLevel(static_cast<int>(i + 1)),
			sheet);
	}
	if (world.getMaxPlayers() != *maxPlayers) {
		throw std::runtime_error(
			"La cantidad máxima de jugadores no coincide con la cantidad de cabañas");
	}
	return world;
}
