#include "map_provider.h"

MapProvider::MapProvider(World &world)
	: world(world)
{
}

void MapProvider::set_zone(const MapType new_zone)
{
	zone = new_zone;
}

void MapProvider::set_cavern_level(const int level)
{
	cavern_level = level;
}

MapType MapProvider::get_zone() const
{
	return zone;
}

Map &MapProvider::current()
{
	switch (zone) {
	case MapType::Farm:
		return world.get_farm();
	case MapType::HomeInterior:
		return world.get_home_interior_template();
	case MapType::Town:
		return world.get_town();
	case MapType::Cavern:
		return world.get_cavern_level(cavern_level);
	}
	return world.get_farm();
}
