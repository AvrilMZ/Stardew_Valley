//
// Created by avril on 2/11/26.
//

#ifndef STARDEW_VALLEY_CROP_REGISTRY_H
#define STARDEW_VALLEY_CROP_REGISTRY_H

#include "server/application/item/item_registry.h"
#include "server/domain/farming/crop.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace application::farming
{
/**
 * @brief Registro de cultivos disponibles en el juego.
 *
 * Almacena los datos de cada cultivo y permite buscarlos mediante
 * su identificador, la semilla que lo produce o el producto que
 * se obtiene al cosecharlo.
 */
class CropRegistry final {
    public:
	CropRegistry(std::vector<domain::farming::CropDefinition> crops,
		     const item::ItemRegistry &items);

	/**
	 * @brief Busca un cultivo mediante su identificador.
	 *
	 * @param id Identificador del cultivo que se desea buscar.
	 * @return Un puntero constante al cultivo si existe, o nullptr si no
	 * se encuentra.
	 */
	[[nodiscard]] const domain::farming::CropDefinition *
	find_by_id(std::string_view id) const noexcept;

	/**
	 * @brief Busca el cultivo que produce una semilla.
	 *
	 * @param seed_id Identificador del objeto correspondiente a la semilla.
	 * @return Un puntero constante al cultivo que produce esa semilla, o
	 * nullptr si no existe un cultivo asociado.
	 */
	[[nodiscard]] const domain::farming::CropDefinition *
	find_by_seed(const core::ItemId &seed_id) const noexcept;

	/**
	 * @brief Busca el cultivo que produce un item cosechado.
	 *
	 * @param product_id Identificador del objeto obtenido al cosechar.
	 * @return Un puntero constante al cultivo que produce ese objeto, o
	 * nullptr si no existe un cultivo asociado.
	 */
	[[nodiscard]] const domain::farming::CropDefinition *
	find_by_product(const core::ItemId &product_id) const noexcept;

	/**
	 * @brief Obtiene la cantidad de cultivos registrados.
	 *
	 * @return Número de cultivos almacenados en el registro.
	 */
	[[nodiscard]] std::size_t size() const noexcept;

	CropRegistry(const CropRegistry &) = delete;
	CropRegistry &operator=(const CropRegistry &) = delete;

    private:
	std::unordered_map<std::string, domain::farming::CropDefinition> crops_;
	std::unordered_map<core::ItemId, std::string> seed_to_crop_;
	std::unordered_map<core::ItemId, std::string> product_to_crop_;

	/**
	 * @brief Valida la configuración y las referencias de un cultivo.
	 *
	 * @param crop Cultivo cuyos datos se desean validar.
	 * @param items Registro de objetos utilizado para comprobar las
	 * referencias del cultivo.
	 * @throws std::invalid_argument Si alguno de los datos o las
	 * referencias del cultivo no cumple las condiciones esperadas.
	 */
	static void validate_crop(const domain::farming::CropDefinition &crop,
			   const item::ItemRegistry &items);
};
} // namespace application::farming

#endif // STARDEW_VALLEY_CROP_REGISTRY_H
