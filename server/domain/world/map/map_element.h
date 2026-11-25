//
// Elementos grandes del mapa cargados desde el editor.
//

#ifndef STARDEW_VALLEY_MAP_ELEMENT_H
#define STARDEW_VALLEY_MAP_ELEMENT_H
#include "../map_position.h"
#include "tile.h"
#include "common/config.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace domain::world
{
enum class MapElementType : std::uint8_t {
	Wall,
	Generic,
	Cabin,
	Bed,
	Npc,
	CommunityCenter,
	Portal,
	DungeonChest,
};

/**
 * @brief Entidad lógica del mapa.
 *
 * Conserva identidad, posición y datos de dominio (camas, portales, NPC).
 * El tile asociado sólo aporta información visual para el cliente: la
 * ocupación física del objeto llega por separado en las celdas del editor.
 */
struct MapElement {
	MapElementType type{ MapElementType::Generic };
	math::Coordinate position{};
	Tile tile{};

	/**
	 * @brief Destino de un portal.
	 *
	 * Sólo tiene valor cuando `type` es `Portal`. El origen es el mapa que
	 * contiene el elemento y su posición.
	 */
	std::optional<MapPosition> target{};

	/**
	 * @brief Identificador lógico del NPC.
	 */
	std::optional<std::string> npc_id{};

	/**
	 * @brief Tamaño del sprite en tiles, redondeando hacia arriba.
	 *
	 * El sprite está medido en unidades del mundo, donde un tile mide
	 * UNITS_PER_TILE. Un elemento sin dimensiones ocupa al menos un tile.
	 */
	[[nodiscard]] math::Coordinate footprint_tiles() const noexcept
	{
		return math::Coordinate{
			std::max(1, (tile.sprite_width + UNITS_PER_TILE - 1) /
					     UNITS_PER_TILE),
			std::max(1, (tile.sprite_height + UNITS_PER_TILE - 1) /
					     UNITS_PER_TILE)
		};
	}

	/**
	 * @brief Distancia mínima desde un tile hasta el área del elemento.
	 *
	 * El alcance de una interacción se mide desde cualquier tile de la
	 * hitbox, no sólo desde el tile de origen del elemento.
	 */
	[[nodiscard]] float
	distance_to(const math::Coordinate &coordinate) const noexcept
	{
		const math::Coordinate footprint = footprint_tiles();
		const math::Coordinate closest{
			std::clamp(coordinate.x, position.x,
				   position.x + footprint.x - 1),
			std::clamp(coordinate.y, position.y,
				   position.y + footprint.y - 1)
		};
		return coordinate.distance_to(closest);
	}

	[[nodiscard]] static constexpr std::string_view
	to_string(const MapElementType type) noexcept
	{
		switch (type) {
		case MapElementType::Wall:
			return "Wall";
		case MapElementType::Generic:
			return "Generic";
		case MapElementType::Cabin:
			return "Cabin";
		case MapElementType::Bed:
			return "Bed";
		case MapElementType::Npc:
			return "Npc";
		case MapElementType::CommunityCenter:
			return "CommunityCenter";
		case MapElementType::Portal:
			return "Portal";
		case MapElementType::DungeonChest:
			return "DungeonChest";
		}
		return "Generic";
	}
};

/**
 * @brief Celda física exportada por el editor.
 *
 * El editor subdivide los objetos grandes en celdas. Cada celda trae su
 * propia coordenada y las mismas propiedades lógicas que un tile. El
 * servidor no reconstruye el objeto ni recalcula su footprint: aplica esas
 * propiedades sobre la celda correspondiente del mapa.
 */
struct MapCell {
	math::Coordinate position{};
	TileProperties properties{};
};
} // namespace domain::world

#endif // STARDEW_VALLEY_MAP_ELEMENT_H
