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

	[[nodiscard]] domain::farming::CropDefinition
	parse_crop(const toml::table &table, const std::string &path) const;

	[[nodiscard]] domain::animal::AnimalDefinition
	parse_animal(const toml::table &table, const std::string &path) const;

	[[nodiscard]] domain::market::Vendor
	parse_vendor(const toml::table &table, const std::string &path,
		     const std::vector<domain::item::Item> &items) const;

	[[nodiscard]] domain::community::CommunitySet
	parse_community_set(const toml::table &table, const std::string &path,
			    const std::vector<domain::item::Item> &items) const;

	[[nodiscard]] domain::community::Requirement
	parse_requirement(const toml::table &table, const std::string &path,
			  std::string_view context,
			  const std::vector<domain::item::Item> &items) const;

	[[nodiscard]] domain::community::Reward
	parse_reward(const toml::table &table, const std::string &path,
		     std::string_view context,
		     const std::vector<domain::item::Item> &items) const;

	[[nodiscard]] std::vector<core::ItemId>
	parse_item_ids(const toml::table &table, std::string_view key,
		       const std::string &path, std::string_view context,
		       const std::vector<domain::item::Item> &items) const;

	[[nodiscard]] domain::item::ItemCategory
	parse_category(std::string_view value, const std::string &path) const;

	[[nodiscard]] Quality parse_quality(std::string_view value,
					    const std::string &path,
					    std::string_view context) const;

	[[nodiscard]] static std::int32_t
	read_int(const toml::table &table, std::string_view key,
		 std::int32_t fallback) noexcept;

	[[nodiscard]] static double read_double(const toml::table &table,
						std::string_view key,
						double fallback) noexcept;

	static void
	require_known_item(const core::ItemId &item_id,
			   const std::vector<domain::item::Item> &items,
			   const std::string &path,
			   std::string_view context);

	[[nodiscard]] std::string require_string(const toml::table &table,
						 std::string_view key,
						 const std::string &path,
						 std::string_view context) const;
};
} // namespace infrastructure::config

#endif //STARDEW_VALLEY_GAME_DATA_LOADER_H
