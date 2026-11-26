//
// Created by avril on 19/10/26.
//

#ifndef STARDEW_VALLEY_BED_H
#define STARDEW_VALLEY_BED_H
#include "placeable.h"
#include "server/domain/capabilities/i_sleepable.h"

namespace domain::decoration
{
class Bed : public Placeable, public capabilities::ISleepable {
    public:
	Bed(const core::PlaceableId &id, const core::ItemId &type,
	    const world::MapPosition &position,
	    const math::Coordinate &spawn_position);

	/**
	 * @brief Devuelve la coordenada de aparición asociada a la cama.
	 *
	 * @return Coordenada a la que se mueve el jugador al dormir.
	 */
	[[nodiscard]] math::Coordinate get_spawn_position() const noexcept;

	/**
	 * @brief Devuelve el identificador del jugador dueño de la cama.
	 *
	 * @return Id del dueño; valor por defecto si la cama no fue asignada.
	 */
	[[nodiscard]] core::PlayerId get_owner() const noexcept;

	/**
	 * @brief Indica si la cama ya fue asignada a algún jugador.
	 *
	 * @return true si `assign_owner` fue llamado; false en caso contrario.
	 */
	[[nodiscard]] bool is_assigned() const noexcept;

	/**
	 * @brief Asigna la cama a un jugador al registrarlo en el mundo.
	 *
	 * @param owner Identificador del jugador al que se le asigna la cama.
	 */
	void assign_owner(core::PlayerId owner) noexcept;

	/**
	 * @brief Hace dormir al jugador y lo teletransporta al punto de aparición.
	 *
	 * @param player Jugador que intenta dormir en esta cama.
	 */
	void sleep(player::Player &player) override;

	Bed(const Bed &) = delete;
	Bed &operator=(const Bed &) = delete;

    private:
	math::Coordinate spawn_position_;
	core::PlayerId owner_{};
	bool assigned_{ false };
};
} // namespace domain::decoration

#endif //STARDEW_VALLEY_BED_H
