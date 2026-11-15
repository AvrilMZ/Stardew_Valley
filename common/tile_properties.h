//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_TILE_PROPERTIES_H
#define STARDEW_VALLEY_TILE_PROPERTIES_H

struct TileProperties {
	bool walkable = false;
	bool tillable = false;
	bool plantable = false;
	bool interactable = false; // cofre, cama, etc
};

#endif //STARDEW_VALLEY_TILE_PROPERTIES_H
