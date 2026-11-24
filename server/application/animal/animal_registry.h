//
// Catálogo de animales declarados en el contenido del juego.
//

#ifndef STARDEW_VALLEY_ANIMAL_REGISTRY_H
#define STARDEW_VALLEY_ANIMAL_REGISTRY_H

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "server/application/item/item_registry.h"
#include "server/core/types.h"
#include "server/domain/animal/animal.h"
#include "server/domain/config/game_config.h"

namespace application::animal
{
class AnimalRegistry final {
    public:
	AnimalRegistry(std::vector<domain::animal::AnimalDefinition> animals,
		       const item::ItemRegistry &items,
		       const domain::config::GameConfig &config);

	/**
	 * @brief Busca una especie por su identificador.
	 *
	 * @param id Identificador de la especie.
	 * @return Definición encontrada o nullptr.
	 */
	[[nodiscard]] const domain::animal::AnimalDefinition *
	find(const core::AnimalId &id) const noexcept;

	/**
	 * @brief Busca una especie por su identificador textual.
	 *
	 * @param id Texto identificador de la especie.
	 * @return Definición encontrada o nullptr.
	 */
	[[nodiscard]] const domain::animal::AnimalDefinition *
	find_by_id(std::string_view id) const noexcept;

	/**
	 * @brief Busca la especie que consume un objeto.
	 *
	 * @param item_id Identificador del objeto.
	 * @return Definición encontrada o nullptr.
	 */
	[[nodiscard]] const domain::animal::AnimalDefinition *
	find_by_item(const core::ItemId &item_id) const noexcept;

	/**
	 * @brief Busca la especie que produce un objeto.
	 *
	 * @param product_id Identificador del producto.
	 * @return Definición encontrada o nullptr.
	 */
	[[nodiscard]] const domain::animal::AnimalDefinition *
	find_by_product(const core::ItemId &product_id) const noexcept;

	/** @brief Obtiene todas las definiciones registradas. */
	[[nodiscard]] const std::vector<domain::animal::AnimalDefinition> &
	all() const noexcept;

	/** @brief Obtiene la cantidad de especies registradas. */
	[[nodiscard]] std::size_t size() const noexcept;

	AnimalRegistry(const AnimalRegistry &) = delete;
	AnimalRegistry &operator=(const AnimalRegistry &) = delete;

    private:
	std::vector<domain::animal::AnimalDefinition> animals_;
	std::unordered_map<core::AnimalId, std::size_t> index_by_species_;
	std::unordered_map<core::ItemId, std::size_t> index_by_item_;
	std::unordered_map<core::ItemId, std::size_t> index_by_product_;

	/**
	 * @brief Obtiene los días de producción de la definición o de la config.
	 *
	 * @param animal Definición leída de los datos del juego.
	 * @param config Configuración con el valor de respaldo.
	 * @return Días entre producciones.
	 */
	std::uint32_t
	resolve_production_days(const domain::animal::AnimalDefinition &animal,
				const domain::config::GameConfig &config);

	/**
	 * @brief Obtiene el tope por granja de la definición o de la config.
	 *
	 * @param animal Definición leída de los datos del juego.
	 * @param config Configuración con el valor de respaldo.
	 * @return Cantidad máxima de animales de la especie.
	 */
	std::uint32_t
	resolve_max_per_farm(const domain::animal::AnimalDefinition &animal,
			     const domain::config::GameConfig &config);
};

} // namespace application::animal

#endif // STARDEW_VALLEY_ANIMAL_REGISTRY_H