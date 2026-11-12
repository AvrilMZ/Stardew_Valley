#ifndef __MAP_SHEET_PARSER_H__
#define __MAP_SHEET_PARSER_H__

#include <map>
#include <string>

#include "common/map_sheet.h"

// TODO: borrar cuando el server mande MapSheet en vez de rutas del editor.
inline MapSheet sheet_from_server_path(const std::string &path)
{
	static const std::map<std::string, MapSheet> FILE_TO_SHEET = {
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
	};

	std::string file = path.substr(path.find_last_of('/') + 1);
	return FILE_TO_SHEET.at(file);
}

#endif // __MAP_SHEET_PARSER_H__
