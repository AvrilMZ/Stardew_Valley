//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_TILE_PROPERTIES_H
#define STARDEW_VALLEY_TILE_PROPERTIES_H

namespace domain::world
{
struct TileProperties {
	bool walkable : 1;
	bool tillable : 1;
	bool plantable : 1;
	bool water : 1; // para conseguir agua para la regadera
	bool interactable : 1; // cofre, cama, etc
};
} // namespace domain::world

#endif //STARDEW_VALLEY_TILE_PROPERTIES_H
