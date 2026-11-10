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

	[[nodiscard]] math::Coordinate get_spawn_position() const noexcept;
	[[nodiscard]] core::PlayerId get_owner() const noexcept;
	[[nodiscard]] bool is_assigned() const noexcept;

	/**
	 * @brief Asigna la cama a un jugador al registrarlo en el mundo.
	 */
	void assign_owner(core::PlayerId owner) noexcept;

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
