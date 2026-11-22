#include "world.h"
#include <string>
#include <vector>
#include <utility>
#include <stdexcept>
#include <optional>
#include <algorithm>
#include <iterator>

World::World(const std::string &name)
	: name(name)
	, farm(MAP_WIDTH, MAP_HEIGHT, MapType::Farm)
	, town(MAP_WIDTH, MAP_HEIGHT, MapType::Town)
	, homeInterior(HOME_INTERIOR_WIDTH, HOME_INTERIOR_HEIGHT,
		       MapType::HomeInterior)
{
	generateCavernLevels();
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
namespace
{
std::optional<std::pair<int, int> > bottomMiddle(const Map &map)
{
	for (int y = map.getHeight() - 1; y >= 0; --y) {
		int first = -1;
		int last = -1;
		for (int x = 0; x < map.getWidth(); ++x) {
			if (!map.getTile(x, y).assetPath.isEmpty()) {
				if (first == -1)
					first = x;
				last = x;
			}
		}
		if (first != -1) {
			return std::pair{ (first + last) / 2, y };
		}
	}
	return std::nullopt;
}

std::optional<std::pair<int, int> > walkableNeighbor(const Map &map, int x,
						     int y)
{
	const int dx[] = { 1, -1, 0, 0 };
	const int dy[] = { 0, 0, 1, -1 };
	for (int i = 0; i < 4; ++i) {
		const int nx = x + dx[i];
		const int ny = y + dy[i];
		if (nx < 0 || nx >= map.getWidth() || ny < 0 ||
		    ny >= map.getHeight()) {
			continue;
		}
		if (map.isSpawnable(nx, ny)) {
			return std::make_pair(nx, ny);
		}
	}
	return std::nullopt;
}
} // namespace

void World::validateCavernMarkers() const
{
	const int count = getCountCavernLevels();
	for (int i = 0; i < count; ++i) {
		auto portals = getCavernPortals(i);
		if (i < count - 1 && !portals.first) {
			throw std::runtime_error("El nivel " +
						 std::to_string(i + 1) +
						 " no tiene escotilla");
		}
		if (i > 0 && !portals.second) {
			throw std::runtime_error("El nivel " +
						 std::to_string(i + 1) +
						 " no tiene escalera");
		}
	}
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
		const int cabinWidth =
			(entity.tile.spriteWidth + TILE_SIZE - 1) / TILE_SIZE;
		const int cabinHeight =
			(entity.tile.spriteHeight + TILE_SIZE - 1) / TILE_SIZE;
		int doorX = entity.x + cabinWidth / 2;
		int doorY = entity.y + cabinHeight;
		if (doorY >= farm.getHeight()) {
			throw std::runtime_error(
				"La puerta de la cabaña queda fuera del mapa");
		}
		Map &interior = getHomeInterior(cabinIndex);
		auto door = bottomMiddle(interior);
		if (!door) {
			throw std::runtime_error(
				"El interior de la cabaña no tiene pisos pintados");
		}
		const int innerX = door->first;
		const int innerY = door->second;
		farm.addPortal({ doorX, doorY, MapType::HomeInterior, -1,
				 cabinIndex, innerX, std::max(innerY - 1, 0),
				 PortalType::FARM });
		interior.addPortal({ innerX, innerY, MapType::Farm, -1, -1,
				     doorX, doorY, PortalType::FARM });
		cabinIndex++;
	}
}

