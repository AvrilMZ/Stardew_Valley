#include "map.h"
#include "map_geometry.h"
#include <vector>
#include <stdexcept>

Map::Map(const int width, const int height, const MapType type)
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
	has_overlay = std::vector<std::vector<bool> >(
		height, std::vector<bool>(width, false));
}

void Map::valid_pos(const int x, const int y) const
{
	bool is_valid = (0 <= x && x < width) && (0 <= y && y < height);
	if (!is_valid) {
		throw std::out_of_range("Posición fuera del mapa.");
	}
}

void Map::shift_content(const int dx, const int dy)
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
	for (SpawnZone &z : spawn_zones) {
		z.x += dx;
		z.y += dy;
	}
}
void Map::drop_outside_objects(std::vector<MapEntity> &objects)
{
	// Recorremos de atrás para borrar sin saltear elementos.
	for (int i = static_cast<int>(objects.size()) - 1; i >= 0; --i) {
		const MapEntity &entity = objects[i];
		if (entity.x < 0 || entity.y < 0 ||
		    entity.x + MapGeometry::cells_for(entity.tile.sprite_width) >
			    width ||
		    entity.y + MapGeometry::cells_for(entity.tile.sprite_height) >
			    height) {
			objects.erase(objects.begin() + i);
		}
	}
}

void Map::drop_outside_npcs()
{
	for (int i = static_cast<int>(npcs.size()) - 1; i >= 0; --i) {
		const NPC &npc = npcs[i];
		if (npc.x < 0 || npc.y < 0 || npc.x >= width || npc.y >= height) {
			npcs.erase(npcs.begin() + i);
		}
	}
}

void Map::drop_outside_portals()
{
	for (int i = static_cast<int>(portals.size()) - 1; i >= 0; --i) {
		const MapPortal &portal = portals[i];
		if (portal.x < 0 || portal.y < 0 || portal.x >= width ||
		    portal.y >= height) {
			portals.erase(portals.begin() + i);
		}
	}
}

void Map::clamp_spawn_zones()
{
	// Recortamos cada zona a los límites vigentes del mapa.
	for (SpawnZone &zone : spawn_zones) {
		int x0 = zone.x;
		int y0 = zone.y;
		int x1 = zone.x + zone.width;
		int y1 = zone.y + zone.height;
		if (x0 < 0) {
			x0 = 0;
		}
		if (y0 < 0) {
			y0 = 0;
		}
		if (x1 > width) {
			x1 = width;
		}
		if (y1 > height) {
			y1 = height;
		}
		zone.x = x0;
		zone.y = y0;
		zone.width = x1 - x0;
		zone.height = y1 - y0;
	}
}

void Map::drop_empty_spawn_zones()
{
	for (int i = static_cast<int>(spawn_zones.size()) - 1; i >= 0; --i) {
		const SpawnZone &zone = spawn_zones[i];
		if (zone.width <= 0 || zone.height <= 0) {
			spawn_zones.erase(spawn_zones.begin() + i);
		}
	}
}

void Map::drop_out_of_bounds()
{
	drop_outside_objects(walls);
	drop_outside_objects(entities);
	drop_outside_npcs();
	drop_outside_portals();
	clamp_spawn_zones();
	drop_empty_spawn_zones();
}

void Map::insert_row(const bool at_top)
{
	const std::vector<Tile> empty_row(width, Tile{});
	const std::vector<bool> no_overlay(width, false);
	if (at_top) {
		tiles.insert(tiles.begin(), empty_row);
		overlays.insert(overlays.begin(), empty_row);
		has_overlay.insert(has_overlay.begin(), no_overlay);
		shift_content(0, 1);
	} else {
		tiles.push_back(empty_row);
		overlays.push_back(empty_row);
		has_overlay.push_back(no_overlay);
	}
	height++;
}

void Map::insert_column(const bool at_left)
{
	for (int y = 0; y < height; y++) {
		if (at_left) {
			tiles[y].insert(tiles[y].begin(), Tile{});
			overlays[y].insert(overlays[y].begin(), Tile{});
			has_overlay[y].insert(has_overlay[y].begin(), false);
		} else {
			tiles[y].push_back(Tile{});
			overlays[y].push_back(Tile{});
			has_overlay[y].push_back(false);
		}
	}
	if (at_left) {
		shift_content(1, 0);
	}
	width++;
}
void Map::remove_row(const bool at_top)
{
	if (height <= MIN_MAP_SIZE) {
		throw std::logic_error("El mapa no puede tener menos filas");
	}
	if (at_top) {
		tiles.erase(tiles.begin());
		overlays.erase(overlays.begin());
		has_overlay.erase(has_overlay.begin());
		shift_content(0, -1);
	} else {
		tiles.pop_back();
		overlays.pop_back();
		has_overlay.pop_back();
	}
	height--;
	drop_out_of_bounds();
}

