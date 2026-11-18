#include "world_serializer.h"
#include "common/map_sheet.h"
#include <toml++/toml.hpp>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>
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
	const std::map<std::string, MapSheet> files = {
		{ "", MapSheet::NONE },
		{ "Environment-Stardew-Valley-Tilesets.png",
		  MapSheet::TILESETS },
		{ "Tilesets-WallsAndFloors.png", MapSheet::WALLS_AND_FLOORS },
		{ "Fence.png", MapSheet::FENCE },
		{ "Tilesets_Furniture.png", MapSheet::FURNITURE },
		{ "Environment-Trees.png", MapSheet::TREES },
		{ "Tilesets_Cabins.png", MapSheet::CABINS },
		{ "PelicanTown_Buildings.png", MapSheet::TOWN_BUILDINGS },
		{ "NPC_Clint.png", MapSheet::NPC_CLINT },
		{ "NPC_Marnie.png", MapSheet::NPC_MARNIE },
		{ "NPC_Pierre.png", MapSheet::NPC_PIERRE },
		{ "NPC_Robin.png", MapSheet::NPC_ROBIN },
		{ "Environment-Grass.png", MapSheet::GRASS },
		{ "Dungeon_Tileset.png", MapSheet::DUNGEON }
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
	const std::map<MapSheet, std::string> files = {
		{ MapSheet::NONE, "" },
		{ MapSheet::TILESETS,
		  AssetPaths::Farm::Environment::Enviroment },
		{ MapSheet::WALLS_AND_FLOORS,
		  AssetPaths::Farm::Environment::TilesetsFloorAndWalls },
		{ MapSheet::FENCE, AssetPaths::Farm::Environment::Fence },
		{ MapSheet::FURNITURE,
		  AssetPaths::Farm::Environment::TilesetsFurniture },
		{ MapSheet::TREES, AssetPaths::Farm::Environment::Trees },
		{ MapSheet::CABINS,
		  AssetPaths::Farm::Environment::TilesetsCabins },
		{ MapSheet::TOWN_BUILDINGS,
		  AssetPaths::Market::World::StardewValley::PelicanTownBuildings },
		{ MapSheet::NPC_CLINT, AssetPaths::Market::NPCs::Clint },
		{ MapSheet::NPC_MARNIE, AssetPaths::Market::NPCs::Marnie },
		{ MapSheet::NPC_PIERRE, AssetPaths::Market::NPCs::Pierre },
		{ MapSheet::NPC_ROBIN, AssetPaths::Market::NPCs::Robin },
		{ MapSheet::GRASS, AssetPaths::Farm::Environment::Grass },
		{ MapSheet::DUNGEON,
		  AssetPaths::Cavern::Environment::DungeonTileset }
	};
	const auto found = files.find(static_cast<MapSheet>(id));
	if (found == files.end()) {
		throw std::runtime_error(
			"No se pudo asignar una ruta al asset con ID " +
			std::to_string(id));
	}
	return QString::fromStdString(found->second);
}

std::string layerToString(TileLayer value)
{
	switch (value) {
	case TileLayer::Ground:
		return "Ground";
	case TileLayer::Overlay:
		return "Overlay";
	case TileLayer::Wall:
		return "Wall";
	case TileLayer::Entity:
		return "Entity";
	case TileLayer::NPC:
		return "NPC";
	}
	throw std::runtime_error("TileLayer inválido");
}

