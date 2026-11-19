#ifndef STARDEW_VALLEY_PLACEABLE_REGISTRY_H
#define STARDEW_VALLEY_PLACEABLE_REGISTRY_H

#include "server/core/types.h"
#include "server/domain/decoration/bed.h"
#include "server/domain/decoration/placeable.h"

#include <memory>
#include <unordered_map>
#include <vector>

namespace domain::world
{
/**
 * @brief Administra los objetos colocables del mundo y las asignaciones
 * de camas a jugadores.
 */
class PlaceableRegistry {
    public:
	/**
	 * @brief Registra un objeto colocable.
	 *
	 * Si el objeto es una cama, también registra su identificador
	 * para facilitar la búsqueda de camas disponibles.
	 *
	 * @param placeable Objeto cuya propiedad se transfiere al registro.
	 * @return true si el objeto fue registrado; false si el puntero
	 * es nulo o ya existe un objeto con el mismo identificador.
	 */
	[[nodiscard]] bool
	add(std::unique_ptr<decoration::Placeable> placeable);

	/**
	 * @brief Busca un objeto colocable por su identificador.
	 *
	 * @param id Identificador del objeto.
	 * @return Puntero constante al objeto o nullptr si no existe.
	 */
	[[nodiscard]] decoration::Placeable *
	find(core::PlaceableId id) noexcept;
	[[nodiscard]] const decoration::Placeable *
	find(core::PlaceableId id) const noexcept;

	/**
	 * @brief Obtiene la cantidad de objetos colocables registrados.
	 *
	 * @return Cantidad de objetos registrados.
	 */
	[[nodiscard]] std::size_t placeable_count() const noexcept;

	/**
	 * @brief Obtiene la cantidad de camas registradas.
	 *
	 * @return Cantidad de camas registradas.
	 */
	[[nodiscard]] std::size_t bed_count() const noexcept;

	/**
	 * @brief Obtiene todos los objetos colocables registrados.
	 *
	 * @return Vector de punteros constantes a los objetos registrados.
	 * Los punteros no transfieren la propiedad de los objetos.
	 */
	[[nodiscard]] std::vector<const decoration::Placeable *>
	get_all() const;

	/**
	 * @brief Elimina un objeto colocable del registro.
	 *
	 * Si el objeto es una cama, también elimina su identificador del
	 * registro de camas y cualquier asignación asociada a ella.
	 *
	 * @param id Identificador del objeto que se desea eliminar.
	 * @return true si el objeto fue eliminado; false si no existe.
	 */
	[[nodiscard]] bool remove(core::PlaceableId id) noexcept;

	/**
	 * @brief Asigna una cama a un jugador.
	 *
	 * La asignación falla si el identificador no corresponde a una
	 * cama o si esta ya pertenece a otro jugador.
	 *
	 * @param player_id Identificador del jugador.
	 * @param bed_id Identificador de la cama.
	 * @return true si la asignación se realizó correctamente;
	 * false si no se cumplen las condiciones necesarias.
	 */
	[[nodiscard]] bool assign_bed(core::PlayerId player_id,
				      core::PlaceableId bed_id);

	/**
	 * @brief Asigna al jugador una cama que se encuentre disponible.
	 *
	 * Si el jugador ya tiene una cama asignada, no realiza cambios.
	 * En caso contrario, busca la primera cama sin asignar y se la
	 * asigna.
	 *
	 * @param player_id Identificador del jugador.
	 * @return true si el jugador tiene una cama asignada al finalizar;
	 * false si no hay camas disponibles.
	 */
	[[nodiscard]] bool assign_available_bed(core::PlayerId player_id);

	/**
	 * @brief Busca la cama asignada a un jugador.
	 *
	 * @param player_id Identificador del jugador.
	 * @return Puntero modificable a la cama asignada o nullptr si
	 * el jugador no tiene una asignación registrada.
	 */
	[[nodiscard]] decoration::Bed *
	find_bed(core::PlayerId player_id) noexcept;
	[[nodiscard]] const decoration::Bed *
	find_bed(core::PlayerId player_id) const noexcept;

    private:
	std::unordered_map<core::PlaceableId,
			   std::unique_ptr<decoration::Placeable> >
		placeables_;
	std::vector<core::PlaceableId> bed_ids_;
	std::unordered_map<core::PlayerId, core::PlaceableId> bed_of_player_;
};
} // namespace domain::world

#endif // STARDEW_VALLEY_PLACEABLE_REGISTRY_H
