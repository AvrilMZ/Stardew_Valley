//
// Created by avril on 28/10/26.
//

#ifndef STARDEW_VALLEY_I_CONTAINER_H
#define STARDEW_VALLEY_I_CONTAINER_H

#include "server/domain/inventory/inventory.h"

namespace domain::capabilities
{
class IContainer {
    public:
	virtual ~IContainer() = default;

	/**
	 * @return El inventario de la entidad.
	 */
	[[nodiscard]] virtual inventory::Inventory &
	get_inventory() noexcept = 0;

	/**
	 * @return El inventario de la entidad, en modo sólo lectura.
	 */
	[[nodiscard]] virtual const inventory::Inventory &
	get_inventory() const noexcept = 0;
};
} // namespace domain::capabilities

#endif //STARDEW_VALLEY_I_CONTAINER_H
