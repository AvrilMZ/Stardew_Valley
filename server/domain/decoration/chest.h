//
// Created by avril on 28/10/26.
//

#ifndef STARDEW_VALLEY_CHEST_H
#define STARDEW_VALLEY_CHEST_H
#include <cstddef>

#include "placeable.h"
#include "server/domain/capabilities/i_container.h"
#include "server/domain/inventory/inventory.h"

namespace domain::decoration
{
inline constexpr std::size_t CHEST_SLOTS = 30;

class Chest : public Placeable, public capabilities::IContainer {
    public:
	Chest(core::PlaceableId id, world::MapPosition position,
	      std::size_t capacity = CHEST_SLOTS);

	[[nodiscard]] inventory::Inventory &get_inventory() noexcept override;
	[[nodiscard]] const inventory::Inventory &
	get_inventory() const noexcept override;

	Chest(const Chest &) = delete;
	Chest &operator=(const Chest &) = delete;

    private:
	inventory::Inventory inventory_;
};
} // namespace domain::decoration

#endif //STARDEW_VALLEY_CHEST_H