void Map::remove_column(const bool at_left)
{
	if (width <= MIN_MAP_SIZE) {
		throw std::logic_error("El mapa no puede tener menos columnas");
	}
	for (int y = 0; y < height; y++) {
		if (at_left) {
			tiles[y].erase(tiles[y].begin());
			overlays[y].erase(overlays[y].begin());
			has_overlay[y].erase(has_overlay[y].begin());
		} else {
			tiles[y].pop_back();
			overlays[y].pop_back();
			has_overlay[y].pop_back();
		}
	}
	if (at_left) {
		shift_content(-1, 0);
	}
	width--;
	drop_out_of_bounds();
}

void Map::resize(const int new_width, const int new_height)
{
	if (new_width <= 0 || new_height <= 0) {
		throw std::invalid_argument(
			"Las dimensiones del mapa son inválidas.");
	}
	width = new_width;
	height = new_height;
	tiles.assign(height, std::vector<Tile>(width, Tile{}));
	overlays.assign(height, std::vector<Tile>(width, Tile{}));
	has_overlay.assign(height, std::vector<bool>(width, false));
	portals.clear();
	spawn_zones.clear();
	entities.clear();
	walls.clear();
	npcs.clear();
}

int Map::get_width() const
{
	return width;
}

int Map::get_height() const
{
	return height;
}

MapType Map::get_type() const
{
	return type;
}

Tile Map::get_tile(const int x, const int y) const
{
	valid_pos(x, y);
	return tiles[y][x];
}

void Map::set_tile(const int x, const int y, const Tile &tile)
{
	valid_pos(x, y);
	if (tile.layer == TileLayer::Overlay) {
		set_overlay(x, y, tile);
		return;
	}
	tiles[y][x] = tile;
}

void Map::remove_tile(const int x, const int y)
{
	valid_pos(x, y);
	tiles[y][x] = Tile{};
}

void Map::set_overlay(int x, int y, Tile tile)
{
	valid_pos(x, y);
	tile.layer = TileLayer::Overlay;
	overlays[y][x] = tile;
	has_overlay[y][x] = true;
}

bool Map::has_overlay_at(const int x, const int y) const
{
	valid_pos(x, y);
	return has_overlay[y][x];
}

void Map::remove_overlay(const int x, const int y)
{
	valid_pos(x, y);
	has_overlay[y][x] = false;
	overlays[y][x] = Tile{};
}

Tile Map::get_overlay(const int x, const int y) const
{
	valid_pos(x, y);
	if (!has_overlay[y][x]) {
		throw std::logic_error("El tile no tiene una capa superior");
	}
	return overlays[y][x];
}

const std::vector<std::vector<Tile> > &Map::get_tiles() const
{
	return tiles;
}

void Map::add_wall(const int x, const int y, const Tile &tile)
{
	valid_pos(x, y);
	if (tile.sprite_width <= 0 || tile.sprite_height <= 0) {
		throw std::out_of_range(
			"Las dimensiones de la pared son inválidas.");
	}
	const int wall_width = MapGeometry::cells_for(tile.sprite_width);
	const int wall_height = MapGeometry::cells_for(tile.sprite_height);
	if (x + wall_width > width || y + wall_height > height) {
		throw std::out_of_range(
			"La pared excede los límites del mapa.");
	}
	for (int i = static_cast<int>(walls.size()) - 1; i >= 0; --i) {
		if (walls[i].x == x && walls[i].y == y) {
			walls.erase(walls.begin() + i);
		}
	}
	walls.push_back(MapEntity{ tile, x, y, EntityType::Generic });
}

void Map::add_entity(const int x, const int y, Tile tile, EntityType type)
{
	valid_pos(x, y);
	if (tile.sprite_width <= 0 || tile.sprite_height <= 0) {
		throw std::out_of_range(
			"Las dimensiones de la entidad son inválidas.");
	}
	const int entity_width = MapGeometry::cells_for(tile.sprite_width);
	const int entity_height = MapGeometry::cells_for(tile.sprite_height);
	if (x + entity_width > width || y + entity_height > height) {
		throw std::out_of_range(
			"La entidad excede los límites del mapa.");
	}
	tile.layer = TileLayer::Entity;
	entities.push_back({ tile, x, y, type });
}

