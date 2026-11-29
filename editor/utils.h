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
* - collType: es el tipo de colisión
* - isSolid: indica si hay colisión o no
* - footprintW: es el ancho de la colisión
* - footprintH: es la altura de la colisión
* - (offsetX, offsetY) son las coordenadas donde empieza la colisión
*/
struct Collision {
	CollisionType collType = CollisionType::NONE;
	bool isSolid = false;
	int footprintW = 1;
	int footprintH = 1;
	int offsetX = 0;
	int offsetY = 0;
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
	QString assetPath;
	int spriteX = 0;
	int spriteY = 0;
	int spriteWidth = TILE_SIZE;
	int spriteHeight = TILE_SIZE;
	TileProperties properties;
	Collision collision;
};

/*
* Representa a una estructura auxiliar que ayudará a determinar
* la celda de una entidad (Cell), su posición y sus propiedades
*/
struct TileCell {
	int offsetX = 0;
	int offsetY = 0;
	int width = TILE_SIZE;
	int height = TILE_SIZE;
	TileProperties properties{};
};

/*
* Representa a una opción dentro del catalogo a seleccionar
*/
struct TileOption {
	QString name;
	MapType mapType;
	Tile tile;
	TileCategory category;
	EntityType entityType = EntityType::Generic;
	NPCName npc = NPCName::NONE;
	PortalType portalType = PortalType::NONE;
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
	MapType destinationMap;
	int destinationLevel = -1;
	int destinationCabin = -1;
	int destinationX;
	int destinationY;
	PortalType type = PortalType::NONE;
};

/*
* Define la zona de spawneo del spawnType
*/
struct SpawnZone {
	SpawnType spawnType;
	int x;
	int y;
	int width;
	int height;
};

#endif // EDITOR_UTILS_H
