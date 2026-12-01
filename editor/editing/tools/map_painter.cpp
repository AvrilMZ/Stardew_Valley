#include "map_painter.h"
#include <exception>
#include "map_geometry.h"
#include <QMessageBox>

void MapPainter::configure_portal(Map &map, const Brush &brush, const int x,
				  const int y)
{
	if (brush.get_portal_type() == PortalType::NONE) {
		return;
	}
	MapPortal portal = { .x = x,
			     .y = y,
			     .destination_map = MapType::Cavern,
			     .destination_level = -1,
			     .destination_cabin = -1,
			     .destination_x = x,
			     .destination_y = y,
			     .type = brush.get_portal_type() };
	if (brush.get_portal_type() == PortalType::FARM) {
		portal.destination_map = MapType::Farm;
		portal.destination_x = 1;
		portal.destination_y = map.get_height() / 2;
	} else {
		portal.destination_y = y;
	}
	map.add_portal(portal);
}

void MapPainter::paint_cell(Map &map, const Brush &brush, const bool erase,
			    int x, int y, const bool allow_portal)
{
	// Fuera del mapa no hay nada que pintar.
	if (x < 0 || x >= map.get_width() || y < 0 || y >= map.get_height()) {
		return;
	}
	// Cada celda se pinta una sola vez por trazo.
	if (!painted_cells.insert({ x, y }).second) {
		return;
	}
	try {
		if (erase) {
			map.remove_portal(x, y);
			if (map.remove_entity(x, y) || map.remove_npc(x, y) ||
			    map.remove_wall(x, y)) {
				return;
			}
			if (map.has_overlay_at(x, y)) {
				map.remove_overlay(x, y);
				return;
			}
			map.remove_tile(x, y);
			return;
		}
		const Tile &tile = brush.get_tile();
		const QPoint offset = brush.anchor_offset(TILE_SIZE);
		int place_x = x + offset.x();
		int place_y = y + offset.y();
		int base_x;
		int base_y;
		int base_width;
		int base_height;
		MapGeometry::base_rect(tile, place_x, place_y, base_x, base_y,
				       base_width, base_height);
		switch (tile.layer) {
		case TileLayer::Ground:
			map.set_tile(x, y, tile);
			break;
		case TileLayer::Overlay:
			map.set_overlay(x, y, tile);
			break;
		case TileLayer::Wall:
			// La pared se reemplaza a sí misma, pero no tapa otros objetos.
			if (map.is_area_occupied(base_x, base_y, base_width,
						 base_height, false)) {
				return;
			}
			map.add_wall(place_x, place_y, tile);
			break;
		case TileLayer::Entity: {
			const EntityType type = brush.get_entity_type();
			// Sólo se bloquea la base; el sprite puede pasar por encima.
			if (map.is_area_occupied(base_x, base_y, base_width,
						 base_height, true)) {
				return;
			}
			if (map.is_unique_structure(type) &&
			    map.has_entity_type(type)) {
				return;
			}
			map.add_entity(place_x, place_y, tile, type);
			break;
		}
		case TileLayer::NPC:
			if (map.is_area_occupied(base_x, base_y, base_width,
						 base_height, true)) {
				return;
			}
			map.add_npc(place_x, place_y, tile, brush.get_npc());
		}
		if (allow_portal) {
			configure_portal(map, brush, x, y);
		}
	} catch (const std::exception &e) {
		QMessageBox::warning(nullptr, "Error al pintar", QString::fromStdString(e.what()));
	}
}

void MapPainter::paint_line(Map &map, const Brush &brush, const bool erase,
			    int from_x, int from_y, const int to_x,
			    const int to_y)
{
	// La línea se recorre celda por celda con el algoritmo de Bresenham.
	int dx;
	if (to_x >= from_x) {
		dx = to_x - from_x;
	} else {
		dx = from_x - to_x;
	}
	int sx = 1;
	if (from_x >= to_x) {
		sx = -1;
	}
	int dy;
	if (to_y >= from_y) {
		dy = from_y - to_y;
	} else {
		dy = to_y - from_y;
	}
	int sy = 1;
	if (from_y >= to_y) {
		sy = -1;
	}
	int error = dx + dy;
	bool first = true;
	while (true) {
		if (!first) {
			paint_cell(map, brush, erase, from_x, from_y, false);
		}
		first = false;
		if (from_x == to_x && from_y == to_y) {
			break;
		}
		int doubled_error = 2 * error;
		if (doubled_error >= dy) {
			error += dy;
			from_x += sx;
		}
		if (doubled_error <= dx) {
			error += dx;
			from_y += sy;
		}
	}
}

void MapPainter::begin(Map &map, const Brush &brush, const bool erase,
		       const int x, const int y)
{
	stroking = true;
	painted_cells.clear();
	last_x = x;
	last_y = y;
	paint_cell(map, brush, erase, x, y, true);
}

void MapPainter::extend(Map &map, const Brush &brush, const bool erase,
			const int x, const int y)
{
	if (!stroking || (x == last_x && y == last_y)) {
		return;
	}
	paint_line(map, brush, erase, last_x, last_y, x, y);
	last_x = x;
	last_y = y;
}

void MapPainter::end()
{
	stroking = false;
	painted_cells.clear();
}
