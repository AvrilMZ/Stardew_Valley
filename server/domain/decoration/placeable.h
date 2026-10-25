//
// Created by avril on 19/10/26.
//

#ifndef STARDEW_VALLEY_PLACEABLE_H
#define STARDEW_VALLEY_PLACEABLE_H
#include "server/domain/capabilities/i_locatable.h"
#include "server/domain/decoration/placeable_type_id.h"

namespace domain::decoration
{
class Placeable : public capabilities::ILocatable {
public:
	Placeable(core::PlaceableId id, PlaceableTypeId type, world::MapPosition position);

	[[nodiscard]] core::PlaceableId get_id() const noexcept;

	[[nodiscard]] PlaceableTypeId get_type() const noexcept;

	[[nodiscard]] world::MapPosition get_position() const noexcept override;

	void set_position(world::MapPosition position) override;

private:
	core::PlaceableId id_;
	PlaceableTypeId type_;
	world::MapPosition position_;
};
} // namespace domain::decoration

#endif //STARDEW_VALLEY_PLACEABLE_H
