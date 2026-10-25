#include "world.h"
#include <string>
#include <vector>
#include <stdexcept>

World::World(const std::string &name)
	: name(name)
	, farm(MAP_WIDTH, MAP_HEIGHT, MapType::Farm)
	, town(MAP_WIDTH, MAP_HEIGHT, MapType::Town)
	, homeInterior(HOME_INTERIOR_WIDTH, HOME_INTERIOR_HEIGTH,
		       MapType::HomeInterior)
{
	for (int i = 0; i < 10; ++i) {
		cavernLevels.emplace_back(MAP_WIDTH, MAP_HEIGHT,
					  MapType::Cavern);
	}
}

const std::string &World::getName() const
{
	return name;
}

Map &World::getFarm()
{
	return farm;
}

Map &World::getTown()
{
	return town;
}

Map &World::getHomeInterior()
{
	return homeInterior;
}

Map &World::getCavernLevel(int level)
{
	if (level < 1 || level > 10) {
		throw std::out_of_range("No existe ese nivel de caverna");
	}
	return cavernLevels[level - 1];
}
