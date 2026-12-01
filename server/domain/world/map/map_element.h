//
// Elementos grandes del mapa cargados desde el editor.
//

#ifndef STARDEW_VALLEY_MAP_ELEMENT_H
#define STARDEW_VALLEY_MAP_ELEMENT_H
#include "../map_position.h"
#include "tile.h"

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
	Cowshed,
	Henhouse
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
	 * @brief Identificador lógico si es NPC.
	 */
	std::optional<std::string> npc_id{};

	/**
	 * @brief Tamaño de la caja física en tiles (ancho, alto).
	 *
	 * Es dato de juego del mapa, independiente del sprite usado para dibujar.
	 */
	math::Coordinate footprint{ 1, 1 };

	/**
	 * @brief Desplazamiento de la caja física desde el tile de origen.
	 */
	math::Coordinate footprint_offset{ 0, 0 };

	/**
	 * @brief Tamaño de la caja física, con un mínimo de 1x1.
	 */
	[[nodiscard]] math::Coordinate footprint_tiles() const noexcept
	{
		return math::Coordinate{ std::max(1, footprint.x),
					 std::max(1, footprint.y) };
	}

	/**
	 * @brief Distancia mínima desde un tile hasta el área del elemento.
	 *
	 * El alcance de una interacción se mide desde cualquier tile de la
	 * caja física, no sólo desde el tile de origen del elemento.
	 */
	[[nodiscard]] float
	distance_to(const math::Coordinate &coordinate) const noexcept
	{
		const math::Coordinate size = footprint_tiles();
		const math::Coordinate origin{ position.x + footprint_offset.x,
					       position.y +
						       footprint_offset.y };
		const math::Coordinate closest{
			std::clamp(coordinate.x, origin.x,
				   origin.x + size.x - 1),
			std::clamp(coordinate.y, origin.y,
				   origin.y + size.y - 1)
		};
		return coordinate.distance_to(closest);
	}

	/**
	 * @brief Tile del centro del área que ocupa el elemento.
	 */
	[[nodiscard]] math::Coordinate center() const noexcept
	{
		const math::Coordinate size = footprint_tiles();
		return math::Coordinate{
			position.x + footprint_offset.x + size.x / 2,
			position.y + footprint_offset.y + size.y / 2
		};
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
		case MapElementType::Cowshed:
			return "Cowshed";
		case MapElementType::Henhouse:
			return "Henhouse";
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
