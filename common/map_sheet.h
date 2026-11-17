#ifndef __MAP_SHEET_H__
#define __MAP_SHEET_H__

#include <cstdint>

enum class MapSheet : uint8_t {
	NONE,
	TILESETS,
	WALLS_AND_FLOORS,
	FENCE,
	FURNITURE,
	TREES,
	CABINS,
	TOWN_BUILDINGS,
	NPC_CLINT,
	NPC_MARNIE,
	NPC_PIERRE,
	NPC_ROBIN,
	GRASS,
<<<<<<< HEAD
	DUNGEON
=======
	DUNGEON,
	LAST = DUNGEON,
>>>>>>> origin/dev
};

#endif // __MAP_SHEET_H__
