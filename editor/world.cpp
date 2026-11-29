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
/*
* Busca el tile vecino que sea caminable
*/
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

/*
* Guarda los portales de tipo granja
*/
void keepFarmMarkers(Map &map)
{
	std::vector<MapPortal> keep;
	std::copy_if(map.getPortals().begin(), map.getPortals().end(),
		     std::back_inserter(keep), [](const MapPortal &p) {
			     return p.type == PortalType::FARM;
		     });
	map.clearPortals();
	for (const MapPortal &p : keep) {
		map.addPortal(p);
	}
}

/*
* Cuenta el tipo de entidad de un mapa
*/
int countEntities(const Map &map, EntityType type)
{
	const auto &entities = map.getEntities();
	return static_cast<int>(std::count_if(entities.begin(), entities.end(),
					      [type](const MapEntity &e) {
						      return e.type == type;
					      }));
}

using Error = std::optional<std::string>;

/*
* Verifica el mapa de la granja
*/
Error checkFarm(const Map &farm)
{
	if (farm.getCabinCount() < 1) {
		return "La granja necesita al menos una cabaña.";
	}
	if (countEntities(farm, EntityType::Cowshed) < 1) {
		return "La granja necesita al menos un establo.";
	}
	if (countEntities(farm, EntityType::Henhouse) < 1) {
		return "La granja necesita al menos un gallinero.";
	}
	for (const MapEntity &entity : farm.getEntities()) {
		if (entity.type != EntityType::Cabin) {
			continue;
		}
		const int cabinHeight =
			(entity.tile.spriteHeight + TILE_SIZE - 1) / TILE_SIZE;
		if (entity.y + cabinHeight >= farm.getHeight()) {
			return "Hay una cabaña muy pegada al borde inferior de la granja.";
		}
	}
	return std::nullopt;
}

/*
* Verifica el mapa del pueblo.
*/
Error checkTown(const Map &town, bool hasAllNPCs)
{
	if (!hasAllNPCs) {
		return "Faltan NPCs en el pueblo.";
	}
	if (countEntities(town, EntityType::CommunityCenter) != 1) {
		return "El pueblo debe tener exactamente un Centro Comunitario.";
	}
	return std::nullopt;
}

/*
* Verifica que al cruzar un portal automático se aparezca en un 
* tile libre, se ignoran los portales porque se regeneran al 
* guardarse el mundo.
*/
Error checkCrossings(const Map &farm, const Map &town)
{
	const int farmH = farm.getHeight();
	const int townH = town.getHeight();
	for (int y = farmH / 3; y < (2 * farmH) / 3; y++) {
		if (!town.isSpawnable(1, std::min(y, townH - 1), true)) {
			return "Al cruzar de la granja al pueblo se aparece en un tile "
			       "bloqueado o vacío. Revisá la primera columna del pueblo.";
		}
	}
	for (int y = townH / 3; y < (2 * townH) / 3; y++) {
		if (!farm.isSpawnable(farm.getWidth() - 2,
				      std::min(y, farmH - 1), true)) {
			return "Al cruzar del pueblo a la granja se aparece en un tile "
			       "bloqueado o vacío. Revisá la última columna de la granja.";
		}
	}
	if (!farm.isSpawnable(1, (farmH - 1) / 2, true)) {
		return "Al salir de la caverna se aparece en un tile bloqueado o vacío.";
	}
	return std::nullopt;
}

/*
* Verifica el interior de la cabaña.
*/
Error checkInterior(const Map &interior)
{
	if (countEntities(interior, EntityType::Bed) < 1) {
		return "El interior de la cabaña necesita una cama.";
	}
	bool hasDoor = false;
	bool doorHasSpace = false;
	for (const MapPortal &p : interior.getPortals()) {
		if (p.type != PortalType::FARM) {
			continue;
		}
		hasDoor = true;
		doorHasSpace |=
			walkableNeighbor(interior, p.x, p.y).has_value();
	}
	if (!hasDoor) {
		return "El interior de la cabaña necesita al menos una puerta de salida.";
	}
	if (!doorHasSpace) {
		return "Ninguna puerta del interior tiene piso libre al lado.";
	}
	return std::nullopt;
}

