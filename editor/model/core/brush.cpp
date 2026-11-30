#include "brush.h"

void Brush::select_tile(const Tile &new_tile, EntityType type, PortalType portal)
{
	tile = new_tile;
	entity_type = type;
	npc = NPCName::NONE;
	portal_type = portal;
}

void Brush::select_npc(const Tile &new_tile, NPCName name)
{
	tile = new_tile;
	npc = name;
	entity_type = EntityType::Generic;
	portal_type = PortalType::NONE;
}

const Tile &Brush::get_tile() const
{
	return tile;
}

EntityType Brush::get_entity_type() const
{
	return entity_type;
}

NPCName Brush::get_npc() const
{
	return npc;
}

PortalType Brush::get_portal_type() const
{
	return portal_type;
}

QSize Brush::preview_size(int cell_size) const
{
	if (tile.layer == TileLayer::Ground ||
	    tile.layer == TileLayer::Overlay) {
		return QSize(cell_size, cell_size);
	}
	return QSize(tile.sprite_width, tile.sprite_height);
}

QPoint Brush::anchor_offset(int cell_size) const
{
	if (tile.layer == TileLayer::Ground ||
	    tile.layer == TileLayer::Overlay) {
		return QPoint(0, 0);
	}
	int columns = (tile.sprite_width + cell_size - 1) / cell_size;
	int rows = (tile.sprite_height + cell_size - 1) / cell_size;
	return QPoint(-((columns - 1) / 2), -(rows - 1));
}
