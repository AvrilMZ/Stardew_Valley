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
 * @brief Carga el contenido fijo del juego desde un archivo TOML.
 */
class TomlGameDataLoader final {
    public:
	TomlGameDataLoader() = default;

	/**
	 * @throws ConfigError si el archivo no existe, no es válido o declara
	 * datos inconsistentes.
	 */
	[[nodiscard]] domain::config::GameData
	load(const std::string &path) const;

	TomlGameDataLoader(const TomlGameDataLoader &) = delete;
	TomlGameDataLoader &operator=(const TomlGameDataLoader &) = delete;

    private:
	[[nodiscard]] domain::item::Item
	parse_item(const toml::table &table, const std::string &path) const;

	[[nodiscard]] domain::config::Crop
	parse_crop(const toml::table &table, const std::string &path) const;

	[[nodiscard]] domain::config::Animal
	parse_animal(const toml::table &table, const std::string &path) const;

	[[nodiscard]] domain::market::Vendor
	parse_vendor(const toml::table &table, const std::string &path,
		     const std::vector<domain::item::Item> &items) const;

	[[nodiscard]] std::vector<core::ItemId>
	parse_item_ids(const toml::table &table, std::string_view key,
		       const std::string &path, std::string_view context,
		       const std::vector<domain::item::Item> &items) const;

	[[nodiscard]] domain::item::ItemCategory
	parse_category(std::string_view value, const std::string &path) const;

	[[nodiscard]] std::string require_string(const toml::table &table,
						 std::string_view key,
						 const std::string &path,
						 std::string_view context) const;
};
} // namespace infrastructure::config

#endif //STARDEW_VALLEY_GAME_DATA_LOADER_H
