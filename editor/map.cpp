#include "map.h"
#include <vector>
#include <stdexcept>
#include <algorithm>

namespace
{
constexpr int EDITOR_TILE_SIZE = 16;
constexpr int MAX_STACKED_ENTITIES = 3;

int cell_count(const int pixels)
{
	return pixels / EDITOR_TILE_SIZE +
	       (pixels % EDITOR_TILE_SIZE == 0 ? 0 : 1);
}

bool covers(const MapEntity &e, int x, int y)
{
	return x >= e.x && x < e.x + cell_count(e.tile.spriteWidth) &&
	       y >= e.y && y < e.y + cell_count(e.tile.spriteHeight);
}

} // namespace

Map::Map(int width, int height, MapType type)
	: width(width)
	, height(height)
	, type(type)
{
	if (width <= 0 || height <= 0) {
		throw std::invalid_argument(
			"Las dimensiones del mapa son inválidas.");
	}
	tiles = std::vector<std::vector<Tile> >(
		height, std::vector<Tile>(width, Tile{}));
	overlays = std::vector<std::vector<Tile> >(
		height, std::vector<Tile>(width, Tile{}));
	hasOverlay = std::vector<std::vector<bool> >(
		height, std::vector<bool>(width, false));
}

void Map::validPos(int x, int y) const
{
	bool isValid = (0 <= x && x < width) && (0 <= y && y < height);
	if (!isValid) {
		throw std::out_of_range("Posición fuera del mapa.");
	}
}

void Map::shiftContent(int dx, int dy)
{
	for (MapEntity &w : walls) {
		w.x += dx;
		w.y += dy;
	}
	for (MapEntity &e : entities) {
		e.x += dx;
		e.y += dy;
	}
	for (NPC &n : npcs) {
		n.x += dx;
		n.y += dy;
	}
	for (MapPortal &p : portals) {
		p.x += dx;
		p.y += dy;
	}
	for (SpawnZone &z : spawnZones) {
		z.x += dx;
		z.y += dy;
	}
}
void Map::dropOutOfBounds()
{
	auto outside = [this](const MapEntity &e) {
		return e.x < 0 || e.y < 0 ||
		       e.x + cell_count(e.tile.spriteWidth) > width ||
		       e.y + cell_count(e.tile.spriteHeight) > height;
	};
	walls.erase(std::remove_if(walls.begin(), walls.end(), outside),
		    walls.end());
	entities.erase(std::remove_if(entities.begin(), entities.end(),
				      outside),
		       entities.end());
	npcs.erase(std::remove_if(npcs.begin(), npcs.end(),
				  [this](const NPC &n) {
					  return n.x < 0 || n.y < 0 ||
						 n.x >= width || n.y >= height;
				  }),
		   npcs.end());
	portals.erase(std::remove_if(portals.begin(), portals.end(),
				     [this](const MapPortal &p) {
					     return p.x < 0 || p.y < 0 ||
						    p.x >= width ||
						    p.y >= height;
				     }),
		      portals.end());
	for (SpawnZone &z : spawnZones) {
		int x0 = std::max(z.x, 0);
		int y0 = std::max(z.y, 0);
		int x1 = std::min(z.x + z.width, width);
		int y1 = std::min(z.y + z.height, height);
		z.x = x0;
		z.y = y0;
		z.width = x1 - x0;
		z.height = y1 - y0;
	}
	spawnZones.erase(std::remove_if(spawnZones.begin(), spawnZones.end(),
					[](const SpawnZone &z) {
						return z.width <= 0 ||
						       z.height <= 0;
					}),
			 spawnZones.end());
}

void Map::insertRow(bool atTop)
{
	const std::vector<Tile> emptyRow(width, Tile{});
	const std::vector<bool> noOverlay(width, false);
	if (atTop) {
		tiles.insert(tiles.begin(), emptyRow);
		overlays.insert(overlays.begin(), emptyRow);
		hasOverlay.insert(hasOverlay.begin(), noOverlay);
		shiftContent(0, 1);
	} else {
		tiles.push_back(emptyRow);
		overlays.push_back(emptyRow);
		hasOverlay.push_back(noOverlay);
	}
	height++;
}

