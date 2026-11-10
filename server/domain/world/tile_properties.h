//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_TILE_PROPERTIES_H
#define STARDEW_VALLEY_TILE_PROPERTIES_H

namespace domain::world
{
struct TileProperties {
	bool walkable = false;
	bool tillable = false;
	bool plantable = false;
	bool water = false; // para conseguir agua para la regadera
	bool interactable = false; // cofre, cama, etc
};
} // namespace domain::world

#endif //STARDEW_VALLEY_TILE_PROPERTIES_H