bool Map::remove_entity(const int x, const int y)
{
	valid_pos(x, y);
	for (int i = 0; i < static_cast<int>(entities.size()); ++i) {
		const MapEntity &entity = entities[i];
		const int entity_width =
			MapGeometry::cells_for(entity.tile.sprite_width);
		const int entity_height =
			MapGeometry::cells_for(entity.tile.sprite_height);
		if (x >= entity.x && x < entity.x + entity_width &&
		    y >= entity.y && y < entity.y + entity_height) {
			entities.erase(entities.begin() + i);
			return true;
		}
	}
	return false;
}

bool Map::remove_wall(const int x, const int y)
{
	valid_pos(x, y);
	for (int i = 0; i < static_cast<int>(walls.size()); ++i) {
		if (walls[i].x == x && walls[i].y == y) {
			walls.erase(walls.begin() + i);
			return true;
		}
	}
	return false;
}

bool Map::has_portal_at(const int x, const int y) const
{
	return get_portal_at(x, y) != nullptr;
}

void Map::add_portal(const MapPortal &portal)
{
	valid_pos(portal.x, portal.y);
	remove_portal(portal.x, portal.y);
	portals.push_back(portal);
}

bool Map::remove_portal(const int x, const int y)
{
	valid_pos(x, y);
	for (int i = 0; i < static_cast<int>(portals.size()); ++i) {
		if (portals[i].x == x && portals[i].y == y) {
			portals.erase(portals.begin() + i);
			return true;
		}
	}
	return false;
}

void Map::add_spawn_zone(const SpawnZone &zone)
{
	if (zone.width <= 0 || zone.height <= 0 || zone.x < 0 || zone.y < 0 ||
	    zone.x > width - zone.width || zone.y > height - zone.height) {
		throw std::out_of_range(
			"La zona de spawneo excede los límites del mapa");
	}
	spawn_zones.push_back(zone);
}

bool Map::is_spawnable(const int x, const int y,
		       const bool ignore_portals) const
{
	valid_pos(x, y);
	const Tile &tile = tiles[y][x];
	if (tile.asset_path.isEmpty() || !tile.properties.walkable) {
		return false;
	}
	if (has_overlay[y][x] && !overlays[y][x].properties.walkable) {
		return false;
	}
	if (!ignore_portals && has_portal_at(x, y)) {
		return false;
	}
	for (const MapEntity &wall : walls) {
		if (MapGeometry::covers(wall, x, y)) {
			return false;
		}
	}
	for (const MapEntity &entity : entities) {
		if (MapGeometry::covers(entity, x, y)) {
			return false;
		}
	}
	return true;
}

void Map::apply_spawn_zones()
{
	for (auto &row : tiles) {
		for (Tile &tile : row) {
			tile.properties.spawn_zone = false;
			tile.properties.mineral_zone = false;
		}
	}
	for (const SpawnZone &zone : spawn_zones) {
		for (int y = zone.y; y < zone.y + zone.height; y++) {
			for (int x = zone.x; x < zone.x + zone.width; x++) {
				if (!is_spawnable(x, y)) {
					continue;
				}
				Tile &tile = tiles[y][x];
				if (tile.properties.spawn_zone) {
					continue;
				}
				tile.properties.spawn_zone = true;
				tile.properties.mineral_zone =
					(zone.spawn_type == SpawnType::MINERALS);
			}
		}
	}
}

int Map::count_spawnable_tiles(SpawnType type) const
{
	int count = 0;
	for (const SpawnZone &zone : spawn_zones) {
		if (zone.spawn_type != type) {
			continue;
		}
		for (int y = zone.y; y < zone.y + zone.height; y++) {
			for (int x = zone.x; x < zone.x + zone.width; x++) {
				if (is_spawnable(x, y)) {
					count++;
				}
			}
		}
	}
	return count;
}

bool Map::is_npc_in_map(const NPCName name) const
{
	for (const NPC &npc : npcs) {
		if (npc.name == name) {
			return true;
		}
	}
	return false;
}

