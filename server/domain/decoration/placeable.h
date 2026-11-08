//
// Created by avril on 19/10/26.
//

#ifndef STARDEW_VALLEY_PLACEABLE_H
#define STARDEW_VALLEY_PLACEABLE_H
#include "server/core/types.h"
#include "server/domain/capabilities/i_locatable.h"

namespace domain::decoration
{
class Placeable : public capabilities::ILocatable {
    public:
	Placeable(core::PlaceableId id, core::ItemId type,
		  world::MapPosition position);

	[[nodiscard]] core::PlaceableId get_id() const noexcept;

	[[nodiscard]] core::ItemId get_type() const noexcept;

	[[nodiscard]] world::MapPosition get_position() const noexcept override;

	void set_position(world::MapPosition position) override;

	Placeable(const Placeable &) = delete;
	Placeable &operator=(const Placeable &) = delete;

    private:
	core::PlaceableId id_;
	core::ItemId type_;
	world::MapPosition position_;
};
} // namespace domain::decoration

#endif //STARDEW_VALLEY_PLACEABLE_H
