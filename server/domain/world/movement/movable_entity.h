//
// Created by avrilmz on 11/19/26.
//

#ifndef STARDEW_VALLEY_MOVABLE_ENTITY_H
#define STARDEW_VALLEY_MOVABLE_ENTITY_H
#include "server/domain/capabilities/i_locatable.h"
#include "server/domain/world/movement/movement_state.h"

namespace domain::world
{
/**
 * @brief Entidad que ocupa una posición en el mapa y puede desplazarse.
 *
 * Guarda la posición en tiles y la posición exacta en unidades del mundo.
 * El tile (`position.coordinate`) es el que la entidad ocupa en su mayor
 * parte: cambia al pasar la mitad del siguiente, y no queda desactualizado
 * si la entidad se detiene entre dos tiles.
 *
 * No decide colisiones ni velocidades: cada servicio actualiza el
 * movimiento según el contexto de su mapa.
 */
class MovableEntity : public capabilities::ILocatable {
    public:
	MovableEntity() noexcept = default;
	explicit MovableEntity(MapPosition position) noexcept;

	~MovableEntity() override = default;
	MovableEntity(const MovableEntity &) = delete;
	MovableEntity &operator=(const MovableEntity &) = delete;
	MovableEntity(MovableEntity &&) noexcept = default;
	MovableEntity &operator=(MovableEntity &&) noexcept = default;

	/**
	 * @brief Obtiene el mapa y el tile que la entidad ocupa en su mayor parte.
	 */
	[[nodiscard]] MapPosition get_position() const noexcept override;

	/**
	 * @brief Sitúa a la entidad exactamente sobre un tile.
	 */
	void set_position(MapPosition position) override;

	/**
	 * @brief Obtiene la posición exacta en unidades del mundo.
	 */
	[[nodiscard]] math::Coordinate get_units() const noexcept;

	/**
	 * @brief Tile que ocupa una posición exacta.
	 */
	[[nodiscard]] static math::Coordinate
	tile_of(math::Coordinate units) noexcept;

	/**
	 * @brief Mueve a la entidad a una posición exacta del mismo mapa.
	 *
	 * El tile sólo se actualiza si la posición exacta coincide con el
	 * comienzo de un tile.
	 */
	void set_units(math::Coordinate units) noexcept;

	/**
	 * @brief Obtiene el estado de movimiento actual.
	 */
	[[nodiscard]] const MovementState &get_movement() const noexcept;

	/**
	 * @brief Obtiene la dirección hacia la que mira la entidad.
	 */
	[[nodiscard]] core::Direction get_direction() const noexcept;

	/**
	 * @brief Marca si la entidad está en movimiento.
	 */
	void set_moving(bool moving) noexcept;

	/**
	 * @brief Establece la dirección de movimiento.
	 */
	void set_direction(core::Direction direction) noexcept;

    private:
	MapPosition position_{};
	math::Coordinate units_{};
	MovementState movement_{};
};
} // namespace domain::world

#endif //STARDEW_VALLEY_MOVABLE_ENTITY_H
