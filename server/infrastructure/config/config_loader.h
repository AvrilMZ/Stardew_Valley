//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_CONFIG_LOADER_H
#define STARDEW_VALLEY_CONFIG_LOADER_H

#include "server/domain/config/game_config.h"

#include <string>
#include <string_view>

#include <toml++/toml.hpp>

namespace infrastructure::config
{
/**
 * @brief Implementación de la configuración del juego.
 *
 * El archivo se asume válido.
 */
class TomlConfigLoader final {
    public:
	TomlConfigLoader() = default;

	/**
	 * @brief Carga la configuración desde la ruta indicada.
	 *
	 * @param path Ruta al archivo TOML de configuración.
	 * @return La configuración cargada, con defaults en las secciones ausentes.
	 * @throws toml::parse_error si el archivo no existe o no es válido.
	 */
	[[nodiscard]] domain::config::GameConfig
	load(const std::string &path) const;

	TomlConfigLoader(const TomlConfigLoader &) = delete;
	TomlConfigLoader &operator=(const TomlConfigLoader &) = delete;

    private:
	/**
	 * @brief Interpreta el valor textual de `game.day_speed`.
	 *
	 * @param table Tabla TOML de la sección [game].
	 * @return La velocidad de día correspondiente, `Medium` por defecto.
	 */
	static domain::config::DaySpeed
	read_day_speed(const toml::table &table);

	/**
	 * @brief Carga una categoría de precios en la tabla destino.
	 *
	 * @param prices Tabla TOML de la sección [prices].
	 * @param category Nombre de la subcategoría.
	 * @param target Tabla de precios a completar.
	 */
	static void load_prices(const toml::table &prices,
				std::string_view category,
				domain::config::GameConfig::PriceTable &target);

	/**
	 * @brief Lee la sección [player] y actualiza los valores del jugador.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla TOML de la sección [player].
	 * @param config Configuración destino.
	 */
	static void parse_player(const toml::table &table,
				 domain::config::GameConfig &config);

	/**
	 * @brief Lee la sección [game] y actualiza los parámetros globales.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla TOML de la sección [game].
	 * @param config Configuración destino.
	 */
	static void parse_game(const toml::table &table,
			       domain::config::GameConfig &config);

	/**
	 * @brief Ajusta la duración real del día según la velocidad elegida.
	 *
	 * @pre `config.game.day_speed` ya debe estar resuelto por parse_game().
	 * @param table Tabla TOML de la sección [time].
	 * @param config Configuración destino.
	 */
	static void parse_time(const toml::table &table,
			       domain::config::GameConfig &config);

	/**
	 * @brief Lee las seis categorías de la sección [prices].
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla TOML de la sección [prices].
	 * @param config Configuración destino.
	 */
	static void parse_prices(const toml::table &table,
				 domain::config::GameConfig &config);

	/**
	 * @brief Lee la sección [mining] y sus subtablas de minerales.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla TOML de la sección [mining].
	 * @param config Configuración destino.
	 */
	static void parse_mining(const toml::table &table,
				 domain::config::GameConfig &config);

	/**
	 * @brief Lee la sección [enemies], incluidos `skull` y `frenzy`.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla TOML de la sección [enemies].
	 * @param config Configuración destino.
	 */
	static void parse_enemies(const toml::table &table,
				  domain::config::GameConfig &config);

	/**
	 * @brief Lee la sección [enemy_ai].
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla TOML de la sección [enemy_ai].
	 * @param config Configuración destino.
	 */
	static void parse_enemy_ai(const toml::table &table,
				   domain::config::GameConfig &config);

	/**
	 * @brief Lee la sección [combat].
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla TOML de la sección [combat].
	 * @param config Configuración destino.
	 */
	static void parse_combat(const toml::table &table,
				 domain::config::GameConfig &config);

	/**
	 * @brief Lee la sección [dungeon], incluidos los cofres.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla TOML de la sección [dungeon].
	 * @param config Configuración destino.
	 */
	static void parse_dungeon(const toml::table &table,
				  domain::config::GameConfig &config);

	/**
	 * @brief Lee la sección [traps] de estadísticas de trampas.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla TOML de la sección [traps].
	 * @param config Configuración destino.
	 */
	static void parse_traps(const toml::table &table,
				domain::config::GameConfig &config);

	/**
	 * @brief Lee la tabla [quality_multipliers].
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla TOML de la sección [quality_multipliers].
	 * @param config Configuración destino.
	 */
	static void
	parse_quality_multipliers(const toml::table &table,
				  domain::config::GameConfig &config);

	/**
	 * @brief Lee la sección [animals].
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla TOML de la sección [animals].
	 * @param config Configuración destino.
	 */
	static void parse_animals(const toml::table &table,
				  domain::config::GameConfig &config);

	/**
	 * @brief Lee la sección [market].
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla TOML de la sección [market].
	 * @param config Configuración destino.
	 */
	static void parse_market(const toml::table &table,
				 domain::config::GameConfig &config);

	/**
	 * @brief Lee la sección [community_center].
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla TOML de la sección [community_center].
	 * @param config Configuración destino.
	 */
	static void parse_community_center(const toml::table &table,
					   domain::config::GameConfig &config);
};
} // namespace infrastructure::config

#endif //STARDEW_VALLEY_CONFIG_LOADER_H