/*
* Verifica el mapa del nivel de lka caverna dado 
*/
Error checkCavernLevel(const Map &level, int index, int count)
{
	const std::string levelName = "El nivel " + std::to_string(index + 1);
	constexpr int MIN_SPAWN_TILES = 5;
	if (countEntities(level, EntityType::DungeonChest) < 1) {
		return levelName + " necesita al menos un cofre.";
	}
	int hatches = 0;
	int stairs = 0;
	int doors = 0;
	for (const MapPortal &p : level.getPortals()) {
		hatches += (p.type == PortalType::NEXT_LEVEL);
		stairs += (p.type == PortalType::PREVIOUS_LEVEL);
		doors += (p.type == PortalType::FARM);
		const bool isLink = p.type == PortalType::NEXT_LEVEL ||
				    p.type == PortalType::PREVIOUS_LEVEL ||
				    (index == 0 && p.type == PortalType::FARM);
		if (isLink && !walkableNeighbor(level, p.x, p.y)) {
			return levelName +
			       " tiene una escotilla, escalera o puerta "
			       "sin piso libre al lado.";
		}
	}
	const int expectedHatches = (index < count - 1) ? 1 : 0;
	const int expectedStairs = (index > 0) ? 1 : 0;
	if (hatches != expectedHatches) {
		return levelName + " debe tener " +
		       std::to_string(expectedHatches) +
		       " escotilla(s) y tiene " + std::to_string(hatches) + ".";
	}
	if (stairs != expectedStairs) {
		return levelName + " debe tener " +
		       std::to_string(expectedStairs) +
		       " escalera(s) y tiene " + std::to_string(stairs) + ".";
	}
	if (doors < 1) {
		return levelName +
		       " necesita al menos una puerta de salida a la granja.";
	}
	bool hasMinerals = false;
	bool hasMonsters = false;
	for (const SpawnZone &zone : level.getSpawnZones()) {
		hasMinerals |= (zone.spawnType == SpawnType::MINERALS);
		hasMonsters |= (zone.spawnType == SpawnType::MONSTERS);
	}
	if (!hasMinerals || !hasMonsters) {
		return "El " + levelName +
		       " necesita al menos una zona de minerales y una de monstruos.";
	}
	if (level.countSpawnableTiles(SpawnType::MINERALS) < MIN_SPAWN_TILES) {
		return "En " + levelName +
		       " la zona de minerales casi no tiene piso caminable libre.";
	}
	if (level.countSpawnableTiles(SpawnType::MONSTERS) < MIN_SPAWN_TILES) {
		return "En " + levelName +
		       " la zona de monstruos casi no tiene piso caminable libre.";
	}
	return std::nullopt;
}

} // namespace

void World::configureFarmTownPortals()
{
	int farmH = farm.getHeight();
	int townH = town.getHeight();
	int x_right_limit = farm.getWidth() - 1;
	int start_farm = (farmH) / 3;
	int end_farm = (2 * farmH) / 3;
	for (int y = start_farm; y < end_farm; y++) {
		farm.addPortal({ x_right_limit, y, MapType::Town, -1, -1, 1,
				 std::min(y, townH - 1) });
	}
	int start_town = (townH) / 3;
	int end_town = (2 * townH) / 3;
	for (int y = start_town; y < end_town; y++) {
		town.addPortal({ 0, y, MapType::Farm, -1, -1, x_right_limit - 1,
				 std::min(y, farmH - 1) });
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
		std::vector<MapPortal> doors;
		std::copy_if(interior.getPortals().begin(),
			     interior.getPortals().end(),
			     std::back_inserter(doors),
			     [](const MapPortal &portal) {
				     return portal.type == PortalType::FARM;
			     });
		if (doors.empty()) {
			throw std::runtime_error(
				"No existen puertas dentro de la cabaña");
		}
		for (MapPortal door : doors) {
			door.destinationMap = MapType::Farm;
			door.destinationLevel = -1;
			door.destinationCabin = -1;
			door.destinationX = doorX;
			door.destinationY = doorY;
			interior.addPortal(door);
		}
		std::optional<std::pair<int, int> > spawn;
		for (const MapPortal &door : doors) {
			spawn = walkableNeighbor(interior, door.x, door.y);
			if (spawn) {
				break;
			}
		}
		if (!spawn) {
			throw std::runtime_error(
				"No se encontró una posición caminable junto a la puerta");
		}
		farm.addPortal({ doorX, doorY, MapType::HomeInterior, -1,
				 cabinIndex, spawn->first, spawn->second });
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
			throw std::runtime_error(
				"No hay piso libre junto a la escotilla o la escalera del nivel " +
				std::to_string(i + 1));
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
	generateHomeInteriors();
	farm.clearPortals();
	town.clearPortals();
	for (Map &interior : homeInteriors) {
		keepFarmMarkers(interior);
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
		throw std::out_of_range("No existe ese nivel de caverna.");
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
		throw std::out_of_range("No existe ese interior de cabaña.");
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
	Error result = checkTown(town, hasAllNPCs());
	if (!result) {
		result = checkFarm(farm);
	}
	if (!result) {
		result = checkCrossings(farm, town);
	}
	if (!result) {
		result = checkInterior(homeInterior);
	}
	const int count = getCountCavernLevels();
	for (int i = 0; i < count && !result; i++) {
		result = checkCavernLevel(cavernLevels[i], i, count);
	}
	if (result) {
		error = *result;
		return false;
	}
	return true;
}
