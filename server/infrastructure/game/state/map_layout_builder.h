#ifndef STARDEW_VALLEY_MAP_LAYOUT_BUILDER_H
#define STARDEW_VALLEY_MAP_LAYOUT_BUILDER_H

#include <memory>
#include <vector>

#include "common/protocol/server/message/dto/map_element_tile.h"
#include "common/protocol/server/message/dto/map_tile_dto.h"
#include "common/protocol/server/message/msg_dungeon_chests.h"
#include "common/protocol/server/message/msg_map_layout.h"
#include "server/application/dungeon/dungeon_chest_service.h"
#include "server/core/types.h"
#include "server/domain/world/map/map.h"

namespace infrastructure::game
{

class MapLayoutBuilder {
    private:
	using Map = domain::world::Map;
	using Tile = domain::world::Tile;
	using MapTile = Protocol::Server::Message::DTO::MapTile;
	using MapElementTile = Protocol::Server::Message::DTO::MapElementTile;

	const application::dungeon::DungeonChestService &dungeon_chests_;

	/**
	 * @brief Crea un DTO MapTile a partir de una Tile del mapa del server.
	 *
	 * Sólo se envía el ID y recorte del sprite: el servidor no conoce las
     * rutas de las imágenes.
	 */
	MapTile to_map_tile(const Tile &tile,
			    const math::Coordinate &coord) const;

	/**
	 * @brief Crea el DTO de un elemento, incluyendo su hitbox.
	 */
	MapElementTile
	to_map_element_tile(const domain::world::MapElement &element) const;

	/**
	 * @brief Construye el DTO de cada tile base del mapa.
	 */
	std::vector<MapTile> tiles_of(const Map &map) const;

	/**
	 * @brief Construye el DTO de cada overlay del mapa.
	 */
	std::vector<MapTile> overlays_of(const Map &map) const;

	/**
	 * @brief Construye el DTO de cada elemento del editor. Los portales no
	 * tienen representación visual, así que no se incluyen.
	 */
	std::vector<MapElementTile> elements_of(const Map &map) const;

	/**
	 * @brief Construye el DTO de cada decoración colocada después de cargar
	 * el mapa. Se envía sólo el id del item y el cliente resuelve el resto.
	 */
	std::vector<MapElementTile> placeables_of(const Map &map) const;

    public:
	using MapLayout = Protocol::Server::Message::MapLayout;
	using DungeonChests = Protocol::Server::Message::DungeonChests;

	explicit MapLayoutBuilder(
		const application::dungeon::DungeonChestService &dungeon_chests);

	/**
	 * @brief Crea un mensaje MapLayout con toda la información necesaria
	 * para el renderizado del mapa: alto, ancho, tiles, overlays y elementos
	 * (incluidas las decoraciones colocadas).
	 */
	std::shared_ptr<MapLayout>
	layout_of(const domain::world::Map &map) const;

	/**
	 * @brief Crea un mensaje DungeonChests con el estado de los cofres del
	 * mapa. En mapas sin cofres la lista va vacía.
	 */
	std::shared_ptr<DungeonChests>
	dungeon_chests_of(core::MapId map_id) const;
};

} // namespace infrastructure::game

#endif //STARDEW_VALLEY_MAP_LAYOUT_BUILDER_H
