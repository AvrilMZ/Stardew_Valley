//
// Created by avril on 28/10/26.
//

#ifndef STARDEW_VALLEY_GAME_DATA_LOADER_H
#define STARDEW_VALLEY_GAME_DATA_LOADER_H

#include <string>
#include <string_view>
#include <vector>

#include <toml++/toml.hpp>

#include "server/domain/config/game_data.h"

namespace infrastructure::config
{
/**
 * @brief Carga el contenido fijo del juego.
 *
 * El formato se asume válido.
 */
class TomlGameDataLoader final {
    public:
	TomlGameDataLoader() = default;

	/**
	 * @brief Carga los datos de juego desde la ruta indicada.
	 *
	 * @param path Ruta al archivo TOML de datos.
	 * @return Los datos cargados, con los valores por defecto correspondientes.
	 * @throws toml::parse_error si el archivo no existe o no es válido.
	 */
	[[nodiscard]] domain::config::GameData
	load(const std::string &path) const;

	TomlGameDataLoader(const TomlGameDataLoader &) = delete;
	TomlGameDataLoader &operator=(const TomlGameDataLoader &) = delete;

    private:
	/**
	 * @brief Convierte una entrada de `[[items]]` en un item de dominio.
	 *
	 * @pre `table` debe ser una entrada válida del arreglo `items`.
	 * @param table Tabla TOML con los campos del item.
	 * @return El item construido, aplicando defaults a los campos ausentes.
	 */
	[[nodiscard]] domain::item::Item
	parse_item(const toml::table &table) const;

	/**
	 * @brief Convierte una entrada de `[[crops]]` en una definición de cultivo.
	 *
	 * @pre `table` debe ser una entrada válida del arreglo `crops`.
	 * @param table Tabla TOML con los campos del cultivo.
	 * @return La definición de cultivo resultante.
	 */
	[[nodiscard]] domain::farming::CropDefinition
	parse_crop(const toml::table &table) const;

	/**
	 * @brief Convierte una entrada de `[[animals]]` en una definición de animal.
	 *
	 * @pre `table` debe ser una entrada válida del arreglo `animals`.
	 * @param table Tabla TOML con los campos del animal.
	 * @return La definición de animal resultante.
	 */
	[[nodiscard]] domain::animal::AnimalDefinition
	parse_animal(const toml::table &table) const;

	/**
	 * @brief Convierte una entrada de `[[vendors]]` en un vendedor.
	 *
	 * @pre `table` debe ser una entrada válida del arreglo `vendors`.
	 * @param table Tabla TOML con los campos del vendedor.
	 * @return El vendedor con sus listas de compra y venta ya resueltas.
	 */
	[[nodiscard]] domain::market::Vendor
	parse_vendor(const toml::table &table) const;

	/**
	 * @brief Convierte una entrada de `[[community_sets]]` en un set.
	 *
	 * @pre `table` debe ser una entrada válida del arreglo `community_sets`.
	 * @param table Tabla TOML con los campos del set.
	 * @return El set con sus requisitos y recompensa, si estaban presentes.
	 */
	[[nodiscard]] domain::community::CommunitySet
	parse_community_set(const toml::table &table) const;

	/**
	 * @brief Convierte una entrada de `requirements` en un requisito.
	 *
	 * @pre `table` debe ser una entrada válida del arreglo `requirements`.
	 * @param table Tabla TOML con los campos del requisito.
	 * @return El requisito resultante; un tipo desconocido conserva el default.
	 */
	[[nodiscard]] domain::community::Requirement
	parse_requirement(const toml::table &table) const;

	/**
	 * @brief Convierte la tabla `reward` en una recompensa.
	 *
	 * @pre `table` debe ser la tabla `reward` de un set.
	 * @param table Tabla TOML con los campos de la recompensa.
	 * @return La recompensa resultante; un tipo desconocido conserva el default.
	 */
	[[nodiscard]] domain::community::Reward
	parse_reward(const toml::table &table) const;

	/**
	 * @brief Lee un arreglo de identificadores de item.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla TOML que contiene el arreglo.
	 * @param key Clave del arreglo a leer.
	 * @return Los IDs no vacíos encontrados; vacío si la clave no es un arreglo.
	 */
	[[nodiscard]] std::vector<core::ItemId>
	parse_item_ids(const toml::table &table, std::string_view key) const;

	/**
	 * @brief Traduce el nombre textual de una categoría de item.
	 *
	 * @param value Valor leído del campo `category`.
	 * @return La categoría correspondiente, `Misc` si no se reconoce.
	 */
	[[nodiscard]] domain::item::ItemCategory
	parse_category(std::string_view value) const;

	/**
	 * @brief Traduce el nombre textual de una calidad.
	 *
	 * @param value Valor leído del campo `minQuality`.
	 * @return La calidad correspondiente, `BASE` si no se reconoce.
	 */
	[[nodiscard]] Quality parse_quality(std::string_view value) const;

	/**
	 * @brief Lee un entero TOML y lo convierte a 32 bits.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla donde buscar la clave.
	 * @param key Clave a leer.
	 * @param fallback Valor a devolver si la clave no es un entero.
	 * @return El entero leído o `fallback`.
	 */
	[[nodiscard]] static std::int32_t
	read_int(const toml::table &table, std::string_view key,
		 std::int32_t fallback) noexcept;

	/**
	 * @brief Lee un valor numérico TOML, entero o real.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla donde buscar la clave.
	 * @param key Clave a leer.
	 * @param fallback Valor a devolver si la clave no es numérica.
	 * @return El valor convertido a `double` o `fallback`.
	 */
	[[nodiscard]] static double read_double(const toml::table &table,
						std::string_view key,
						double fallback) noexcept;
};
} // namespace infrastructure::config

#endif //STARDEW_VALLEY_GAME_DATA_LOADER_H
