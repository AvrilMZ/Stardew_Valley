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

	/**
	 * @brief Devuelve el identificador único de la instancia colocable.
	 *
	 * @return Id de la instancia.
	 */
	[[nodiscard]] core::PlaceableId get_id() const noexcept;

	/**
	 * @brief Devuelve el identificador de tipo del objeto.
	 *
	 * @return Id del tipo de ítem asociado.
	 */
	[[nodiscard]] core::ItemId get_type() const noexcept;

	/**
	 * @brief Devuelve la posición actual del objeto en el mundo.
	 *
	 * @return Copia de la posición almacenada.
	 */
	[[nodiscard]] world::MapPosition get_position() const noexcept override;

	/**
	 * @brief Actualiza la posición del objeto en el mundo.
	 *
	 * @param position Nueva posición a asignar.
	 */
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
