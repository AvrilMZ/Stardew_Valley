#ifndef EDITOR_UTILS_H
#define EDITOR_UTILS_H

#include "common/tile_properties.h"
#include <vector>
#include <QString>

#define TILE_SIZE 16
#define DOUBLE_SIZE 32
#define TRIPLE_SIZE 48
#define MAP_WIDTH 35
#define MAP_HEIGHT 30
#define HOME_INTERIOR_WIDTH 25
#define HOME_INTERIOR_HEIGHT 20
#define MIN_MAP_SIZE 15
#define MAX_MAP_SIZE 100

enum class MapType { Farm, HomeInterior, Town, Cavern };

enum class EntityType {
	Generic,
	Cabin,
	Bed,
	CommunityCenter,
	DungeonChest,
	PierreShop,
	ClintShop,
	Cowshed,
	Henhouse
};

enum class NPCName { NONE, Marnie, Clint, Pierre, Robin };

enum class TileLayer { Ground, Overlay, Wall, Entity, NPC };

enum class TileCategory {
	Ground,
	Object,
	Structure,
	NPC,
	FloorAndWall,
	EntranceAndExit
};

enum class CollisionType { NONE, CELL, BASE, TOP, FULL };

enum class SpawnType { MINERALS, MONSTERS };

enum class PortalType {
	NONE,
	PREVIOUS_LEVEL,
	NEXT_LEVEL,
	FARM,
};

/*
 * Representa a la colisión de cada celda, donde se tienen los atributos:
 * - coll_type: es el tipo de colisión
 * - is_solid: indica si hay colisión o no
 * - footprint_w: es el ancho de la colisión
 * - footprint_h: es la altura de la colisión
 * - (offset_x, offset_y) son las coordenadas donde empieza la colisión
 */
struct Collision {
	CollisionType coll_type = CollisionType::NONE;
	bool is_solid = false;
	int footprint_w = 1;
	int footprint_h = 1;
	int offset_x = 0;
	int offset_y = 0;
};

/*
 * Representa a una celda dentro del mapa con hasta cinco capas:
 * 1) El piso
 * 2) La capa superior del piso
 * 3) Las paredes
 * 4) Las entidades
 * 5) Los NPCs
 */
struct Tile {
	TileLayer layer = TileLayer::Ground;
	QString asset_path;
	int sprite_x = 0;
	int sprite_y = 0;
	int sprite_width = TILE_SIZE;
	int sprite_height = TILE_SIZE;
	TileProperties properties;
	Collision collision;
};

/*
 * Representa a una estructura auxiliar que ayudará a determinar
 * la celda de una entidad (Cell), su posición y sus propiedades
 */
struct TileCell {
	int offset_x = 0;
	int offset_y = 0;
	int width = TILE_SIZE;
	int height = TILE_SIZE;
	TileProperties properties{};
};

/*
 * Representa a una opción dentro del catalogo a seleccionar
 */
struct TileOption {
	QString name;
	MapType map_type;
	Tile tile;
	TileCategory category;
	EntityType entity_type = EntityType::Generic;
	NPCName npc = NPCName::NONE;
	PortalType portal_type = PortalType::NONE;
	std::vector<TileCell> cells;
};

/*
 * Definimos a una región del sprite
 */
struct SpriteRegion {
	int x = 0;
	int y = 0;
	int width = TILE_SIZE;
	int height = TILE_SIZE;
};

/*
 * Representa la celda de una entidad
 */
struct Cell {
	int x;
	int y;
	TileProperties properties;
};

/*
 * Almacenamos las estructuras u objetos grandes
 */
struct MapEntity {
	Tile tile;
	int x;
	int y;
	EntityType type = EntityType::Generic;
};

/*
 * Almacenamos los NPCs
 */
struct NPC {
	Tile tile;
	int x;
	int y;
	NPCName name;
};

/*
 * Define un portal que va de un mapa a otro
 */
struct MapPortal {
	int x;
	int y;
	MapType destination_map;
	int destination_level = -1;
	int destination_cabin = -1;
	int destination_x;
	int destination_y;
	PortalType type = PortalType::NONE;
};

/*
 * Define la zona de spawneo del spawn_type
 */
struct SpawnZone {
	SpawnType spawn_type;
	int x;
	int y;
	int width;
	int height;
};

#endif // EDITOR_UTILS_H