void Map::insertColumn(bool atLeft)
{
	for (int y = 0; y < height; y++) {
		if (atLeft) {
			tiles[y].insert(tiles[y].begin(), Tile{});
			overlays[y].insert(overlays[y].begin(), Tile{});
			hasOverlay[y].insert(hasOverlay[y].begin(), false);
		} else {
			tiles[y].push_back(Tile{});
			overlays[y].push_back(Tile{});
			hasOverlay[y].push_back(false);
		}
	}
	if (atLeft) {
		shiftContent(1, 0);
	}
	width++;
}
void Map::removeRow(bool atTop)
{
	if (height <= MIN_MAP_SIZE) {
		throw std::logic_error("El mapa no puede tener menos filas");
	}
	if (atTop) {
		tiles.erase(tiles.begin());
		overlays.erase(overlays.begin());
		hasOverlay.erase(hasOverlay.begin());
		shiftContent(0, -1);
	} else {
		tiles.pop_back();
		overlays.pop_back();
		hasOverlay.pop_back();
	}
	height--;
	dropOutOfBounds();
}

void Map::removeColumn(bool atLeft)
{
	if (width <= MIN_MAP_SIZE) {
		throw std::logic_error("El mapa no puede tener menos columnas");
	}
	for (int y = 0; y < height; y++) {
		if (atLeft) {
			tiles[y].erase(tiles[y].begin());
			overlays[y].erase(overlays[y].begin());
			hasOverlay[y].erase(hasOverlay[y].begin());
		} else {
			tiles[y].pop_back();
			overlays[y].pop_back();
			hasOverlay[y].pop_back();
		}
	}
	if (atLeft) {
		shiftContent(-1, 0);
	}
	width--;
	dropOutOfBounds();
}

void Map::resize(int newWidth, int newHeight)
{
	if (newWidth <= 0 || newHeight <= 0) {
		throw std::invalid_argument(
			"Las dimensiones del mapa son inválidas.");
	}
	width = newWidth;
	height = newHeight;
	tiles.assign(height, std::vector<Tile>(width, Tile{}));
	overlays.assign(height, std::vector<Tile>(width, Tile{}));
	hasOverlay.assign(height, std::vector<bool>(width, false));
	portals.clear();
	spawnZones.clear();
	entities.clear();
	walls.clear();
	npcs.clear();
}

int Map::getWidth() const
{
	return width;
}

int Map::getHeight() const
{
	return height;
}

MapType Map::getType() const
{
	return type;
}

Tile Map::getTile(int x, int y) const
{
	validPos(x, y);
	return tiles[y][x];
}

void Map::setTile(int x, int y, const Tile &tile)
{
	validPos(x, y);
	if (tile.layer == TileLayer::Overlay) {
		setOverlay(x, y, tile);
		return;
	}
	tiles[y][x] = tile;
}

void Map::removeTile(int x, int y)
{
	validPos(x, y);
	tiles[y][x] = Tile{};
}

void Map::setOverlay(int x, int y, Tile tile)
{
	validPos(x, y);
	tile.layer = TileLayer::Overlay;
	overlays[y][x] = tile;
	hasOverlay[y][x] = true;
}

bool Map::hasOverlayAt(int x, int y) const
{
	validPos(x, y);
	return hasOverlay[y][x];
}

void Map::removeOverlay(int x, int y)
{
	validPos(x, y);
	hasOverlay[y][x] = false;
	overlays[y][x] = Tile{};
}

Tile Map::getOverlay(int x, int y) const
{
	validPos(x, y);
	if (!hasOverlay[y][x]) {
		throw std::logic_error("El tile no tiene una capa superior");
	}
	return overlays[y][x];
}

const std::vector<std::vector<Tile> > &Map::getTiles() const
{
	return tiles;
}