void Map::add_npc(const int x, const int y, const Tile &tile, const NPCName name)
{
	valid_pos(x, y);
	if (is_npc_in_map(name)) {
		throw std::runtime_error("Este NPC ya se encuentra en el mapa");
	}
	npcs.push_back({ tile, x, y, name });
}

bool Map::remove_npc(const int x, const int y)
{
	valid_pos(x, y);
	for (int i = 0; i < static_cast<int>(npcs.size()); ++i) {
		if (npcs[i].x == x && npcs[i].y == y) {
			npcs.erase(npcs.begin() + i);
			return true;
		}
	}
	return false;
}

const std::vector<NPC> &Map::get_npcs() const
{
	return npcs;
}

const std::vector<MapEntity> &Map::get_walls() const
{
	return walls;
}

const std::vector<MapEntity> &Map::get_entities() const
{
	return entities;
}

int Map::count_entities(const EntityType type) const
{
	int count = 0;
	for (const MapEntity &entity : entities) {
		if (entity.type == type) {
			count++;
		}
	}
	return count;
}

bool Map::rectangles_overlap(const int ax, const int ay, const int aw,
			     const int ah, const int bx, const int by,
			     const int bw, const int bh)
{
	if (ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by) {
		return true;
	}
	return false;
}

bool Map::is_area_occupied(const int x, const int y, const int width,
			   const int height, const bool include_walls) const
{
	if (include_walls) {
		for (const MapEntity &wall : walls) {
			int base_x;
			int base_y;
			int base_width;
			int base_height;
			MapGeometry::base_rect(wall.tile, wall.x, wall.y, base_x,
					       base_y, base_width, base_height);
			if (rectangles_overlap(x, y, width, height, base_x, base_y,
					       base_width, base_height)) {
				return true;
			}
		}
	}
	for (const MapEntity &entity : entities) {
		int base_x;
		int base_y;
		int base_width;
		int base_height;
		MapGeometry::base_rect(entity.tile, entity.x, entity.y, base_x,
				       base_y, base_width, base_height);
		if (rectangles_overlap(x, y, width, height, base_x, base_y,
				       base_width, base_height)) {
			return true;
		}
	}
	for (const NPC &npc : npcs) {
		int base_x;
		int base_y;
		int base_width;
		int base_height;
		MapGeometry::base_rect(npc.tile, npc.x, npc.y, base_x, base_y,
				       base_width, base_height);
		if (rectangles_overlap(x, y, width, height, base_x, base_y,
				       base_width, base_height)) {
			return true;
		}
	}
	for (const MapPortal &portal : portals) {
		if (rectangles_overlap(x, y, width, height, portal.x, portal.y, 1,
				       1)) {
			return true;
		}
	}
	return false;
}

bool Map::has_entity_type(const EntityType type) const
{
	for (const MapEntity &entity : entities) {
		if (entity.type == type) {
			return true;
		}
	}
	return false;
}

bool Map::is_unique_structure(const EntityType type) const
{
	if (type == EntityType::CommunityCenter || type == EntityType::PierreShop ||
	    type == EntityType::ClintShop) {
		return true;
	}
	return false;
}

int Map::get_cabin_count() const
{
	int count = 0;
	for (const MapEntity &entity : entities) {
		if (entity.type == EntityType::Cabin) {
			count++;
		}
	}
	return count;
}

const std::vector<MapPortal> &Map::get_portals() const
{
	return portals;
}

const MapPortal *Map::get_portal_at(const int x, const int y) const
{
	valid_pos(x, y);
	for (const MapPortal &portal : portals) {
		if (portal.x == x && portal.y == y) {
			return &portal;
		}
	}
	return nullptr;
}

const std::vector<SpawnZone> &Map::get_spawn_zones() const
{
	return spawn_zones;
}

void Map::clear_portals()
{
	portals.clear();
}

void Map::clear_spawn_zones()
{
	spawn_zones.clear();
}

void Map::clear_entities()
{
	entities.clear();
}

void Map::clear_overlays()
{
	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			has_overlay[y][x] = false;
			overlays[y][x] = Tile{};
		}
	}
}

void Map::clear_walls()
{
	walls.clear();
}

void Map::clear()
{
	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			tiles[y][x] = Tile{};
			overlays[y][x] = Tile{};
			has_overlay[y][x] = false;
		}
	}
	walls.clear();
	entities.clear();
	npcs.clear();
	portals.clear();
	spawn_zones.clear();
}
