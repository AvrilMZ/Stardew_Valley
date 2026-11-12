#include "world.h"
#include <string>
#include <vector>
#include <utility>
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

void World::swap(World &other) noexcept
{
	using std::swap;
	swap(name, other.name);
	swap(farm, other.farm);
	swap(town, other.town);
	swap(homeInterior, other.homeInterior);
	swap(homeInteriors, other.homeInteriors);
	swap(cavernLevels, other.cavernLevels);
}

void World::configureFarmTownPortals()
{
	int height = farm.getHeight();
	int x_right_limit = farm.getWidth() - 1;
	int start = (height) / 3;
	int end = (2 * height) / 3;
	for (int y = start; y < end; y++) {
		farm.addPortal(
			{ x_right_limit, y, MapType::Town, -1, -1, 1, y });
	}
	for (int y = start; y < end; y++) {
		town.addPortal(
			{ 0, y, MapType::Farm, -1, -1, x_right_limit - 1, y });
	}
}

void World::configureCabinPortals()
{
	const auto &entities = farm.getEntities();
	int cabinIndex = 0;
	for (const MapEntity &entity : entities) {
		if (entity.type != EntityType::Cabin) {
			continue;
		}
		const int cabinWidth = (entity.tile.spriteWidth + 15) / 16;
		const int cabinHeight = (entity.tile.spriteHeight + 15) / 16;
		int doorX = entity.x + cabinWidth / 2;
		int doorY = entity.y + cabinHeight - 1;
		Map &interior = homeInteriors[cabinIndex];
		farm.addPortal({ doorX, doorY, MapType::HomeInterior, -1,
				 cabinIndex, interior.getWidth() / 2,
				 interior.getHeight() - 2 });
		interior.addPortal({ interior.getWidth() / 2,
				     interior.getHeight() - 1, MapType::Farm,
				     -1, -1, doorX, doorY + 1 });
		cabinIndex++;
	}
}

void World::configureFarmCavernPortals()
{
	int width = farm.getWidth();
	int start = (width) / 3;
	int end = (2 * width) / 3;
	int y_down_limit = farm.getHeight() - 1;
	for (int x = start; x < end; x++) {
		farm.addPortal(
			{ x, y_down_limit, MapType::Cavern, 1, -1, x, 1 });
	}
	for (int x = start; x < end; x++) {
		cavernLevels[0].addPortal(
			{ x, 0, MapType::Farm, -1, -1, x, y_down_limit - 1 });
	}
	for (int x = start; x < end; x++) {
		cavernLevels[getCountCavernLevels() - 1].addPortal(
			{ x, 0, MapType::Farm, -1, -1, x, y_down_limit - 1 });
	}
}

void World::configureCavernsLevelsPortals()
{
	int middleX = MAP_WIDTH / 2;
	for (int i = 0; i < 9; i++) {
		Map &current = cavernLevels[i];
		Map &next = cavernLevels[i + 1];
		current.addPortal({ middleX, current.getHeight() - 1,
				    MapType::Cavern, i + 2, -1, middleX, 1 });
		next.addPortal({ middleX, 0, MapType::Cavern, i + 1, -1,
				 middleX, current.getHeight() - 2 });
	}
}

void World::configurePortals()
{
	farm.clearPortals();
	town.clearPortals();
	for (Map &interior : homeInteriors) {
		interior.clearPortals();
	}
	for (Map &level : cavernLevels) {
		level.clearPortals();
	}
	configureCabinPortals();
	configureFarmTownPortals();
	configureFarmCavernPortals();
	configureCavernsLevelsPortals();
}

void World::generateHomeInteriors()
{
	int cabinCount = farm.getCabinCount();
	while (static_cast<int>(homeInteriors.size()) < cabinCount) {
		homeInteriors.push_back(homeInterior);
	}
	while (static_cast<int>(homeInteriors.size()) > cabinCount) {
		homeInteriors.pop_back();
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

Map &World::getHomeInteriorTemplate()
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

int World::getCountCavernLevels() const
{
	return static_cast<int>(cavernLevels.size());
}

int World::getMaxPlayers() const
{
	return farm.getCabinCount();
}

Map &World::getHomeInterior(int cabinIndex)
{
	if (cabinIndex < 0 ||
	    cabinIndex >= static_cast<int>(homeInteriors.size())) {
		throw std::out_of_range("No existe ese interior de cabaña");
	}
	return homeInteriors[cabinIndex];
}
int World::getHomeInteriorCount() const
{
	return static_cast<int>(homeInteriors.size());
}

bool World::hasAllNPCs() const
{
	return town.isNPCInMap(NPCName::Marnie) &&
	       town.isNPCInMap(NPCName::Clint) &&
	       town.isNPCInMap(NPCName::Pierre) &&
	       town.isNPCInMap(NPCName::Robin);
}