void World::configureFarmCavernPortals()
{
	int middleY = (farm.getHeight() - 1) / 2;
	for (Map &level : cavernLevels) {
		std::vector<MapPortal> doors;
		std::copy_if(level.getPortals().begin(),
			     level.getPortals().end(),
			     std::back_inserter(doors), [](const auto &p) {
				     return p.type == PortalType::FARM;
			     });
		for (MapPortal door : doors) {
			door.destinationMap = MapType::Farm;
			door.destinationLevel = -1;
			door.destinationCabin = -1;
			door.destinationX = 1;
			door.destinationY = middleY;
			level.addPortal(door);
		}
	}
	const Map &first = cavernLevels[0];
	for (const MapPortal &p : first.getPortals()) {
		if (p.type != PortalType::FARM) {
			continue;
		}
		auto spawn = walkableNeighbor(first, p.x, p.y);
		if (spawn) {
			farm.addPortal({ 0, middleY, MapType::Cavern, 1, -1,
					 spawn->first, spawn->second });
			return;
		}
	}
	throw std::runtime_error(
		"El nivel 1 no tiene una puerta con un tile caminable al lado");
}

std::pair<std::optional<MapPortal>, std::optional<MapPortal> >
World::getCavernPortals(int level) const
{
	std::optional<MapPortal> hatch, stairs;
	for (const MapPortal &portal : cavernLevels[level].getPortals()) {
		if (portal.type == PortalType::NEXT_LEVEL) {
			hatch = portal;
		}
		if (portal.type == PortalType::PREVIOUS_LEVEL) {
			stairs = portal;
		}
	}
	return { hatch, stairs };
}

void World::configureCavernsLevelsPortals()
{
	for (int i = 0; i < getCountCavernLevels() - 1; ++i) {
		Map &current = cavernLevels[i];
		Map &next = cavernLevels[i + 1];
		auto currentHatch = getCavernPortals(i).first;
		auto nextStairs = getCavernPortals(i + 1).second;
		if (!currentHatch || !nextStairs) {
			throw std::runtime_error(
				"Nivel " + std::to_string(i) +
				" sin escotilla o el siguiente sin escalera");
		}
		auto downSpawn =
			walkableNeighbor(next, nextStairs->x, nextStairs->y);
		auto upSpawn = walkableNeighbor(current, currentHatch->x,
						currentHatch->y);
		if (!downSpawn || !upSpawn) {
			continue;
		}
		current.addPortal({ currentHatch->x, currentHatch->y,
				    MapType::Cavern, i + 2, -1,
				    downSpawn->first, downSpawn->second,
				    currentHatch->type });
		next.addPortal({ nextStairs->x, nextStairs->y, MapType::Cavern,
				 i + 1, -1, upSpawn->first, upSpawn->second,
				 nextStairs->type });
	}
}

void World::configureCavernSpawnZones(int level)
{
	Map &cavern = cavernLevels[level - 1];
	cavern.clearSpawnZones();
	int spawnWidth = (cavern.getWidth() / 4);
	int spawnHeight = (cavern.getHeight() / 3) - 2;
	int marginY = (cavern.getHeight() / 3);
	int monsterX = (cavern.getWidth() / 4);
	cavern.addSpawnZone({ SpawnType::MONSTERS, monsterX, marginY,
			      spawnWidth, spawnHeight });
	int mineralX = (cavern.getWidth() / 2);
	cavern.addSpawnZone({ SpawnType::MINERALS, mineralX, marginY,
			      spawnWidth, spawnHeight });
}

void World::configureSpawnFlags()
{
	for (Map &level : cavernLevels) {
		level.applySpawnZones();
	}
}

void World::generateHomeInteriors()
{
	int cabinCount = farm.getCabinCount();
	homeInteriors.resize(cabinCount, homeInterior);
	std::fill(homeInteriors.begin(), homeInteriors.end(), homeInterior);
}

void World::generateCavernLevels()
{
	while (cavernLevels.size() < 10) {
		int level = static_cast<int>(cavernLevels.size()) + 1;
		cavernLevels.emplace_back(MAP_WIDTH, MAP_HEIGHT,
					  MapType::Cavern);
		configureCavernSpawnZones(level);
	}
}

