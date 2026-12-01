#ifndef STARDEW_VALLEY_TYPES_H
#define STARDEW_VALLEY_TYPES_H

#include "strong_id.h"
#include "common/direction.h"
#include "common/math/coordinate.h"

#include <array>
#include <cstdint>
#include <string>

namespace core
{
struct MatchTag {};
struct PlayerTag {};
struct MapTag {};
struct PlaceableTag {};
struct ItemTag {};
struct AnimalTag {};
struct EnemyTag {};
struct EnemyGroupTag {};
struct TrapTag {};
struct GiftTag {};

using MatchId = StrongId<MatchTag, std::string>;
using PlayerId = StrongId<PlayerTag, std::uint16_t>;
using MapId = StrongId<MapTag, std::uint16_t>;
using PlaceableId = StrongId<PlaceableTag, std::uint32_t>;
using ItemId = StrongId<ItemTag, std::string>;
using AnimalId = StrongId<AnimalTag, std::string>;
using EnemyId = StrongId<EnemyTag, std::uint32_t>;
using EnemyGroupId = StrongId<EnemyGroupTag, std::uint32_t>;
using TrapId = StrongId<TrapTag, std::uint32_t>;
using GiftId = StrongId<GiftTag, std::uint32_t>;

enum class Direction : std::uint8_t {
	North,
	South,
	East,
	West,
};

struct DirectionUtils {
	static constexpr std::array<Direction, 4> ALL_DIRECTIONS{
		Direction::North, Direction::South, Direction::East, Direction::West
	};

	/**
	 * @brief Obtiene el desplazamiento de coordenadas correspondiente a
	 * una dirección.
	 *
	 * @param direction La dirección que se desea convertir.
	 * @return El desplazamiento de coordenadas correspondiente.
	 */
	[[nodiscard]] static math::Coordinate
	offset(const Direction direction) noexcept
	{
		switch (direction) {
		case Direction::North:
			return { 0, -1 };
		case Direction::South:
			return { 0, 1 };
		case Direction::East:
			return { 1, 0 };
		case Direction::West:
			return { -1, 0 };
		}
		return {};
	}

	/**
	 * @brief Devuelve la dirección contraria.
	 */
	[[nodiscard]] static Direction opposite(const Direction direction) noexcept
	{
		switch (direction) {
		case Direction::North:
			return Direction::South;
		case Direction::South:
			return Direction::North;
		case Direction::East:
			return Direction::West;
		case Direction::West:
			return Direction::East;
		}
		return direction;
	}

	/**
	 * @brief Convierte una Direction interna a su equivalente common::Direction del protocolo.
	 *
	 * @param direction Dirección interna a convertir.
	 * @return Dirección del protocolo equivalente; common::DOWN si no se reconoce.
	 */
	static common::Direction
	to_protocol_direction(const Direction direction)
	{
		switch (direction) {
		case Direction::North:
			return common::UP;
		case Direction::South:
			return common::DOWN;
		case Direction::West:
			return common::LEFT;
		case Direction::East:
			return common::RIGHT;
		}
		return common::DOWN;
	}

	/**
	 * @brief Convierte una dirección del protocolo a su equivalente interno.
	 *
	 * @param direction Dirección interna a convertir.
	 * @return Dirección interna equivalente; Direction::South por defecto.
	 */
	static Direction to_domain_direction(const common::Direction direction)
	{
		switch (direction) {
		case common::UP:
			return Direction::North;
		case common::DOWN:
			return Direction::South;
		case common::LEFT:
			return Direction::West;
		case common::RIGHT:
			return Direction::East;
		}
		return Direction::South;
	}
};
} // namespace core

#endif //STARDEW_VALLEY_TYPES_H