void Map::addWall(int x, int y, Tile tile)
{
	validPos(x, y);
	if (tile.spriteWidth <= 0 || tile.spriteHeight <= 0) {
		throw std::out_of_range(
			"Las dimensiones de la pared son inválidas.");
	}
	const int wallWidth = cell_count(tile.spriteWidth);
	const int wallHeight = cell_count(tile.spriteHeight);
	if (x + wallWidth > width || y + wallHeight > height) {
		throw std::out_of_range(
			"La pared excede los límites del mapa.");
	}
	walls.erase(std::remove_if(walls.begin(), walls.end(),
				   [x, y](const MapEntity &wall) {
					   return wall.x == x && wall.y == y;
				   }),
		    walls.end());
	walls.push_back(MapEntity{ tile, x, y, EntityType::Generic });
}

void Map::addEntity(int x, int y, Tile tile, EntityType type)
{
	validPos(x, y);
	if (tile.spriteWidth <= 0 || tile.spriteHeight <= 0) {
		throw std::out_of_range(
			"Las dimensiones de la entidad son inválidas.");
	}
	const int entityWidth = cell_count(tile.spriteWidth);
	const int entityHeight = cell_count(tile.spriteHeight);
	if (x + entityWidth > width || y + entityHeight > height) {
		throw std::out_of_range(
			"La entidad excede los límites del mapa.");
	}
	tile.layer = TileLayer::Entity;
	entities.push_back({ tile, x, y, type });
}

bool Map::canPlaceEntity(int x, int y, const Tile &tile) const
{
	validPos(x, y);
	const int w = cell_count(tile.spriteWidth);
	const int h = cell_count(tile.spriteHeight);
	for (int cy = y; cy < std::min(y + h, height); ++cy) {
		for (int cx = x; cx < std::min(x + w, width); ++cx) {
			const int stacked =
				std::count_if(entities.begin(), entities.end(),
					      [cx, cy](const MapEntity &e) {
						      return covers(e, cx, cy);
					      });
			if (stacked >= MAX_STACKED_ENTITIES) {
				return false;
			}
		}
	}
	return true;
}

bool Map::removeEntity(int x, int y)
{
	validPos(x, y);
	auto it = std::find_if(
		entities.begin(), entities.end(),
		[x, y](const MapEntity &entity) {
			const int entityWidth =
				cell_count(entity.tile.spriteWidth);
			const int entityHeight =
				cell_count(entity.tile.spriteHeight);
			return x >= entity.x && x < entity.x + entityWidth &&
			       y >= entity.y && y < entity.y + entityHeight;
		});
	if (it == entities.end()) {
		return false;
	}
	entities.erase(it);
	return true;
}

bool Map::removeWall(int x, int y)
{
	validPos(x, y);
	auto it = std::find_if(walls.begin(), walls.end(),
			       [x, y](const MapEntity &wall) {
				       return wall.x == x && wall.y == y;
			       });
	if (it == walls.end()) {
		return false;
	}
	walls.erase(it);
	return true;
}

bool Map::hasPortalAt(int x, int y) const
{
	return getPortalAt(x, y) != nullptr;
}

void Map::addPortal(MapPortal portal)
{
	validPos(portal.x, portal.y);
	removePortal(portal.x, portal.y);
	portals.push_back(portal);
}

bool Map::removePortal(int x, int y)
{
	validPos(x, y);
	auto it = std::find_if(portals.begin(), portals.end(),
			       [x, y](const MapPortal &portal) {
				       return portal.x == x && portal.y == y;
			       });
	if (it == portals.end()) {
		return false;
	}
	portals.erase(it);
	return true;
}

void Map::addSpawnZone(const SpawnZone &zone)
{
	if (zone.width <= 0 || zone.height <= 0 || zone.x < 0 || zone.y < 0 ||
	    zone.x > width - zone.width || zone.y > height - zone.height) {
		throw std::out_of_range(
			"La zona de spawneo excede los límites del mapa");
	}
	spawnZones.push_back(zone);
}