void World::configurePortals()
{
	validateCavernMarkers();
	generateHomeInteriors();
	farm.clearPortals();
	town.clearPortals();
	for (Map &interior : homeInteriors) {
		interior.clearPortals();
	}
	for (Map &level : cavernLevels) {
		std::vector<MapPortal> keep;
		std::copy_if(level.getPortals().begin(),
			     level.getPortals().end(), std::back_inserter(keep),
			     [](const MapPortal &p) {
				     return p.type != PortalType::NONE;
			     });
		level.clearPortals();
		for (const MapPortal &p : keep) {
			level.addPortal(p);
		}
	}
	configureCabinPortals();
	configureFarmTownPortals();
	configureFarmCavernPortals();
	configureCavernsLevelsPortals();
	configureSpawnFlags();
}

void World::setName(const std::string &newName)
{
	name = newName;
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

bool World::validate(std::string &error) const
{
	if (!hasAllNPCs()) {
		error = "Faltan NPCs en el pueblo (Marnie, Clint, Pierre y Robin).";
		return false;
	}
	if (farm.getCabinCount() < 1) {
		error = "La granja necesita al menos una cabaña.";
		return false;
	}
	if (!bottomMiddle(homeInterior)) {
		error = "El interior de la cabaña no tiene pisos pintados.";
		return false;
	}
	for (const MapEntity &entity : farm.getEntities()) {
		if (entity.type != EntityType::Cabin) {
			continue;
		}
		const int cabinHeight =
			(entity.tile.spriteHeight + TILE_SIZE - 1) / TILE_SIZE;
		if (entity.y + cabinHeight >= farm.getHeight()) {
			error = "Hay una cabaña muy pegada al borde inferior de la granja";
			return false;
		}
	}
	const int count = getCountCavernLevels();
	for (int i = 0; i < count; ++i) {
		const Map &level = cavernLevels[i];
		const std::string levelName = "nivel " + std::to_string(i + 1);
		int hatches = 0;
		int stairs = 0;
		int doors = 0;
		for (const MapPortal &p : level.getPortals()) {
			if (p.type == PortalType::NEXT_LEVEL) {
				hatches++;
			}
			if (p.type == PortalType::PREVIOUS_LEVEL) {
				stairs++;
			}
			if (p.type == PortalType::FARM) {
				doors++;
			}
		}
		const int expectedHatches = (i < count - 1) ? 1 : 0;
		const int expectedStairs = (i > 0) ? 1 : 0;
		if (hatches != expectedHatches) {
			error = "El " + levelName + " debe tener " +
				std::to_string(expectedHatches) +
				" escotilla(s) y tiene " +
				std::to_string(hatches) + ".";
			return false;
		}
		if (stairs != expectedStairs) {
			error = "El " + levelName + " debe tener " +
				std::to_string(expectedStairs) +
				" escalera(s) y tiene " +
				std::to_string(stairs) + ".";
			return false;
		}
		bool hasMinerals = false;
		bool hasMonsters = false;
		for (const SpawnZone &zone : level.getSpawnZones()) {
			hasMinerals |= (zone.spawnType == SpawnType::MINERALS);
			hasMonsters |= (zone.spawnType == SpawnType::MONSTERS);
		}
		if (!hasMinerals || !hasMonsters) {
			error = "El " + levelName +
				" necesita al menos una zona de minerales y una de monstruos.";
			return false;
		}
		if (doors < 1) {
			error = "El " + levelName +
				" necesita al menos una puerta de salida a la granja.";
			return false;
		}
		constexpr int MIN_SPAWN_TILES = 5;
		if (level.countSpawnableTiles(SpawnType::MINERALS) <
		    MIN_SPAWN_TILES) {
			error = "En el " + levelName +
				" la zona de minerales casi no tiene piso caminable libre.";
			return false;
		}
		if (level.countSpawnableTiles(SpawnType::MONSTERS) <
		    MIN_SPAWN_TILES) {
			error = "En el " + levelName +
				" la zona de monstruos casi no tiene piso caminable libre.";
			return false;
		}
	}
	return true;
}