TileLayer stringToLayer(const std::string &value)
{
	if (value == "Ground") {
		return TileLayer::Ground;
	}
	if (value == "Overlay") {
		return TileLayer::Overlay;
	}
	if (value == "Wall") {
		return TileLayer::Wall;
	}
	if (value == "Entity") {
		return TileLayer::Entity;
	}
	if (value == "NPC") {
		return TileLayer::NPC;
	}
	throw std::runtime_error("Capa desconocida");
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
	throw std::runtime_error("Tipo de entidad inválido");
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

std::string cellOwnerToString(CellOwner owner)
{
	switch (owner) {
	case CellOwner::NPC:
		return "NPCCell";
	case CellOwner::Entity:
		return "EntityCell";
	}
	throw std::runtime_error("Tipo de dueño de la celda inválido");
}

CellOwner stringToCellOwner(const std::string &value)
{
	if (value == "NPCCell" || value == "NPC") {
		return CellOwner::NPC;
	}
	if (value == "EntityCell" || value == "CELL") {
		return CellOwner::Entity;
	}
	throw std::runtime_error("Tipo de dueño de la celda desconocido");
}

toml::table entityToToml(const MapEntity &entity)
{
	const Tile &tile = entity.tile;
	return toml::table{ { "x", entity.x },
			    { "y", entity.y },
			    { "asset_path", tile.assetPath.toStdString() },
			    { "asset_id", assetIdFromPath(tile.assetPath) },
			    { "layer", layerToString(tile.layer) },
			    { "sprite_x", tile.spriteX },
			    { "sprite_y", tile.spriteY },
			    { "sprite_width", tile.spriteWidth },
			    { "sprite_height", tile.spriteHeight },
			    { "type", entityTypeToString(entity.type) } };
}

std::vector<Cell> expandCells(const Tile &tile, int x, int y, int ownerId,
			      CellOwner owner, const SpriteSheet &sheet,
			      EntityType entityType = EntityType::Generic,
			      NPCName npcName = NPCName::NONE)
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
		cell.offsetX = definition.offsetX;
		cell.offsetY = definition.offsetY;
		cell.width = definition.width;
		cell.height = definition.height;
		cell.ownerId = ownerId;
		cell.owner = owner;
		cell.entityType = entityType;
		cell.npcName = npcName;
		cell.isMain = (i == 0);
		cell.properties = definition.properties;
		result.push_back(std::move(cell));
	}
	return result;
}

toml::table cellToToml(const Cell &cell)
{
	return toml::table{ { "x", cell.x },
			    { "y", cell.y },
			    { "offset_x", cell.offsetX },
			    { "offset_y", cell.offsetY },
			    { "width", cell.width },
			    { "height", cell.height },
			    { "owner", cellOwnerToString(cell.owner) },
			    { "owner_id", cell.ownerId },
			    { "entity_type",
			      entityTypeToString(cell.entityType) },
			    { "npc_name", npcNameToString(cell.npcName) },
			    { "is_main", cell.isMain },
			    { "walkable", cell.properties.walkable },
			    { "tillable", cell.properties.tillable },
			    { "plantable", cell.properties.plantable },
			    { "interactable", cell.properties.interactable },
			    { "spawn_zone", cell.properties.spawn_zone },
			    { "mineral_zone", cell.properties.mineral_zone } };
}

toml::table tileToToml(const Tile &tile, int x, int y)
{
	return toml::table{ { "x", x },
			    { "y", y },
			    { "asset_id", assetIdFromPath(tile.assetPath) },
			    { "layer", layerToString(tile.layer) },
			    { "sprite_x", tile.spriteX },
			    { "sprite_y", tile.spriteY },
			    { "sprite_width", tile.spriteWidth },
			    { "sprite_height", tile.spriteHeight },
			    { "walkable", tile.properties.walkable },
			    { "tillable", tile.properties.tillable },
			    { "plantable", tile.properties.plantable },
			    { "interactable", tile.properties.interactable },
			    { "spawn_zone", tile.properties.spawn_zone },
			    { "mineral_zone", tile.properties.mineral_zone } };
}
TileProperties propertiesFromToml(const toml::table &data)
{
	TileProperties properties{};
	auto walkable = data["walkable"].value<bool>();
	auto tillable = data["tillable"].value<bool>();
	auto plantable = data["plantable"].value<bool>();
	auto interactable = data["interactable"].value<bool>();
	auto spawnZone = data["spawn_zone"].value<bool>();
	auto mineralZone = data["mineral_zone"].value<bool>();
	if (!walkable || !tillable || !plantable || !interactable ||
	    !spawnZone || !mineralZone) {
		throw std::runtime_error("Propiedades del tile incompletas");
	}
	properties.walkable = *walkable;
	properties.tillable = *tillable;
	properties.plantable = *plantable;
	properties.interactable = *interactable;
	properties.spawn_zone = *spawnZone;
	properties.mineral_zone = *mineralZone;
	return properties;
}