bool Map::isSpawnable(int x, int y, bool ignorePortals) const
{
	validPos(x, y);
	const Tile &tile = tiles[y][x];
	if (tile.assetPath.isEmpty() || !tile.properties.walkable) {
		return false;
	}
	if (hasOverlay[y][x] && !overlays[y][x].properties.walkable) {
		return false;
	}
	if (!ignorePortals && hasPortalAt(x, y)) {
		return false;
	}
	if (!std::none_of(walls.begin(), walls.end(),
			  [x, y](const MapEntity &wall) {
				  return covers(wall, x, y);
			  })) {
		return false;
	}
	if (!std::none_of(entities.begin(), entities.end(),
			  [x, y](const MapEntity &entity) {
				  return covers(entity, x, y);
			  })) {
		return false;
	}
	return true;
}

void Map::applySpawnZones()
{
	for (auto &row : tiles) {
		for (Tile &tile : row) {
			tile.properties.spawn_zone = false;
			tile.properties.mineral_zone = false;
		}
	}
	for (const SpawnZone &zone : spawnZones) {
		for (int y = zone.y; y < zone.y + zone.height; y++) {
			for (int x = zone.x; x < zone.x + zone.width; x++) {
				if (!isSpawnable(x, y)) {
					continue;
				}
				Tile &tile = tiles[y][x];
				if (tile.properties.spawn_zone) {
					continue;
				}
				tile.properties.spawn_zone = true;
				tile.properties.mineral_zone =
					(zone.spawnType == SpawnType::MINERALS);
			}
		}
	}
}

int Map::countSpawnableTiles(SpawnType type) const
{
	int count = 0;
	for (const SpawnZone &zone : spawnZones) {
		if (zone.spawnType != type) {
			continue;
		}
		for (int y = zone.y; y < zone.y + zone.height; y++) {
			for (int x = zone.x; x < zone.x + zone.width; x++) {
				if (isSpawnable(x, y)) {
					count++;
				}
			}
		}
	}
	return count;
}

bool Map::isNPCInMap(NPCName name) const
{
	return std::any_of(npcs.begin(), npcs.end(),
			   [name](const NPC &npc) { return npc.name == name; });
}

void Map::addNPC(int x, int y, Tile tile, NPCName name)
{
	validPos(x, y);
	if (isNPCInMap(name)) {
		throw std::runtime_error("Este NPC ya se encuentra en el mapa");
	}
	npcs.push_back({ tile, x, y, name });
}

bool Map::removeNPC(int x, int y)
{
	validPos(x, y);
	auto it =
		std::find_if(npcs.begin(), npcs.end(), [x, y](const NPC &npc) {
			return npc.x == x && npc.y == y;
		});
	if (it != npcs.end()) {
		npcs.erase(it);
		return true;
	}
	return false;
}

const std::vector<NPC> &Map::getNPCs() const
{
	return npcs;
}

const std::vector<MapEntity> &Map::getWalls() const
{
	return walls;
}

const std::vector<MapEntity> &Map::getEntities() const
{
	return entities;
}

int Map::getCabinCount() const
{
	int count = std::count_if(
		entities.begin(), entities.end(), [](const auto &entity) {
			return entity.type == EntityType::Cabin;
		});
	return count;
}

const std::vector<MapPortal> &Map::getPortals() const
{
	return portals;
}

const MapPortal *Map::getPortalAt(int x, int y) const
{
	validPos(x, y);
	auto it = std::find_if(portals.begin(), portals.end(),
			       [x, y](const MapPortal &portal) {
				       return portal.x == x && portal.y == y;
			       });
	if (it == portals.end()) {
		return nullptr;
	}
	return &(*it);
}

const std::vector<SpawnZone> &Map::getSpawnZones() const
{
	return spawnZones;
}

void Map::clearPortals()
{
	portals.clear();
}

void Map::clearSpawnZones()
{
	spawnZones.clear();
}

void Map::clearEntities()
{
	entities.clear();
}

void Map::clearOverlays()
{
	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			hasOverlay[y][x] = false;
			overlays[y][x] = Tile{};
		}
	}
}

void Map::clearWalls()
{
	walls.clear();
}
