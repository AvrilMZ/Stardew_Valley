#include "world_serializer.h"
#include <toml++/toml.hpp>
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace
{
std::string groundToString(GroundType value)
{
	switch (value) {
	case GroundType::Ground:
		return "Ground";
	case GroundType::Grass:
		return "Grass";
	case GroundType::Road:
		return "Road";
	case GroundType::Water:
		return "Water";
	}

	throw std::runtime_error("GroundType inválido");
}

GroundType stringToGround(const std::string &value)
{
	if (value == "Ground") {
		return GroundType::Ground;
	}
	if (value == "Grass") {
		return GroundType::Grass;
	}
	if (value == "Road") {
		return GroundType::Road;
	}
	if (value == "Water") {
		return GroundType::Water;
	}
	throw std::runtime_error("Tipo de suelo desconocido");
}

std::string tilesetToString(TilesetType value)
{
	switch (value) {
	case TilesetType::FarmGround:
		return "FarmGround";
	case TilesetType::FarmEnvironment:
		return "FarmEnvironment";
	case TilesetType::Cabins:
		return "Cabins";
	case TilesetType::Interior:
		return "Interior";
	case TilesetType::Town:
		return "Town";
	case TilesetType::Cavern:
		return "Cavern";
	}
	throw std::runtime_error("TilesetType inválido");
}

TilesetType stringToTileset(const std::string &value)
{
	if (value == "FarmGround") {
		return TilesetType::FarmGround;
	}
	if (value == "FarmEnvironment") {
		return TilesetType::FarmEnvironment;
	}
	if (value == "Cabins") {
		return TilesetType::Cabins;
	}
	if (value == "Interior") {
		return TilesetType::Interior;
	}
	if (value == "Town") {
		return TilesetType::Town;
	}
	if (value == "Cavern") {
		return TilesetType::Cavern;
	}
	throw std::runtime_error("Tileset desconocido");
}

std::string layerToString(TileLayer value)
{
	switch (value) {
	case TileLayer::Ground:
		return "Ground";
	case TileLayer::Overlay:
		return "Overlay";
	case TileLayer::Entity:
		return "Entity";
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
	if (value == "Entity") {
		return TileLayer::Entity;
	}
	throw std::runtime_error("Capa desconocida");
}

toml::table tileToToml(const Tile &tile, int x, int y)
{
	return toml::table{ { "x", x },
			    { "y", y },
			    { "ground", groundToString(tile.ground) },
			    { "tileset", tilesetToString(tile.tileset) },
			    { "layer", layerToString(tile.layer) },
			    { "sprite_x", tile.spriteX },
			    { "sprite_y", tile.spriteY },
				{ "sprite_width", tile.spriteWidth },
        		{ "sprite_height", tile.spriteHeight }};
}

Tile tileFromToml(const toml::table &data)
{
	Tile tile{};
	auto x = data["sprite_x"].value<int>();
	auto y = data["sprite_y"].value<int>();
    auto width = data["sprite_width"].value<int>();
    auto height = data["sprite_height"].value<int>();
	auto ground = data["ground"].value<std::string>();
	auto tileset = data["tileset"].value<std::string>();
	auto layer = data["layer"].value<std::string>();
	if (!x || !y || !ground || !tileset || !layer) {
		throw std::runtime_error(
			"Hay un tile incompleto en el archivo TOML");
	}
	tile.spriteX = *x;
	tile.spriteY = *y;
    tile.spriteWidth = width.value_or(16);
    tile.spriteHeight = height.value_or(16);
	if (tile.spriteWidth <= 0 || tile.spriteHeight <= 0 || tile.spriteWidth % 16 != 0 || tile.spriteHeight % 16 != 0) {
        throw std::runtime_error("Dimensiones de sprite inválidas");
    }
	tile.ground = stringToGround(*ground);
	tile.tileset = stringToTileset(*tileset);
	tile.layer = stringToLayer(*layer);
	return tile;
}

toml::table mapToToml(const Map &map)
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
	toml::array entities;
	for (const MapEntity &entity : map.getEntities()) {
		entities.push_back(
			tileToToml(entity.tile, entity.x, entity.y)
		);
	}
	return toml::table{ { "width", map.getWidth() },
			    { "height", map.getHeight() },
			    { "tiles", std::move(tiles) },
			    { "overlays", std::move(overlays) }, 
				{ "entities", std::move(entities)} };
}

void loadMap(const toml::table &data, Map &map)
{
	auto width = data["width"].value<int>();
	auto height = data["height"].value<int>();
	if (!width || !height || *width != map.getWidth() ||
	    *height != map.getHeight()) {
		throw std::runtime_error(
			"Las dimensiones del mapa no coinciden");
	}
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
		Tile tile = tileFromToml(*tileData);
		if (tile.layer == TileLayer::Overlay) {
			throw std::runtime_error(
				"Un tile base no puede ser un overlay");
		}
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
		Tile tile = tileFromToml(*tileData);
		tile.layer = TileLayer::Overlay;
		map.setOverlay(*x, *y, tile);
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
			throw std::runtime_error("Coordenadas de entidad inválidas");
		}
		Tile tile = tileFromToml(*entityData);
		if (tile.layer != TileLayer::Entity) {
			throw std::runtime_error("Una entidad debe tener la capa Entity");
		}
		map.addEntity(*x, *y, tile);
	}
}
}

void WorldSerializer::save(World &world, const std::string &path)
{
	toml::table root;
	root.insert("world", toml::table{ { "name", world.getName() },
					  { "version", 1 } });
	root.insert("farm", mapToToml(world.getFarm()));
	root.insert("town", mapToToml(world.getTown()));
	root.insert("home_interior", mapToToml(world.getHomeInterior()));
	toml::array levels;
	for (int i = 1; i <= world.getCountCavernLevels(); ++i) {
		toml::table level = mapToToml(world.getCavernLevel(i));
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

World WorldSerializer::load(const std::string &path)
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
	auto version = (*worldData)["version"].value<int>();
	if (!name || name->empty() || !version || *version != 1) {
		throw std::runtime_error("Nombre o versión de mundo inválidos");
	}
	World world(*name);
	auto farm = root["farm"].as_table();
	auto town = root["town"].as_table();
	auto home = root["home_interior"].as_table();
	auto levels = root["cavern_levels"].as_array();
	if (!farm || !town || !home || !levels) {
		throw std::runtime_error("Faltan mapas obligatorios del mundo");
	}
	if (levels->size() != 10) {
		throw std::runtime_error(
			"El mundo debe tener diez niveles de caverna");
	}
	loadMap(*farm, world.getFarm());
	loadMap(*town, world.getTown());
	loadMap(*home, world.getHomeInterior());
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
		loadMap(*level, world.getCavernLevel(static_cast<int>(i + 1)));
	}
	return world;
}
