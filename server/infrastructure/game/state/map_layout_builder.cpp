#include "map_layout_builder.h"

#include <string>
#include <utility>
#include <vector>

namespace infrastructure::game
{

MapLayoutBuilder::MapLayoutBuilder(
	const application::dungeon::DungeonChestService &dungeon_chests)
	: dungeon_chests_(dungeon_chests)
{
}

std::shared_ptr<MapLayoutBuilder::MapLayout>
MapLayoutBuilder::layout_of(const Map &map) const
{
	std::vector<MapElementTile> elements = elements_of(map);
	std::vector<MapElementTile> placeables = placeables_of(map);
	elements.insert(elements.end(), placeables.begin(), placeables.end());

	return std::make_shared<MapLayout>(
		static_cast<uint32_t>(map.get_width()),
		static_cast<uint32_t>(map.get_height()), tiles_of(map),
		overlays_of(map), std::move(elements));
}

std::shared_ptr<MapLayoutBuilder::DungeonChests>
MapLayoutBuilder::dungeon_chests_of(core::MapId map_id) const
{
	using DungeonChestState =
		Protocol::Server::Message::DTO::DungeonChestState;

	std::vector<DungeonChestState> chests;
	const auto map_chests = dungeon_chests_.in_map(map_id);
	chests.reserve(map_chests.size());
	for (const auto *chest : map_chests) {
		// cppcheck-suppress useStlAlgorithm
		chests.push_back(DungeonChestState{ chest->position.coordinate,
						    chest->opened });
	}
	return std::make_shared<DungeonChests>(chests);
}

MapLayoutBuilder::MapTile
MapLayoutBuilder::to_map_tile(const Tile &tile,
			      const math::Coordinate &coord) const
{
	return MapTile{ coord,
			static_cast<uint32_t>(tile.asset_id),
			static_cast<uint32_t>(tile.sprite_x),
			static_cast<uint32_t>(tile.sprite_y),
			static_cast<uint32_t>(tile.sprite_width),
			static_cast<uint32_t>(tile.sprite_height),
			std::string{} };
}

MapLayoutBuilder::MapElementTile MapLayoutBuilder::to_map_element_tile(
	const domain::world::MapElement &element) const
{
	const math::Coordinate size = element.footprint_tiles();
	const math::Coordinate offset = element.footprint_offset;
	return MapElementTile{
		.tile = to_map_tile(element.tile, element.position),
		.footprint_width = static_cast<uint32_t>(size.x),
		.footprint_height = static_cast<uint32_t>(size.y),
		.footprint_offset_x = static_cast<uint32_t>(offset.x),
		.footprint_offset_y = static_cast<uint32_t>(offset.y)
	};
}

std::vector<MapLayoutBuilder::MapTile>
MapLayoutBuilder::tiles_of(const Map &map) const
{
	const uint32_t width = static_cast<uint32_t>(map.get_width());
	const uint32_t height = static_cast<uint32_t>(map.get_height());

	std::vector<MapTile> tiles;
	tiles.reserve(static_cast<std::size_t>(width) *
		      static_cast<std::size_t>(height));
	for (uint32_t y = 0; y < height; y++) {
		for (uint32_t x = 0; x < width; x++) {
			const math::Coordinate coordinate(x, y);
			tiles.push_back(to_map_tile(*map.tile_at(coordinate),
						    coordinate));
		}
	}
	return tiles;
}

std::vector<MapLayoutBuilder::MapTile>
MapLayoutBuilder::overlays_of(const Map &map) const
{
	const uint32_t width = static_cast<uint32_t>(map.get_width());
	const uint32_t height = static_cast<uint32_t>(map.get_height());

	std::vector<MapTile> overlays;
	for (uint32_t y = 0; y < height; y++) {
		for (uint32_t x = 0; x < width; x++) {
			const math::Coordinate coordinate(x, y);
			const Tile *overlay = map.get_overlay_at(coordinate);
			if (overlay) {
				overlays.push_back(
					to_map_tile(*overlay, coordinate));
			}
		}
	}
	return overlays;
}

std::vector<MapLayoutBuilder::MapElementTile>
MapLayoutBuilder::elements_of(const Map &map) const
{
	std::vector<MapElementTile> elements;
	elements.reserve(map.get_elements().size());
	for (const auto &element : map.get_elements()) {
		// Los portales no tienen representación visual
		if (element.type == domain::world::MapElementType::Portal) {
			continue;
		}
		elements.push_back(to_map_element_tile(element));
	}
	return elements;
}

std::vector<MapLayoutBuilder::MapElementTile>
MapLayoutBuilder::placeables_of(const Map &map) const
{
	std::vector<MapElementTile> placeables;
	placeables.reserve(map.placeable_count());
	// Decoraciones colocadas después de cargar el mapa.
	// Envio unicamente el id del item y el cliente resuelve el resto
	for (const domain::decoration::Placeable *placeable :
	     map.get_all_placeables()) {
		const math::Coordinate coordinate =
			placeable->get_position().coordinate;
		if (map.has_element_at(coordinate)) {
			continue;
		}
		const core::ItemId item_id = placeable->get_type();
		if (item_id.value().empty()) {
			continue;
		}
		// Las decoraciones colocadas ocupan un tile (caja 1x1 por defecto).
		placeables.push_back(MapElementTile{
			.tile = MapTile{ .coordinate = coordinate,
					 .asset_id = 0U,
					 .sprite_x = 0U,
					 .sprite_y = 0U,
					 .sprite_width = 0U,
					 .sprite_height = 0U,
					 .item_id = item_id.value() } });
	}
	return placeables;
}

} // namespace infrastructure::game