Tile tileFromToml(const toml::table &data, const SpriteSheet &sheet)
{
	Tile tile{};
	auto x = data["sprite_x"].value<int>();
	auto y = data["sprite_y"].value<int>();
	auto width = data["sprite_width"].value<int>();
	auto height = data["sprite_height"].value<int>();
	auto layer = data["layer"].value<std::string>();
	if (!x || !y || !layer) {
		throw std::runtime_error(
			"Hay un tile incompleto en el archivo TOML");
	}
	tile.spriteX = *x;
	tile.spriteY = *y;
	tile.spriteWidth = width.value_or(16);
	tile.spriteHeight = height.value_or(16);
	if (tile.spriteWidth <= 0 || tile.spriteHeight <= 0) {
		throw std::runtime_error("Dimensiones de sprite inválidas");
	}
	auto assetId = data["asset_id"].value<int>();
	if (!assetId) {
		throw std::runtime_error("Falta el ID del asset");
	}
	tile.assetPath = assetPathFromId(*assetId);
	tile.layer = stringToLayer(*layer);
	const TileOption *option = sheet.findTile(tile);
	if (option != nullptr) {
		tile.properties = option->tile.properties;
	} else {
		tile.properties = propertiesFromToml(data);
	}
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
	int wallId = 0;
	for (const MapEntity &wall : mapWalls) {
		auto cells_wall = expandCells(
			wall.tile, wall.x, wall.y, wallId++, CellOwner::Entity,
			sheet, wall.type);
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
	int entityId = 0;
	for (const MapEntity &entity : mapEntities) {
		entities.push_back(entityToToml(entity));
		auto cells_entity = expandCells(entity.tile, entity.x, entity.y,
						entityId, CellOwner::Entity,
						sheet, entity.type);
		for (Cell &cell : cells_entity) {
			const Tile &ground = map.getTile(cell.x, cell.y);
			cell.properties.spawn_zone =
				ground.properties.spawn_zone;
			cell.properties.mineral_zone =
				ground.properties.mineral_zone;
			cells.push_back(cellToToml(cell));
		}
		entityId++;
	}
	const auto &mapNPCs = map.getNPCs();
	toml::array npcs;
	int npcId = 0;
	for (const NPC &npc : mapNPCs) {
		toml::table npcData = tileToToml(npc.tile, npc.x, npc.y);
		npcData.insert("name", npcNameToString(npc.name));
		npcs.push_back(std::move(npcData));
		const auto cells_npc = expandCells(npc.tile, npc.x, npc.y,
						   npcId, CellOwner::NPC, sheet,
						   EntityType::Generic,
						   npc.name);
		std::transform(cells_npc.begin(), cells_npc.end(),
			       std::back_inserter(cells), [](const Cell &cell) {
				       return cellToToml(cell);
			       });
		npcId++;
	}
	const auto &mapPortals = map.getPortals();
	toml::array portals;
	std::transform(
		mapPortals.begin(), mapPortals.end(),
		std::back_inserter(portals), [](const MapPortal &portal) {
			return toml::table{
				{ "x", portal.x },
				{ "y", portal.y },
				{ "destination_map",
				  mapTypeToString(portal.destinationMap) },
				{ "destination_level",
				  portal.destinationLevel },
				{ "destination_cabin",
				  portal.destinationCabin },
				{ "destination_x", portal.destinationX },
				{ "destination_y", portal.destinationY }
			};
		});
	const auto &zones = map.getSpawnZones();
	toml::array spawnZones;
	std::transform(
		zones.begin(), zones.end(), std::back_inserter(spawnZones),
		[](const SpawnZone &zone) {
			return toml::table{ { "type", spawnTypeToString(
							      zone.spawnType) },
					    { "x", zone.x },
					    { "y", zone.y },
					    { "width", zone.width },
					    { "height", zone.height } };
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
	auto width = data["width"].value<int>();
	auto height = data["height"].value<int>();
	if (!width || !height || *width != map.getWidth() ||
	    *height != map.getHeight()) {
		throw std::runtime_error(
			"Las dimensiones del mapa no coinciden");
	}
	map.clearPortals();
	map.clearSpawnZones();
	map.clearEntities();
	map.clearOverlays();
	map.clearWalls();
	map.clearCells();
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
		Tile tile = tileFromToml(*tileData, sheet);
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
		Tile tile = tileFromToml(*tileData, sheet);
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
			Tile tile = tileFromToml(*wallData, sheet);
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
		Tile tile = tileFromToml(*entityData, sheet);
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
			Tile tile = tileFromToml(*npcData, sheet);
			NPCName npcName = stringToNPCName(*name);
			map.addNPC(*x, *y, tile, npcName);
		}
	}
	auto cells = data["cells"].as_array();
	if (cells) {
		for (const auto &node : *cells) {
			auto cellData = node.as_table();
			if (!cellData) {
				throw std::runtime_error("Faltan celdas");
			}
			auto x = (*cellData)["x"].value<int>();
			auto y = (*cellData)["y"].value<int>();
			auto offsetX = (*cellData)["offset_x"].value<int>();
			auto offsetY = (*cellData)["offset_y"].value<int>();
			auto cellWidth = (*cellData)["width"].value<int>();
			auto cellHeight = (*cellData)["height"].value<int>();
			auto ownerId = (*cellData)["owner_id"].value<int>();
			auto ownerStr =
				(*cellData)["owner"].value<std::string>();
			auto entityType =
				(*cellData)["entity_type"].value<std::string>();
			auto npcNameStr =
				(*cellData)["npc_name"].value<std::string>();
			auto isMain = (*cellData)["is_main"].value<bool>();
			auto properties = propertiesFromToml(*cellData);
			// DESPUES COMPLETAR VALIDACIÓN
			// if (!x || !y || !offsetX || !offsetY ||
			//!cellWidth || !cellHeight || !ownerId ||
			//!ownerStr || !entityType || !npcNameStr ||
			//!isMain) {
			if (!x || !y || !entityType || !isMain) {
				throw std::runtime_error(
					"Datos de celda incompletos");
			}
			if (!offsetX || !offsetY || !cellWidth || !cellHeight ||
			    *offsetX < 0 || *offsetY < 0 || *cellWidth <= 0 ||
			    *cellHeight <= 0 || *cellWidth > TILE_SIZE ||
			    *cellHeight > TILE_SIZE) {
				throw std::runtime_error(
					"Dimensiones u offsets de entity_cell inválidos");
			}
			if (*offsetX < 0 || *offsetY < 0 || *cellWidth <= 0 ||
			    *cellHeight <= 0 || *cellWidth > TILE_SIZE ||
			    *cellHeight > TILE_SIZE) {
				throw std::runtime_error(
					"Dimensiones u offsets de celda inválidos");
			}
			if (*ownerId < 0) {
				throw std::runtime_error(
					"ID de propietario inválido");
			}
			CellOwner owner = stringToCellOwner(*ownerStr);
			EntityType type = stringToEntityType(*entityType);
			NPCName npcName = stringToNPCName(*npcNameStr);
			int ownerX;
			int ownerY;
			if (owner == CellOwner::Entity) {
				if (static_cast<std::size_t>(*ownerId) >=
				    map.getEntities().size()) {
					throw std::runtime_error(
						"ID de entidad inválido");
				}
				const MapEntity &entity =
					map.getEntities()[*ownerId];
				if (type != entity.type ||
				    npcName != NPCName::NONE) {
					throw std::runtime_error(
						"Los datos de la entidad no coinciden");
				}
				ownerX = entity.x;
				ownerY = entity.y;
			} else if (owner == CellOwner::NPC) {
				if (static_cast<std::size_t>(*ownerId) >=
				    map.getNPCs().size()) {
					throw std::runtime_error(
						"ID de NPC inválido");
				}
				const NPC &npc = map.getNPCs()[*ownerId];
				if (npcName != npc.name ||
				    type != EntityType::Generic) {
					throw std::runtime_error(
						"Los datos del NPC no coinciden");
				}
				ownerX = npc.x;
				ownerY = npc.y;
			} else {
				throw std::runtime_error(
					"Tipo de propietario desconocido");
			}
			const int expectedX = ownerX + *offsetX / TILE_SIZE;
			const int expectedY = ownerY + *offsetY / TILE_SIZE;
			if (*x != expectedX || *y != expectedY) {
				throw std::runtime_error(
					"Las coordenadas de la celda no coinciden con sus offsets");
			}
			Cell cell{};
			cell.x = *x;
			cell.y = *y;
			cell.offsetX = *offsetX;
			cell.offsetY = *offsetY;
			cell.width = *cellWidth;
			cell.height = *cellHeight;
			cell.owner = owner;
			cell.ownerId = *ownerId;
			cell.entityType = type;
			cell.isMain = *isMain;
			cell.properties = properties;
			map.addCell(cell);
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
		MapPortal portal{ *x,
				  *y,
				  stringToMapType(*destinationMap),
				  *destinationLevel,
				  *destinationCabin,
				  *destinationX,
				  *destinationY };
		map.addPortal(portal);
	}
	auto spawn_zones = data["spawn_zones"].as_array();
	if (spawn_zones) {
		for (const auto &node : *spawn_zones) {
			auto spawnZone = node.as_table();
			if (!spawnZone) {
				throw std::runtime_error(
					"Faltan zonas de spawneo");
			}
			auto x = (*spawnZone)["x"].value<int>();
			auto y = (*spawnZone)["y"].value<int>();
			auto spawnWidth = (*spawnZone)["width"].value<int>();
			auto spawnHeight = (*spawnZone)["height"].value<int>();
			auto type = (*spawnZone)["type"].value<std::string>();
			if (!x || !y || !type || !spawnWidth || !spawnHeight) {
				throw std::runtime_error(
					"Datos de NPC incompletos");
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
			map.addSpawnZone(zone, false);
		}
	}
}
}

void WorldSerializer::save(World &world, const SpriteSheet &sheet,
			   const std::string &path)
{
	world.generateHomeInteriors();
	world.generateCavernLevels();
	world.configurePortals();

	toml::table root;
	root.insert("world",
		    toml::table{ { "name", world.getName() },
				 { "max_players", world.getMaxPlayers() } });
	root.insert("farm", mapToToml(world.getFarm(), sheet));
	root.insert("town", mapToToml(world.getTown(), sheet));
	root.insert("home_interior",
		    mapToToml(world.getHomeInteriorTemplate(), sheet));
	root.insert("cavern_template",
		    mapToToml(world.getCavernTemplate(), sheet));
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
	file << root;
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
		throw std::runtime_error("TOML inválido");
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
	auto cavernTemplate = root["cavern_template"].as_table();
	auto homesInteriors = root["home_interiors"].as_array();
	auto levels = root["cavern_levels"].as_array();
	if (!farm || !home || !homesInteriors || !town || !cavernTemplate ||
	    !levels) {
		throw std::runtime_error("Faltan mapas obligatorios del mundo");
	}
	if (levels->size() != 10) {
		throw std::runtime_error(
			"El mundo debe tener diez niveles de caverna");
	}
	loadMap(*farm, world.getFarm(), sheet);
	loadMap(*town, world.getTown(), sheet);
	loadMap(*home, world.getHomeInteriorTemplate(), sheet);
	loadMap(*cavernTemplate, world.getCavernTemplate(), sheet);
	world.generateHomeInteriors();
	if (homesInteriors->size() !=
	    static_cast<std::size_t>(world.getHomeInteriorCount())) {
		throw std::runtime_error(
			"La cantidad de interiores no coincide con las cabañas");
	}
	for (std::size_t i = 0; i < homesInteriors->size(); ++i) {
		auto interior = (*homesInteriors)[i].as_table();
		if (!interior) {
			throw std::runtime_error("Nivel de caverna inválido");
		}
		auto number = (*interior)["number"].value<int>();
		if (!number || *number != static_cast<int>(i)) {
			throw std::runtime_error(
				"Numeración de interiores inválida");
		}
		loadMap(*interior, world.getHomeInterior(static_cast<int>(i)),
			sheet);
	}
	world.generateCavernLevels();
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
	world.configurePortals();
	return world;
}
