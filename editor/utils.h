#ifndef EDITOR_UTILS_H
#define EDITOR_UTILS_H
#include "common/tile_properties.h"

#include <QString>

enum class MapType { Farm, HomeInterior, Town, Cavern };

enum class EntityType { Generic, Cabin, Bed, CommunityCenter };

enum class NPCName { NONE, Marnie, Clint, Pierre, Robin };

enum class TileLayer { Ground, Overlay, Wall, Entity, NPC };

enum class CollisionType { NONE, CELL, BASE, TOP, FULL };

enum class SpawnType { MINERALS, MONSTERS };

enum class CellOwner { Entity, NPC };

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
	int spriteWidth = 16;
	int spriteHeight = 16;
	TileProperties properties;
	Collision collision;
};

/*
* Representa la celda de una entidad
*/
struct Cell {
	int x;
	int y;
	int ownerId = -1;
	CellOwner owner = CellOwner::Entity;
	int offsetX = 0;
	int offsetY = 0;
	int width = 16;
	int height = 16;
	EntityType entityType = EntityType::Generic;
	NPCName npcName = NPCName::NONE;
	bool isMain = false;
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
