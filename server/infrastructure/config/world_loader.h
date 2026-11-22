#ifndef STARDEW_VALLEY_WORLD_LOADER_H
#define STARDEW_VALLEY_WORLD_LOADER_H

#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include <toml++/toml.hpp>

#include "server/core/types.h"
#include "../../domain/world/map/map.h"
#include "server/domain/world/world.h"

namespace infrastructure::config
{
/**
 * @brief Error producido al cargar o validar un mapa del editor.
 */
class WorldLoadError final : public std::runtime_error {
    public:
	explicit WorldLoadError(const std::string &message)
		: std::runtime_error(message)
	{
	}
};

/**
 * @brief Carga un mundo desde el TOML que genera el editor.
 */
class TomlWorldLoader final {
    public:
	TomlWorldLoader() = default;

	/**
	 * @throws WorldLoadError si el archivo no existe, no es TOML válido.
	 */
	void load(domain::world::World &world, const std::string &path) const;

	/**
	 * @brief Arma el mundo a partir de un TOML ya leído.
	 * El path solo se usa para los mensajes de error.
	 */
	void load(domain::world::World &world, const toml::table &root,
		  const std::string &path) const;

	TomlWorldLoader(const TomlWorldLoader &) = delete;
	TomlWorldLoader &operator=(const TomlWorldLoader &) = delete;

    private:
	struct ParsedTile {
		math::Coordinate coordinate{};
		domain::world::Tile tile{};
	};

	struct PendingBed {
		domain::world::MapElement element;
		std::string context;
	};

	struct HomeSpec {
		const toml::table *table;
		std::string name;
		std::string context;
	};

	struct MapSpec {
		core::MapId id;
		std::string name;
		domain::world::MapType type;
		std::string context;
		int cavern_level{ 0 };
	};

	[[noreturn]] void fail(const std::string &path,
			       std::string_view context,
			       const std::string &message) const;

	const toml::table &require_table(const toml::table &table,
					 std::string_view key,
					 const std::string &path,
					 std::string_view context) const;

	const toml::array &require_array(const toml::table &table,
					 std::string_view key,
					 const std::string &path,
					 std::string_view context) const;

	std::string require_string(const toml::table &table,
				   std::string_view key,
				   const std::string &path,
				   std::string_view context,
				   bool allow_empty = false) const;

	int require_int(const toml::table &table, std::string_view key,
			const std::string &path,
			std::string_view context) const;

	int optional_int(const toml::table &table, std::string_view key,
			 const std::string &path, std::string_view context,
			 int fallback) const;

	bool optional_bool(const toml::table &table, std::string_view key,
			   const std::string &path, std::string_view context,
			   bool fallback) const;

	TileProperties parse_properties(const toml::table &table,
					const std::string &path,
					std::string_view context) const;

	ParsedTile parse_tile(const toml::table &table, const std::string &path,
			      std::string_view context) const;

	void parse_cells(const toml::table &table, const std::string &path,
			 std::string_view context,
			 domain::world::Map &map) const;

	[[nodiscard]] math::Coordinate
	require_coordinate(const toml::table &table, const std::string &path,
			   std::string_view context, int width,
			   int height) const;

	domain::world::MapElementType
	parse_entity_type(std::string_view value, const std::string &path,
			  std::string_view context) const;

	core::MapId resolve_portal_target(
		std::string_view destination_map, int destination_level,
		int destination_cabin,
		const std::unordered_map<std::string, core::MapId> &map_ids,
		const std::string &path, std::string_view context) const;

	void parse_portals(
		const toml::table &table, const std::string &path,
		std::string_view context,
		const std::unordered_map<std::string, core::MapId> &map_ids,
		domain::world::Map &map) const;

	void parse_spawn_zones(const toml::table &table,
			       const std::string &path,
			       std::string_view context,
			       domain::world::Map &map) const;

	std::optional<math::Coordinate>
	find_bed_spawn(const domain::world::Map &map,
		       const domain::world::MapElement &bed) const noexcept;

	std::unique_ptr<domain::world::Map>
	parse_map(const toml::table &table, const MapSpec &spec,
		  const std::string &path,
		  const std::unordered_map<std::string, core::MapId> &map_ids,
		  core::PlaceableId &next_placeable_id) const;

	[[nodiscard]] static std::string to_lower(std::string_view value);
};
} // namespace infrastructure::config

#endif // STARDEW_VALLEY_WORLD_LOADER_H
