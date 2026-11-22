#include "server/infrastructure/config/world_loader.h"

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "server/domain/decoration/bed.h"
#include "../../../../server/domain/world/map/map.h"
#include "server/domain/world/world.h"
#include "tests/server/support/test_character.h"

using domain::world::Map;
using domain::world::MapElementType;
using domain::world::MapType;
using domain::world::World;
using infrastructure::config::TomlWorldLoader;
using infrastructure::config::WorldLoadError;

namespace
{
class TempWorld {
    public:
	TempWorld(std::string filename, const std::string &contents)
		: path_(std::filesystem::path{ testing::TempDir() } /
			std::move(filename))
	{
		std::ofstream file{ path_ };
		if (!file) {
			throw std::runtime_error{
				"No se pudo crear el archivo temporal"
			};
		}
		file << contents;
	}

	~TempWorld()
	{
		std::error_code error;
		std::filesystem::remove(path_, error);
	}

	TempWorld(const TempWorld &) = delete;
	TempWorld &operator=(const TempWorld &) = delete;

	[[nodiscard]] std::string path() const
	{
		return path_.string();
	}

    private:
	std::filesystem::path path_;
};

/*
* Genera una entrada de tile con el formato nuevo del editor. `asset_id`
* identifica la hoja visual. `with_collision` se conserva en la firma para
* no cambiar todas las llamadas, pero el servidor ya no usa colisiones por
* rectángulo: la ocupación llega en `cells`.
*/
std::string tile_block(const std::string &prefix, const std::string &array,
		       const std::string &layer, const int x, const int y,
		       const int width = 16, const int height = 16,
		       const int asset_id = 1,
		       const bool /*with_collision*/ = true,
		       const bool walkable = true, const bool tillable = true,
		       const bool plantable = true,
		       const bool interactable = false,
		       const bool with_properties = true,
		       const int sprite_x = 0, const int sprite_y = 0)
{
	std::ostringstream out;
	out << "[[" << prefix << "." << array << "]]\n"
	    << "x = " << x << "\n"
	    << "y = " << y << "\n"
	    << "asset_path = \"test.png\"\n"
	    << "asset_id = " << asset_id << "\n"
	    << "layer = \"" << layer << "\"\n"
	    << "sprite_x = " << sprite_x << "\n"
	    << "sprite_y = " << sprite_y << "\n"
	    << "sprite_width = " << width << "\n"
	    << "sprite_height = " << height << "\n";
	if (with_properties) {
		out << "walkable = " << (walkable ? "true" : "false") << "\n"
		    << "tillable = " << (tillable ? "true" : "false") << "\n"
		    << "plantable = " << (plantable ? "true" : "false")
		    << "\n"
		    << "interactable = "
		    << (interactable ? "true" : "false") << "\n"
		    << "spawn_zone = false\nmineral_zone = false\n";
	}
	return out.str();
}

std::string cell_block(const std::string &prefix, const int x, const int y,
		       const bool walkable = false,
		       const bool interactable = false,
		       const std::string &owner = "EntityCell",
		       const int owner_id = 0,
		       const std::string &entity_type = "Generic",
		       const bool tillable = false,
		       const bool plantable = false,
		       const bool spawn_zone = false,
		       const bool mineral_zone = false)
{
	std::ostringstream out;
	out << "[[" << prefix << ".cells]]\n"
	    << "x = " << x << "\n"
	    << "y = " << y << "\n"
	    << "offset_x = 0\noffset_y = 0\n"
	    << "width = 16\nheight = 16\n"
	    << "owner = \"" << owner << "\"\n"
	    << "owner_id = " << owner_id << "\n"
	    << "entity_type = \"" << entity_type << "\"\n"
	    << "npc_name = \"\"\nis_main = true\n"
	    << "walkable = " << (walkable ? "true" : "false") << "\n"
	    << "tillable = " << (tillable ? "true" : "false") << "\n"
	    << "plantable = " << (plantable ? "true" : "false") << "\n"
	    << "interactable = " << (interactable ? "true" : "false")
	    << "\n"
	    << "spawn_zone = " << (spawn_zone ? "true" : "false") << "\n"
	    << "mineral_zone = " << (mineral_zone ? "true" : "false") << "\n";
	return out.str();
}

std::string entity_block(const std::string &prefix, const int x, const int y,
			 const std::string &type, const int width = 16,
			 const int height = 16, const int asset_id = 4,
			 const bool /*with_collision*/ = true)
{
	return tile_block(prefix, "entities", "Entity", x, y, width, height,
			  asset_id, false, true, true, true, false, false) +
	       "type = \"" + type + "\"\n";
}

std::string portal_block(const std::string &prefix, const int x, const int y,
			 const std::string &target_map, const int target_x,
			 const int target_y)
{
	std::ostringstream out;
	out << entity_block(prefix, x, y, "Portal", 16, 16, 1, false)
	    << "target_map = \"" << target_map << "\"\n"
	    << "target_x = " << target_x << "\n"
	    << "target_y = " << target_y << "\n";
	return out.str();
}

std::string editor_portal_block(const std::string &prefix, const int x,
				const int y, const std::string &destination_map,
				const int destination_level,
				const int destination_x,
				const int destination_y,
				const int destination_cabin = -1)
{
	std::ostringstream out;
	out << "[[" << prefix << ".portals]]\n"
	    << "x = " << x << "\n"
	    << "y = " << y << "\n"
	    << "destination_map = \"" << destination_map << "\"\n"
	    << "destination_level = " << destination_level << "\n"
	    << "destination_cabin = " << destination_cabin << "\n"
	    << "destination_x = " << destination_x << "\n"
	    << "destination_y = " << destination_y << "\n";
	return out.str();
}

std::string wall_block(const std::string &prefix, const int x, const int y,
		       const int width = 16, const int height = 16)
{
	return tile_block(prefix, "walls", "Wall", x, y, width, height, 2,
			  false, false);
}

std::string npc_block(const std::string &prefix, const int x, const int y,
		      const std::string &name, const int width = 16,
		      const int height = 32)
{
	return tile_block(prefix, "npcs", "NPC", x, y, width, height, 9,
			  false) +
	       "name = \"" + name + "\"\n";
}

std::string overlay_block(const std::string &prefix, const int x, const int y)
{
	return tile_block(prefix, "overlays", "Overlay", x, y);
}

std::string spawn_zone_block(const std::string &prefix, const int x,
			     const int y, const int width, const int height,
			     const std::string &type)
{
	std::ostringstream out;
	out << "[[" << prefix << ".spawn_zones]]\n"
	    << "x = " << x << "\n"
	    << "y = " << y << "\n"
	    << "width = " << width << "\n"
	    << "height = " << height << "\n"
	    << "type = \"" << type << "\"\n";
	return out.str();
}

std::string map_body(const std::string &prefix, const int width,
		     const int height,
		     const std::vector<std::string> &walls = {},
		     const std::vector<std::string> &entities = {},
		     const std::vector<std::string> &overlays = {},
		     const std::vector<std::string> &portals = {},
		     const std::vector<std::string> &npcs = {},
		     const std::vector<std::string> &spawn_zones = {},
		     const std::vector<std::string> &cells = {})
{
	std::ostringstream out;
	out << "width = " << width << "\n"
	    << "height = " << height << "\n";
	if (overlays.empty()) {
		out << "overlays = []\n";
	}
	if (walls.empty()) {
		out << "walls = []\n";
	}
	if (entities.empty()) {
		out << "entities = []\n";
	}
	if (npcs.empty()) {
		out << "npcs = []\n";
	}
	if (portals.empty()) {
		out << "portals = []\n";
	}
	if (spawn_zones.empty()) {
		out << "spawn_zones = []\n";
	}
	if (cells.empty()) {
		out << "cells = []\n";
	}

	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			out << tile_block(prefix, "tiles", "Ground", x, y);
		}
	}
	for (const std::string &overlay : overlays) {
		out << overlay;
	}
	for (const std::string &wall : walls) {
		out << wall;
	}
	for (const std::string &entity : entities) {
		out << entity;
	}
	for (const std::string &npc : npcs) {
		out << npc;
	}
	for (const std::string &portal : portals) {
		out << portal;
	}
	for (const std::string &zone : spawn_zones) {
		out << zone;
	}
	for (const std::string &cell : cells) {
		out << cell;
	}
	return out.str();
}

struct WorldFixture {
	int farm_width{ 5 };
	int farm_height{ 5 };
	int home_width{ 5 };
	int home_height{ 5 };
	int town_width{ 5 };
	int town_height{ 5 };
	int cavern_width{ 3 };
	int cavern_height{ 3 };
	int cavern_levels{ 2 };
	int cavern_number_offset{ 0 };
	int version{ 1 };
	std::string name{ "Mimundo" };
	bool include_world{ true };
	bool use_home_interiors{ false };
	bool also_legacy_home{ false };
	int home_interior_count{ 1 };
	std::optional<int> max_players{ 1 };
	std::vector<std::string> farm_walls;
	std::vector<std::string> farm_entities{ entity_block("farm", 1, 1,
							     "Cabin") };
	std::vector<std::string> farm_overlays;
	std::vector<std::string> farm_portals;
	std::vector<std::string> farm_npcs;
	std::vector<std::string> farm_cells;
	std::vector<std::string> home_walls;
	std::vector<std::string> home_entities;
	std::vector<std::string> home_portals;
	std::vector<std::string> home_npcs;
	std::vector<std::string> home_cells;
	std::vector<std::string> town_walls;
	std::vector<std::string> town_entities;
	std::vector<std::string> town_portals;
	std::vector<std::string> town_npcs;
	std::vector<std::string> town_cells;
	std::vector<std::string> cavern_spawn_zones;
	std::vector<std::string> cavern_cells;
	std::optional<std::string> farm_body_override;

	[[nodiscard]] std::string build() const
	{
		std::ostringstream out;
		if (cavern_levels == 0) {
			out << "cavern_levels = []\n";
		}
		if (include_world) {
			out << "[world]\n"
			    << "name = \"" << name << "\"\n"
			    << "version = " << version << "\n";
			if (max_players.has_value()) {
				out << "max_players = " << *max_players << "\n";
			}
		}
		out << "[farm]\n"
		    << (farm_body_override.has_value() ?
				*farm_body_override :
				map_body("farm", farm_width, farm_height,
					 farm_walls, farm_entities,
					 farm_overlays, farm_portals,
					 farm_npcs, {}, farm_cells));
		if (use_home_interiors) {
			for (int index = 1; index <= home_interior_count;
			     ++index) {
				out << "[[home_interiors]]\n"
				    << "number = " << index << "\n"
				    << map_body("home_interiors", home_width,
						home_height, home_walls,
						home_entities, {}, home_portals,
						home_npcs, {}, home_cells);
			}
		}
		if (!use_home_interiors || also_legacy_home) {
			out << "[home_interior]\n"
			    << map_body("home_interior", home_width,
					home_height, home_walls, home_entities,
					{}, home_portals, home_npcs, {},
					home_cells);
		}
		out << "[town]\n"
		    << map_body("town", town_width, town_height, town_walls,
				town_entities, {}, town_portals, town_npcs, {},
				town_cells);

		for (int level = 1; level <= cavern_levels; ++level) {
			out << "[[cavern_levels]]\n"
			    << "number = " << level + cavern_number_offset
			    << "\n"
			    << map_body("cavern_levels", cavern_width,
					cavern_height, {}, {}, {}, {}, {},
					cavern_spawn_zones, cavern_cells);
		}
		return out.str();
	}
};

void expect_error(const std::string &contents,
		  const std::string &expected_fragment)
{
	const TempWorld file{ "sv_bad_world.toml", contents };
	World world;
	TomlWorldLoader loader;

	try {
		loader.load(world, file.path());
		FAIL() << "Se esperaba un WorldLoadError";
	} catch (const WorldLoadError &error) {
		const std::string message{ error.what() };
		EXPECT_NE(message.find(expected_fragment), std::string::npos)
			<< message;
	}
}

void expect_load(const std::string &contents)
{
	const TempWorld file{ "sv_world_without_validation.toml", contents };
	World world;
	TomlWorldLoader loader;

	EXPECT_NO_THROW(loader.load(world, file.path()));
}
} // namespace

// Comprueba que el loader conserve las zonas de minerales y el número de
// sala de cada nivel de la caverna.
TEST(TomlWorldLoaderTest, LoadsMineralZonesAndCavernLevels)
{
	WorldFixture fixture;
	fixture.cavern_levels = 6;
	fixture.cavern_spawn_zones = {
		spawn_zone_block("cavern_levels", 0, 0, 2, 2, "MINERALS"),
		spawn_zone_block("cavern_levels", 1, 1, 2, 2, "MONSTERS"),
	};

	const TempWorld file{ "sv_world_mineral_zones.toml", fixture.build() };
	World world;
	TomlWorldLoader loader;
	ASSERT_NO_THROW(loader.load(world, file.path()));

	const Map *cavern = world.find_map(core::MapId{ 3 });
	ASSERT_NE(cavern, nullptr);
	EXPECT_EQ(cavern->get_cavern_level(), 1);
	const std::vector<domain::world::SpawnZone> &zones =
		cavern->get_spawn_zones();
	ASSERT_EQ(zones.size(), 2U);
	EXPECT_EQ(zones[0].type, domain::world::SpawnZoneType::Minerals);
	EXPECT_EQ(zones[0].origin, (math::Coordinate{ 0, 0 }));
	EXPECT_EQ(zones[0].width, 2);
	EXPECT_EQ(zones[0].height, 2);
	EXPECT_EQ(zones[1].type, domain::world::SpawnZoneType::Monsters);

	const Map *last = world.find_map(core::MapId{ 8 });
	ASSERT_NE(last, nullptr);
	EXPECT_EQ(last->get_cavern_level(), 6);
}

// Comprueba que el mapa TOML exportado desde el editor cargue tiles, elementos y asignaciones.
TEST(TomlWorldLoaderTest, LoadsBundledEditorMap)
{
	World world;
	TomlWorldLoader loader;

	ASSERT_NO_THROW(loader.load(world, SV_TEST_WORLD_FILE));

	EXPECT_EQ(world.map_count(), 13U);
	EXPECT_EQ(world.max_players(), 1);

	const Map *farm = world.find_map(core::MapId{ 0 });
	ASSERT_NE(farm, nullptr);
	EXPECT_EQ(farm->get_type(), MapType::Farm);
	EXPECT_EQ(farm->get_cabin_count(), 1);
	EXPECT_GT(farm->get_elements().size(), 0U);
	EXPECT_TRUE(farm->can_till(math::Coordinate{ 0, 0 }));
	EXPECT_TRUE(farm->has_overlay(math::Coordinate{ 14, 14 }));
	EXPECT_TRUE(farm->has_element_type(MapElementType::Cabin));
	EXPECT_TRUE(farm->has_element_type(MapElementType::Portal));
	// El techo de la cabaña permite pasar por encima; su base bloquea el paso.
	EXPECT_FALSE(farm->is_blocked(math::Coordinate{ 7, 6 }));
	EXPECT_TRUE(farm->is_walkable(math::Coordinate{ 7, 6 }));
	EXPECT_TRUE(farm->is_blocked(math::Coordinate{ 7, 10 }));
	EXPECT_FALSE(farm->is_walkable(math::Coordinate{ 7, 10 }));
	// El portal queda fuera de la colisión, inmediatamente bajo la cabaña.
	EXPECT_TRUE(farm->is_blocked(math::Coordinate{ 7, 11 }));
	EXPECT_FALSE(farm->is_walkable(math::Coordinate{ 7, 11 }));
	EXPECT_FALSE(farm->is_blocked(math::Coordinate{ 7, 12 }));
	EXPECT_TRUE(farm->is_walkable(math::Coordinate{ 7, 12 }));
	const auto cabin_portal = farm->portal_at(math::Coordinate{ 7, 12 });
	ASSERT_TRUE(cabin_portal.has_value());
	EXPECT_EQ(cabin_portal->map_id, core::MapId{ 1 });
	EXPECT_EQ(cabin_portal->coordinate, (math::Coordinate{ 12, 18 }));

	const std::optional<domain::world::MapPosition> farm_to_town =
		farm->portal_at(math::Coordinate{ 34, 10 });
	ASSERT_TRUE(farm_to_town.has_value());
	EXPECT_EQ(farm_to_town->map_id, core::MapId{ 2 });
	EXPECT_EQ(farm_to_town->coordinate, (math::Coordinate{ 1, 10 }));

	const Map *home = world.find_map(core::MapId{ 1 });
	ASSERT_NE(home, nullptr);
	EXPECT_EQ(home->get_type(), MapType::HomeInterior);
	EXPECT_GT(home->bed_count(), 0U);
	EXPECT_TRUE(home->has_element_type(MapElementType::Bed));
	// Las paredes son tiles no transitables; su ocupación es la coordenada
	// exportada, sin reconstruir rectángulos.
	EXPECT_TRUE(home->is_blocked(math::Coordinate{ 0, 6 }));

	const Map *town = world.find_map(core::MapId{ 2 });
	ASSERT_NE(town, nullptr);
	EXPECT_EQ(town->get_type(), MapType::Town);
	EXPECT_EQ(town->get_width(), 35);
	EXPECT_EQ(town->get_height(), 30);
	// Las celdas exportadas por el editor marcan el área ocupada por los
	// edificios y los NPC del pueblo.
	EXPECT_TRUE(town->has_element_type(MapElementType::Npc));
	EXPECT_TRUE(town->is_blocked(math::Coordinate{ 11, 7 }));
	EXPECT_TRUE(town->is_blocked(math::Coordinate{ 11, 8 }));
	EXPECT_FALSE(town->is_blocked(math::Coordinate{ 12, 8 }));

	const std::optional<domain::world::MapPosition> town_to_farm =
		town->portal_at(math::Coordinate{ 0, 10 });
	ASSERT_TRUE(town_to_farm.has_value());
	EXPECT_EQ(town_to_farm->map_id, core::MapId{ 0 });
	EXPECT_EQ(town_to_farm->coordinate, (math::Coordinate{ 33, 10 }));

	const Map *first_cavern = world.find_map(core::MapId{ 3 });
	ASSERT_NE(first_cavern, nullptr);
	EXPECT_EQ(first_cavern->get_type(), MapType::Cavern);

	const Map *last_cavern = world.find_map(core::MapId{ 12 });
	ASSERT_NE(last_cavern, nullptr);
	EXPECT_EQ(last_cavern->get_type(), MapType::Cavern);
	EXPECT_EQ(world.find_map(core::MapId{ 13 }), nullptr);

	auto *player = world.add_player(core::PlayerId{ 1 },
					tests::make_character("Player"));
	ASSERT_NE(player, nullptr);
	auto *bed = world.find_bed(core::PlayerId{ 1 });
	ASSERT_NE(bed, nullptr);
	EXPECT_EQ(player->get_position().map_id, core::MapId{ 1 });
	EXPECT_EQ(player->get_position().coordinate, bed->get_spawn_position());
	// El spawn de la cama no puede quedar dentro de su propia colisión.
	EXPECT_TRUE(home->is_walkable(player->get_position().coordinate));
	EXPECT_FALSE(home->is_blocked(player->get_position().coordinate));
}

// Comprueba que todos los mapas distribuidos puedan cargarse como un mundo coherente.
TEST(TomlWorldLoaderTest, LoadsEveryBundledEditorMap)
{
	const std::filesystem::path maps_directory =
		std::filesystem::path{ SV_TEST_WORLD_FILE }.parent_path();
	const std::vector<std::string> filenames{
		"mundo_1_jugadores.toml",
		"mundo_2_jugadores.toml",
		"mundo_3_jugadores.toml",
	};

	for (const std::string &filename : filenames) {
		World world;
		TomlWorldLoader loader;
		ASSERT_NO_THROW(loader.load(
			world, (maps_directory / filename).string()))
			<< filename;

		const Map *farm = world.find_map(core::MapId{ 0 });
		ASSERT_NE(farm, nullptr) << filename;
		EXPECT_EQ(world.max_players(), farm->get_cabin_count())
			<< filename;
		EXPECT_GT(farm->get_cabin_count(), 0) << filename;
		const int cavern_map_id = 2 + world.max_players();
		const int cavern_y = (farm->get_height() - 1) / 2;
		const auto farm_to_cavern =
			farm->portal_at(math::Coordinate{ 0, cavern_y });
		ASSERT_TRUE(farm_to_cavern.has_value()) << filename;
		EXPECT_EQ(farm_to_cavern->map_id,
			  core::MapId{ static_cast<std::uint16_t>(
				  cavern_map_id) })
			<< filename;
		EXPECT_EQ(farm_to_cavern->coordinate,
			  (math::Coordinate{ 1, cavern_y }))
			<< filename;

		for (int level = 1; level <= 10; ++level) {
			const core::MapId current_id{
				static_cast<std::uint16_t>(cavern_map_id +
							   level - 1) };
			const Map *cavern = world.find_map(current_id);
			ASSERT_NE(cavern, nullptr)
				<< filename << " nivel " << level;
			ASSERT_EQ(cavern->get_cavern_level(), level)
				<< filename;

			const auto previous_exit =
				cavern->portal_at(math::Coordinate{ 0, cavern_y });
			ASSERT_TRUE(previous_exit.has_value())
				<< filename << " nivel " << level;
			const core::MapId previous_map_id =
				level == 1 ?
					core::MapId{ 0 } :
					core::MapId{ static_cast<std::uint16_t>(
						cavern_map_id + level - 2) };
			EXPECT_EQ(previous_exit->map_id, previous_map_id)
				<< filename << " nivel " << level;
			EXPECT_EQ(previous_exit->coordinate,
				  (math::Coordinate{
					  level == 1 ? 1 :
						       cavern->get_width() - 2,
					  cavern_y }))
				<< filename << " nivel " << level;
			for (int door_y = cavern_y - 2; door_y <= cavern_y;
			     ++door_y) {
				const auto door_portal = cavern->portal_at(
					math::Coordinate{ 0, door_y });
				ASSERT_TRUE(door_portal.has_value())
					<< filename << " nivel " << level
					<< " y=" << door_y;
				EXPECT_EQ(door_portal->map_id,
					  previous_map_id)
					<< filename << " nivel " << level
					<< " y=" << door_y;
				EXPECT_EQ(door_portal->coordinate,
					  previous_exit->coordinate)
					<< filename << " nivel " << level
					<< " y=" << door_y;
			}

			const int next_portal_x = cavern->get_width() - 1;
			const auto next_exit =
				cavern->portal_at(math::Coordinate{
					next_portal_x, cavern_y });
			ASSERT_TRUE(next_exit.has_value())
				<< filename << " nivel " << level;
			const core::MapId next_map_id =
				level == 10 ?
					core::MapId{ 0 } :
					core::MapId{ static_cast<std::uint16_t>(
						cavern_map_id + level) };
			EXPECT_EQ(next_exit->map_id, next_map_id)
				<< filename << " nivel " << level;
			EXPECT_EQ(next_exit->coordinate,
				  (math::Coordinate{ 0, cavern_y }))
				<< filename << " nivel " << level;
			const Map *next_map = world.find_map(next_map_id);
			ASSERT_NE(next_map, nullptr) << filename;
			EXPECT_TRUE(next_map->is_walkable(next_exit->coordinate))
				<< filename << " nivel " << level;
			for (int door_y = cavern_y - 2; door_y <= cavern_y;
			     ++door_y) {
				const auto door_portal = cavern->portal_at(
					math::Coordinate{ next_portal_x,
							  door_y });
				ASSERT_TRUE(door_portal.has_value())
					<< filename << " nivel " << level
					<< " y=" << door_y;
				EXPECT_EQ(door_portal->map_id, next_map_id)
					<< filename << " nivel " << level
					<< " y=" << door_y;
				EXPECT_EQ(door_portal->coordinate,
					  next_exit->coordinate)
					<< filename << " nivel " << level
					<< " y=" << door_y;
			}
		}

		const Map *home = world.find_map(core::MapId{ 1 });
		ASSERT_NE(home, nullptr) << filename;
		EXPECT_EQ(home->get_type(), MapType::HomeInterior) << filename;

		for (int index = 1; index <= world.max_players(); ++index) {
			auto *player = world.add_player(
				core::PlayerId{
					static_cast<std::uint16_t>(index) },
				tests::make_character("Player " +
						      std::to_string(index)));
			ASSERT_NE(player, nullptr)
				<< filename << " jugador " << index;
			// Hay un interior por cabaña: el jugador i recibe una cama
			// en el interior i, no todos en el primero.
			EXPECT_EQ(player->get_position().map_id,
				  core::MapId{
					  static_cast<std::uint16_t>(index) })
				<< filename << " jugador " << index;
			EXPECT_NE(world.find_bed(core::PlayerId{
					  static_cast<std::uint16_t>(index) }),
				  nullptr)
				<< filename << " jugador " << index;
		}

		auto *player = world.find_player(core::PlayerId{ 1 });
		ASSERT_NE(player, nullptr) << filename;
		const auto move_into_portal =
			[&world, player](const core::MapId map_id,
					 const math::Coordinate coordinate,
					 const core::Direction direction) {
				player->set_position(
					domain::world::MapPosition{ map_id,
								    coordinate });
				player->set_direction(direction);
				player->set_moving(true);
				world.update(std::chrono::milliseconds{ 250 });
			};
		move_into_portal(core::MapId{ 0 },
				 math::Coordinate{ 1, cavern_y },
				 core::Direction::West);
		EXPECT_EQ(player->get_position().map_id,
			  core::MapId{ static_cast<std::uint16_t>(
				  cavern_map_id) })
			<< filename;
		EXPECT_EQ(player->get_position().coordinate,
			  (math::Coordinate{ 1, cavern_y }))
			<< filename;

		move_into_portal(
			core::MapId{ static_cast<std::uint16_t>(cavern_map_id) },
			math::Coordinate{ 33, cavern_y - 2 },
			core::Direction::East);
		EXPECT_EQ(player->get_position().map_id,
			  core::MapId{ static_cast<std::uint16_t>(
				  cavern_map_id + 1) })
			<< filename;
		EXPECT_EQ(player->get_position().coordinate,
			  (math::Coordinate{ 0, cavern_y }))
			<< filename;

		move_into_portal(
			core::MapId{ static_cast<std::uint16_t>(cavern_map_id) },
			math::Coordinate{ 1, cavern_y - 2 },
			core::Direction::West);
		EXPECT_EQ(player->get_position().map_id, core::MapId{ 0 })
			<< filename;
		EXPECT_EQ(player->get_position().coordinate,
			  (math::Coordinate{ 1, cavern_y }))
			<< filename;

		move_into_portal(
			core::MapId{ static_cast<std::uint16_t>(
				cavern_map_id + 9) },
			math::Coordinate{ 1, cavern_y }, core::Direction::West);
		EXPECT_EQ(player->get_position().map_id,
			  core::MapId{ static_cast<std::uint16_t>(
				  cavern_map_id + 8) })
			<< filename;
		EXPECT_EQ(player->get_position().coordinate,
			  (math::Coordinate{ 33, cavern_y }))
			<< filename;

		move_into_portal(
			core::MapId{ static_cast<std::uint16_t>(
				cavern_map_id + 9) },
			math::Coordinate{ 33, cavern_y - 2 },
			core::Direction::East);
		EXPECT_EQ(player->get_position().map_id, core::MapId{ 0 })
			<< filename;
		EXPECT_EQ(player->get_position().coordinate,
			  (math::Coordinate{ 0, cavern_y }))
			<< filename;
	}
}

// Comprueba la asignación de camas y el uso del interior como spawn alternativo.
TEST(TomlWorldLoaderTest, AssignsBedsAndFallsBackToHomeInterior)
{
	WorldFixture fixture;
	fixture.max_players = std::nullopt;
	fixture.farm_entities = {
		entity_block("farm", 1, 1, "Cabin"),
		entity_block("farm", 3, 1, "Cabin"),
	};
	fixture.home_entities = {
		entity_block("home_interior", 1, 1, "Bed"),
	};
	fixture.farm_overlays = { overlay_block("farm", 2, 2) };
	fixture.home_walls = { wall_block("home_interior", 0, 0) };

	const TempWorld file{ "sv_world_beds.toml", fixture.build() };
	World world;
	TomlWorldLoader loader;
	ASSERT_NO_THROW(loader.load(world, file.path()));

	EXPECT_EQ(world.max_players(), 2);
	const Map *home = world.find_map(core::MapId{ 1 });
	ASSERT_NE(home, nullptr);
	EXPECT_TRUE(home->has_overlay(math::Coordinate{ 2, 2 }) == false);
	const Map *farm = world.find_map(core::MapId{ 0 });
	ASSERT_NE(farm, nullptr);
	EXPECT_TRUE(farm->has_overlay(math::Coordinate{ 2, 2 }));
	EXPECT_TRUE(home->is_blocked(math::Coordinate{ 0, 0 }));

	auto *first = world.add_player(core::PlayerId{ 1 },
				       tests::make_character("First"));
	auto *second = world.add_player(core::PlayerId{ 2 },
					tests::make_character("Second"));
	ASSERT_NE(first, nullptr);
	ASSERT_NE(second, nullptr);

	auto *first_bed = world.find_bed(core::PlayerId{ 1 });
	ASSERT_NE(first_bed, nullptr);
	EXPECT_EQ(first->get_position().map_id, core::MapId{ 1 });
	EXPECT_EQ(first->get_position().coordinate,
		  first_bed->get_spawn_position());
	EXPECT_EQ(world.find_bed(core::PlayerId{ 2 }), nullptr);

	// La segunda cama no existe: aparece en el centro libre de la cabaña.
	EXPECT_EQ(second->get_position().map_id, core::MapId{ 1 });
	EXPECT_EQ(second->get_position().coordinate,
		  (math::Coordinate{ 2, 2 }));
}

// Comprueba que el mundo sin camas siga cargando y use una posición del interior.
TEST(TomlWorldLoaderTest, LoadsWorldWithoutBedAndUsesHomeSpawn)
{
	WorldFixture fixture;
	const TempWorld file{ "sv_world_without_bed.toml", fixture.build() };
	World world;
	TomlWorldLoader loader;
	ASSERT_NO_THROW(loader.load(world, file.path()));

	auto *player = world.add_player(core::PlayerId{ 1 },
					tests::make_character("Player"));
	ASSERT_NE(player, nullptr);
	EXPECT_EQ(world.find_bed(core::PlayerId{ 1 }), nullptr);
	EXPECT_EQ(player->get_position().map_id, core::MapId{ 1 });
	EXPECT_EQ(player->get_position().coordinate,
		  (math::Coordinate{ 2, 2 }));
}

// Comprueba que varios interiores de cabaña se carguen y se asocien correctamente.
TEST(TomlWorldLoaderTest, LoadsMultipleCabinInteriors)
{
	WorldFixture fixture;
	fixture.use_home_interiors = true;
	fixture.home_interior_count = 2;
	fixture.max_players = std::nullopt;
	fixture.farm_entities = {
		entity_block("farm", 1, 1, "Cabin"),
		entity_block("farm", 3, 1, "Cabin"),
	};

	const TempWorld file{ "sv_world_multiple_homes.toml", fixture.build() };
	World world;
	TomlWorldLoader loader;
	ASSERT_NO_THROW(loader.load(world, file.path()));

	EXPECT_EQ(world.map_count(), 6U);
	EXPECT_EQ(world.max_players(), 2);

	const Map *first_home = world.find_map(core::MapId{ 1 });
	const Map *second_home = world.find_map(core::MapId{ 2 });
	ASSERT_NE(first_home, nullptr);
	ASSERT_NE(second_home, nullptr);
	EXPECT_EQ(first_home->get_type(), MapType::HomeInterior);
	EXPECT_EQ(second_home->get_type(), MapType::HomeInterior);

	const Map *town = world.find_map(core::MapId{ 3 });
	ASSERT_NE(town, nullptr);
	EXPECT_EQ(town->get_type(), MapType::Town);
	const Map *first_cavern = world.find_map(core::MapId{ 4 });
	ASSERT_NE(first_cavern, nullptr);
	EXPECT_EQ(first_cavern->get_type(), MapType::Cavern);

	auto *first = world.add_player(core::PlayerId{ 1 },
				       tests::make_character("First"));
	auto *second = world.add_player(core::PlayerId{ 2 },
					tests::make_character("Second"));
	ASSERT_NE(first, nullptr);
	ASSERT_NE(second, nullptr);
	EXPECT_EQ(first->get_position().map_id, core::MapId{ 1 });
	EXPECT_EQ(second->get_position().map_id, core::MapId{ 2 });
	EXPECT_EQ(first->get_position().coordinate, (math::Coordinate{ 2, 2 }));
	EXPECT_EQ(second->get_position().coordinate,
		  (math::Coordinate{ 2, 2 }));
}

// Comprueba que los portales resuelvan el mapa y las coordenadas de destino.
TEST(TomlWorldLoaderTest, LoadsPortalsAndResolvesTargetMap)
{
	WorldFixture fixture;
	fixture.use_home_interiors = true;
	fixture.farm_entities = {
		entity_block("farm", 1, 1, "Cabin"),
		portal_block("farm", 2, 2, "home_interior_1", 3, 3),
	};
	fixture.home_entities = {
		portal_block("home_interiors", 1, 1, "farm", 4, 4),
	};

	const TempWorld file{ "sv_world_portals.toml", fixture.build() };
	World world;
	TomlWorldLoader loader;
	ASSERT_NO_THROW(loader.load(world, file.path()));

	const Map *farm = world.find_map(core::MapId{ 0 });
	ASSERT_NE(farm, nullptr);
	EXPECT_TRUE(farm->has_element_type(MapElementType::Portal));
	const std::optional<domain::world::MapPosition> to_home =
		farm->portal_at(math::Coordinate{ 2, 2 });
	ASSERT_TRUE(to_home.has_value());
	EXPECT_EQ(to_home->map_id, core::MapId{ 1 });
	EXPECT_EQ(to_home->coordinate, (math::Coordinate{ 3, 3 }));

	const Map *home = world.find_map(core::MapId{ 1 });
	ASSERT_NE(home, nullptr);
	const std::optional<domain::world::MapPosition> to_farm =
		home->portal_at(math::Coordinate{ 1, 1 });
	ASSERT_TRUE(to_farm.has_value());
	EXPECT_EQ(to_farm->map_id, core::MapId{ 0 });
	EXPECT_EQ(to_farm->coordinate, (math::Coordinate{ 4, 4 }));
}

// Comprueba el formato de portales exportado por el editor
TEST(TomlWorldLoaderTest, LoadsEditorPortalsAndResolvesLevels)
{
	WorldFixture fixture;
	fixture.use_home_interiors = true;
	fixture.home_interior_count = 2;
	fixture.max_players = std::nullopt;
	fixture.farm_entities = {
		entity_block("farm", 1, 1, "Cabin"),
		entity_block("farm", 3, 1, "Cabin"),
	};
	fixture.farm_portals = {
		editor_portal_block("farm", 2, 2, "Town", -1, 1, 1),
		editor_portal_block("farm", 3, 2, "Cavern", 2, 4, 4),
		editor_portal_block("farm", 4, 2, "HomeInterior", -1, 2, 2,
				    0),
		editor_portal_block("farm", 0, 2, "HomeInterior", -1, 3, 3,
				    1),
	};
	fixture.town_portals = {
		editor_portal_block("town", 1, 1, "Farm", -1, 2, 2),
	};
	fixture.home_portals = {
		editor_portal_block("home_interiors", 2, 2, "Farm", -1, 2, 2),
	};

	const TempWorld file{ "sv_world_editor_portals.toml", fixture.build() };
	World world;
	TomlWorldLoader loader;
	ASSERT_NO_THROW(loader.load(world, file.path()));

	const Map *farm = world.find_map(core::MapId{ 0 });
	ASSERT_NE(farm, nullptr);

	const std::optional<domain::world::MapPosition> to_town =
		farm->portal_at(math::Coordinate{ 2, 2 });
	ASSERT_TRUE(to_town.has_value());
	EXPECT_EQ(to_town->map_id, core::MapId{ 3 });
	EXPECT_EQ(to_town->coordinate, (math::Coordinate{ 1, 1 }));

	const std::optional<domain::world::MapPosition> to_second_cavern =
		farm->portal_at(math::Coordinate{ 3, 2 });
	ASSERT_TRUE(to_second_cavern.has_value());
	EXPECT_EQ(to_second_cavern->map_id, core::MapId{ 5 });
	EXPECT_EQ(to_second_cavern->coordinate, (math::Coordinate{ 4, 4 }));

	const std::optional<domain::world::MapPosition> to_home =
		farm->portal_at(math::Coordinate{ 4, 2 });
	ASSERT_TRUE(to_home.has_value());
	EXPECT_EQ(to_home->map_id, core::MapId{ 1 });
	EXPECT_EQ(to_home->coordinate, (math::Coordinate{ 2, 2 }));

	const std::optional<domain::world::MapPosition> to_second_home =
		farm->portal_at(math::Coordinate{ 0, 2 });
	ASSERT_TRUE(to_second_home.has_value());
	EXPECT_EQ(to_second_home->map_id, core::MapId{ 2 });
	EXPECT_EQ(to_second_home->coordinate, (math::Coordinate{ 3, 3 }));

	const Map *town = world.find_map(core::MapId{ 3 });
	ASSERT_NE(town, nullptr);
	const std::optional<domain::world::MapPosition> to_farm =
		town->portal_at(math::Coordinate{ 1, 1 });
	ASSERT_TRUE(to_farm.has_value());
	EXPECT_EQ(to_farm->map_id, core::MapId{ 0 });

	const Map *home = world.find_map(core::MapId{ 1 });
	ASSERT_NE(home, nullptr);
	const std::optional<domain::world::MapPosition> home_to_farm =
		home->portal_at(math::Coordinate{ 2, 2 });
	ASSERT_TRUE(home_to_farm.has_value());
	EXPECT_EQ(home_to_farm->map_id, core::MapId{ 0 });
}

// Comprueba que un portal del editor con un mapa destino inexistente falle.
TEST(TomlWorldLoaderTest, RejectsEditorPortalWithUnknownDestinationMap)
{
	WorldFixture fixture;
	fixture.farm_portals = {
		editor_portal_block("farm", 2, 2, "Nowhere", -1, 1, 1),
	};
	expect_error(fixture.build(), "mapa destino desconocido");
}

// Comprueba que un portal del editor con un nivel de caverna inexistente falle.
TEST(TomlWorldLoaderTest, RejectsEditorPortalWithUnknownCavernLevel)
{
	WorldFixture fixture;
	fixture.farm_portals = {
		editor_portal_block("farm", 2, 2, "Cavern", 99, 1, 1),
	};
	expect_error(fixture.build(), "mapa destino desconocido");
}

// Comprueba que el loader rechace un portal cuyo mapa de destino no existe.
TEST(TomlWorldLoaderTest, RejectsPortalWithUnknownTargetMap)
{
	WorldFixture fixture;
	fixture.farm_entities = {
		entity_block("farm", 1, 1, "Cabin"),
		portal_block("farm", 2, 2, "nowhere", 1, 1),
	};
	expect_error(fixture.build(), "mapa destino desconocido");
}

// Comprueba que se cargue el destino de un portal aunque el tile de llegada esté bloqueado.
TEST(TomlWorldLoaderTest, LoadsPortalWithBlockedDestination)
{
	WorldFixture fixture;
	fixture.farm_entities = {
		entity_block("farm", 1, 1, "Cabin"),
		portal_block("farm", 2, 2, "home_interior", 0, 0),
	};
	fixture.home_walls = { wall_block("home_interior", 0, 0) };
	expect_load(fixture.build());
}

// Comprueba el comportamiento cuando la cantidad de interiores no coincide con la de cabañas.
TEST(TomlWorldLoaderTest, LoadsDifferentNumberOfInteriorsAndCabins)
{
	WorldFixture fixture;
	fixture.use_home_interiors = true;
	fixture.home_interior_count = 1;
	fixture.max_players = std::nullopt;
	fixture.farm_entities = {
		entity_block("farm", 1, 1, "Cabin"),
		entity_block("farm", 3, 1, "Cabin"),
	};
	expect_load(fixture.build());
}

// Comprueba que el formato nuevo de interiores tenga prioridad sobre el formato heredado.
TEST(TomlWorldLoaderTest, PrefersNewInteriorsWhenBothFormatsAreDeclared)
{
	WorldFixture fixture;
	fixture.use_home_interiors = true;
	fixture.also_legacy_home = true;
	const TempWorld file{ "sv_world_both_home_formats.toml",
			      fixture.build() };
	World world;
	TomlWorldLoader loader;

	ASSERT_NO_THROW(loader.load(world, file.path()));
	const Map *home = world.find_map(core::MapId{ 1 });
	ASSERT_NE(home, nullptr);
	EXPECT_EQ(home->get_name(), "Home Interior 1");
}

// Comprueba que se pueda cargar un archivo que omite la sección general del mundo.
TEST(TomlWorldLoaderTest, LoadsWithoutWorldSection)
{
	WorldFixture fixture;
	fixture.include_world = false;
	expect_load(fixture.build());
}

// Comprueba que el número declarado de jugadores no impida cargar el mapa.
TEST(TomlWorldLoaderTest, IgnoresMaxPlayersMismatch)
{
	WorldFixture fixture;
	fixture.max_players = 2;
	expect_load(fixture.build());
}

// Comprueba que una granja sin cabañas siga siendo válida para el loader.
TEST(TomlWorldLoaderTest, LoadsFarmWithoutCabins)
{
	WorldFixture fixture;
	fixture.farm_entities.clear();
	expect_load(fixture.build());
}

// Comprueba que un tipo de entidad desconocido produzca un error de carga.
TEST(TomlWorldLoaderTest, RejectsUnknownEntityType)
{
	WorldFixture fixture;
	fixture.farm_entities = { entity_block("farm", 1, 1, "Alien") };
	expect_error(fixture.build(), "tipo de entidad desconocido");
}

// Comprueba que una entidad fuera de los límites del mapa sea rechazada.
TEST(TomlWorldLoaderTest, RejectsEntityOutsideMapBounds)
{
	WorldFixture fixture;
	fixture.farm_entities = {
		entity_block("farm", 5, 4, "Cabin", 48, 64),
	};
	expect_error(fixture.build(), "fuera de los límites");
}

// Comprueba que una coordenada de tile repetida sea rechazada.
TEST(TomlWorldLoaderTest, RejectsDuplicateTileCoordinates)
{
	WorldFixture fixture;
	std::string body = "width = 2\nheight = 2\noverlays = []\nwalls = []\n"
			   "entities = []\nnpcs = []\nportals = []\n";
	body += tile_block("farm", "tiles", "Ground", 0, 0);
	body += tile_block("farm", "tiles", "Ground", 1, 0);
	body += tile_block("farm", "tiles", "Ground", 0, 1);
	body += tile_block("farm", "tiles", "Ground", 0, 0);
	fixture.farm_body_override = body;
	expect_error(fixture.build(), "repetida");
}

// Comprueba que el loader exija que la capa de tiles cubra todo el mapa.
TEST(TomlWorldLoaderTest, RejectsIncompleteTileArray)
{
	WorldFixture fixture;
	std::string body = "width = 3\nheight = 3\noverlays = []\nwalls = []\n"
			   "entities = []\nnpcs = []\nportals = []\n";
	body += tile_block("farm", "tiles", "Ground", 0, 0);
	fixture.farm_body_override = body;
	expect_error(fixture.build(), "no cubre todo el mapa");
}

// Comprueba que el cargador no dependa de los datos visuales del tile.
TEST(TomlWorldLoaderTest, IgnoresMissingVisualMetadata)
{
	WorldFixture fixture;
	std::string body = "width = 1\nheight = 1\noverlays = []\nwalls = []\n"
			   "entities = []\nnpcs = []\nportals = []\n"
			   "[[farm.tiles]]\n"
			   "x = 0\ny = 0\nwalkable = true\n"
			   "tillable = true\nplantable = true\n"
			   "interactable = false\n";
	fixture.farm_body_override = body;
	expect_load(fixture.build());
}

// Comprueba que un `asset_id` desconocido sea rechazado.
TEST(TomlWorldLoaderTest, RejectsUnknownAssetId)
{
	WorldFixture fixture;
	std::string body = "width = 1\nheight = 1\noverlays = []\nwalls = []\n"
			   "entities = []\nnpcs = []\nportals = []\n";
	body += tile_block("farm", "tiles", "Ground", 0, 0, 16, 16, 99);
	fixture.farm_body_override = body;
	expect_error(fixture.build(), "fuera de rango");
}

// Comprueba que los tiles ya no necesiten declarar un bloque de colisión.
TEST(TomlWorldLoaderTest, LoadsTilesWithoutCollisionData)
{
	WorldFixture fixture;
	std::string body = "width = 1\nheight = 1\noverlays = []\nwalls = []\n"
			   "entities = []\nnpcs = []\nportals = []\n";
	body += tile_block("farm", "tiles", "Ground", 0, 0);
	fixture.farm_body_override = body;
	expect_load(fixture.build());
}

// Comprueba que el formato nuevo exija los arreglos de NPCs y portales.
TEST(TomlWorldLoaderTest, RejectsMissingNpcsArray)
{
	WorldFixture fixture;
	std::string body = "width = 1\nheight = 1\noverlays = []\nwalls = []\n"
			   "entities = []\nportals = []\n";
	body += tile_block("farm", "tiles", "Ground", 0, 0);
	fixture.farm_body_override = body;
	expect_error(fixture.build(), "npcs");
}

TEST(TomlWorldLoaderTest, RejectsMissingPortalsArray)
{
	WorldFixture fixture;
	std::string body = "width = 1\nheight = 1\noverlays = []\nwalls = []\n"
			   "entities = []\nnpcs = []\n";
	body += tile_block("farm", "tiles", "Ground", 0, 0);
	fixture.farm_body_override = body;
	expect_error(fixture.build(), "portals");
}

// Comprueba que la transitabilidad dependa únicamente de `walkable`, sin
// inferirla del asset visual.
TEST(TomlWorldLoaderTest, UsesWalkablePropertyRegardlessOfAssetId)
{
	WorldFixture fixture;
	fixture.farm_width = 2;
	fixture.farm_height = 1;
	std::string body = "width = 2\nheight = 1\noverlays = []\nwalls = []\n"
			   "entities = []\nnpcs = []\nportals = []\n";
	body += tile_block("farm", "tiles", "Ground", 0, 0);
	body += tile_block("farm", "tiles", "Ground", 1, 0, 16, 16, 0);
	fixture.farm_body_override = body;

	const TempWorld file{ "sv_world_void_tiles.toml", fixture.build() };
	World world;
	TomlWorldLoader loader;
	ASSERT_NO_THROW(loader.load(world, file.path()));

	const Map *farm = world.find_map(core::MapId{ 0 });
	ASSERT_NE(farm, nullptr);
	EXPECT_TRUE(farm->is_walkable(math::Coordinate{ 0, 0 }));
	EXPECT_TRUE(farm->is_walkable(math::Coordinate{ 1, 0 }));
}

TEST(TomlWorldLoaderTest, PreservesLogicalTileProperties)
{
	WorldFixture fixture;
	fixture.farm_width = 3;
	fixture.farm_height = 1;
	std::string body = "width = 3\nheight = 1\noverlays = []\nwalls = []\n"
			   "entities = []\nnpcs = []\nportals = []\n";
	body += tile_block("farm", "tiles", "Ground", 0, 0, 16, 16, 1,
			   true, true, true, true);
	body += tile_block("farm", "tiles", "Ground", 1, 0, 32, 32, 2,
			   true, true, false, false);
	body += tile_block("farm", "tiles", "Ground", 2, 0, 16, 16, 1,
			   true, true, false, false, true);
	fixture.farm_body_override = body;

	const TempWorld file{ "sv_world_tillable_metadata.toml",
			      fixture.build() };
	World world;
	TomlWorldLoader loader;
	ASSERT_NO_THROW(loader.load(world, file.path()));

	const Map *farm = world.find_map(core::MapId{ 0 });
	ASSERT_NE(farm, nullptr);
	EXPECT_TRUE(farm->is_walkable(math::Coordinate{ 0, 0 }));
	EXPECT_TRUE(farm->can_till(math::Coordinate{ 0, 0 }));
	ASSERT_NE(farm->tile_at(math::Coordinate{ 0, 0 }), nullptr);
	EXPECT_TRUE(farm->tile_at(math::Coordinate{ 0, 0 })
			    ->properties.plantable);
	EXPECT_FALSE(farm->tile_at(math::Coordinate{ 0, 0 })
			     ->properties.interactable);
	EXPECT_TRUE(farm->is_walkable(math::Coordinate{ 1, 0 }));
	EXPECT_FALSE(farm->can_till(math::Coordinate{ 1, 0 }));
	EXPECT_TRUE(farm->tile_at(math::Coordinate{ 2, 0 })
			    ->properties.interactable);
}

TEST(TomlWorldLoaderTest, DefaultsMissingTilePropertiesToNotWalkable)
{
	WorldFixture fixture;
	std::string body = "width = 1\nheight = 1\noverlays = []\nwalls = []\n"
			   "entities = []\nnpcs = []\nportals = []\n";
	body += tile_block("farm", "tiles", "Ground", 0, 0, 16, 16, 1,
			   true, true, true, true, false, false);
	fixture.farm_body_override = body;

	const TempWorld file{ "sv_world_missing_tile_properties.toml",
			      fixture.build() };
	World world;
	TomlWorldLoader loader;
	ASSERT_NO_THROW(loader.load(world, file.path()));

	const Map *farm = world.find_map(core::MapId{ 0 });
	ASSERT_NE(farm, nullptr);
	EXPECT_FALSE(farm->is_walkable(math::Coordinate{ 0, 0 }));
}

// Comprueba que la ocupación de una entidad provenga de sus celdas, sin
// reconstruir ningún footprint.
TEST(TomlWorldLoaderTest, BlocksOccupiedCellsExportedByEditor)
{
	WorldFixture fixture;
	fixture.farm_width = 4;
	fixture.farm_height = 8;
	fixture.farm_entities = {
		entity_block("farm", 1, 1, "Generic", 48, 96, 5, false),
	};
	fixture.farm_cells = {
		cell_block("farm", 1, 1),
		cell_block("farm", 2, 1),
		cell_block("farm", 1, 2),
		cell_block("farm", 2, 2, true),
	};

	const TempWorld file{ "sv_world_cells.toml", fixture.build() };
	World world;
	TomlWorldLoader loader;
	ASSERT_NO_THROW(loader.load(world, file.path()));

	const Map *farm = world.find_map(core::MapId{ 0 });
	ASSERT_NE(farm, nullptr);
	EXPECT_TRUE(farm->is_blocked(math::Coordinate{ 1, 1 }));
	EXPECT_TRUE(farm->is_blocked(math::Coordinate{ 2, 1 }));
	EXPECT_TRUE(farm->is_blocked(math::Coordinate{ 1, 2 }));
	EXPECT_FALSE(farm->is_blocked(math::Coordinate{ 2, 2 }));
	EXPECT_FALSE(farm->is_blocked(math::Coordinate{ 1, 6 }));
}

// Comprueba que todas las propiedades lógicas de una celda se apliquen al
// tile que ocupa, no sólo `walkable` e `interactable`.
TEST(TomlWorldLoaderTest, AppliesAllCellProperties)
{
	WorldFixture fixture;
	fixture.farm_cells = {
		cell_block("farm", 1, 1, true, true, "EntityCell", 0,
			   "Generic", false, false, true, true),
	};

	const TempWorld file{ "sv_world_cell_properties.toml", fixture.build() };
	World world;
	TomlWorldLoader loader;
	ASSERT_NO_THROW(loader.load(world, file.path()));

	const Map *farm = world.find_map(core::MapId{ 0 });
	ASSERT_NE(farm, nullptr);

	const auto *cell_tile = farm->tile_at(math::Coordinate{ 1, 1 });
	ASSERT_NE(cell_tile, nullptr);
	EXPECT_TRUE(cell_tile->properties.interactable);
	EXPECT_TRUE(cell_tile->properties.spawn_zone);
	EXPECT_TRUE(cell_tile->properties.mineral_zone);
	EXPECT_FALSE(cell_tile->properties.tillable);
	EXPECT_FALSE(cell_tile->properties.plantable);
	EXPECT_TRUE(farm->is_walkable(math::Coordinate{ 1, 1 }));
	EXPECT_FALSE(farm->can_till(math::Coordinate{ 1, 1 }));

	// Las celdas sin marcar conservan las propiedades del tile de suelo.
	const auto *ground_tile = farm->tile_at(math::Coordinate{ 0, 0 });
	ASSERT_NE(ground_tile, nullptr);
	EXPECT_TRUE(ground_tile->properties.tillable);
	EXPECT_TRUE(ground_tile->properties.plantable);
	EXPECT_FALSE(ground_tile->properties.interactable);
	EXPECT_TRUE(farm->can_till(math::Coordinate{ 0, 0 }));
}

// Comprueba que la sección de niveles de caverna pueda estar vacía.
TEST(TomlWorldLoaderTest, LoadsWorldWithoutCavernLevels)
{
	WorldFixture fixture;
	fixture.cavern_levels = 0;
	expect_load(fixture.build());
}

// Comprueba que niveles con números declarados no consecutivos puedan cargarse.
TEST(TomlWorldLoaderTest, IgnoresCavernLevelNumbers)
{
	WorldFixture fixture;
	fixture.cavern_number_offset = 1;
	expect_load(fixture.build());
}

// Comprueba que la versión declarada del mundo no impida su carga.
TEST(TomlWorldLoaderTest, IgnoresWorldVersion)
{
	WorldFixture fixture;
	fixture.version = 2;
	expect_load(fixture.build());
}

// Comprueba que un documento TOML mal formado produzca un error de carga.
TEST(TomlWorldLoaderTest, RejectsMalformedToml)
{
	expect_error("[world\nname = \"Mimundo\"\n", "TOML inválido");
}

// Comprueba que el loader no exija marcadores opcionales en el mapa de la ciudad.
TEST(TomlWorldLoaderTest, DoesNotRequireTownMarkers)
{
	WorldFixture fixture;
	const TempWorld file{ "sv_world_missing_markers.toml",
			      fixture.build() };
	World world;
	TomlWorldLoader loader;

	EXPECT_NO_THROW(loader.load(world, file.path()));
}

// Comprueba que se acepten los elementos habituales presentes en el contenido de la ciudad.
TEST(TomlWorldLoaderTest, AcceptsCompleteTownContent)
{
	WorldFixture fixture;
	fixture.town_entities = {
		entity_block("town", 1, 1, "Npc"),
		entity_block("town", 2, 1, "Market"),
		entity_block("town", 3, 1, "CommunityCenter"),
	};

	const TempWorld file{ "sv_world_complete_content.toml",
			      fixture.build() };
	World world;
	TomlWorldLoader loader;
	ASSERT_NO_THROW(loader.load(world, file.path()));

	const Map *town = world.find_map(core::MapId{ 2 });
	ASSERT_NE(town, nullptr);
	EXPECT_TRUE(town->has_element_type(MapElementType::Npc));
	EXPECT_TRUE(town->has_element_type(MapElementType::Market));
	EXPECT_TRUE(town->has_element_type(MapElementType::CommunityCenter));
}

// Comprueba que el loader conserve la identidad lógica de los NPC.
TEST(TomlWorldLoaderTest, ParsesNpcIdentity)
{
	WorldFixture fixture;
	fixture.town_entities = {
		entity_block("town", 1, 1, "Npc", 16, 16, 4, false) +
			"npc_id = \"marnie\"\n",
		entity_block("town", 2, 1, "Npc", 16, 16, 4, false) +
			"id = \"clint\"\n",
		entity_block("town", 3, 1, "Npc"),
	};

	const TempWorld file{ "sv_world_npc_identity.toml", fixture.build() };
	World world;
	TomlWorldLoader loader;
	ASSERT_NO_THROW(loader.load(world, file.path()));

	const Map *town = world.find_map(core::MapId{ 2 });
	ASSERT_NE(town, nullptr);

	std::optional<std::string> marnie_id;
	std::optional<std::string> clint_id;
	std::optional<std::string> unlabeled_id;
	for (const auto &element : town->get_elements()) {
		if (element.type != MapElementType::Npc) {
			continue;
		}
		if (element.position.x == 1) {
			marnie_id = element.npc_id;
		} else if (element.position.x == 2) {
			clint_id = element.npc_id;
		} else if (element.position.x == 3) {
			unlabeled_id = element.npc_id;
		}
	}

	ASSERT_TRUE(marnie_id.has_value());
	EXPECT_EQ(*marnie_id, "marnie");
	ASSERT_TRUE(clint_id.has_value());
	EXPECT_EQ(*clint_id, "clint");
	EXPECT_FALSE(unlabeled_id.has_value());
}

// Comprueba que un NPC conserve su identidad lógica y que su ocupación
// provenga de las celdas exportadas.
TEST(TomlWorldLoaderTest, NpcUsesExportedCellsForOccupancy)
{
	WorldFixture fixture;
	fixture.town_npcs = {
		npc_block("town", 2, 2, "Marnie", 16, 32),
	};
	fixture.town_cells = {
		cell_block("town", 2, 2, false, false, "NPCCell", 0,
			   "Generic"),
	};

	const TempWorld file{ "sv_world_editor_npcs.toml", fixture.build() };
	World world;
	TomlWorldLoader loader;
	ASSERT_NO_THROW(loader.load(world, file.path()));

	const Map *town = world.find_map(core::MapId{ 2 });
	ASSERT_NE(town, nullptr);

	const domain::world::MapElement *marnie = nullptr;
	for (const auto &element : town->get_elements()) {
		if (element.type == MapElementType::Npc) {
			// cppcheck-suppress useStlAlgorithm
			marnie = &element;
		}
	}
	ASSERT_NE(marnie, nullptr);
	EXPECT_EQ(marnie->npc_id, std::optional<std::string>{ "marnie" });

	EXPECT_TRUE(town->is_blocked(math::Coordinate{ 2, 2 }));
	EXPECT_FALSE(town->is_blocked(math::Coordinate{ 2, 3 }));
	EXPECT_FALSE(town->is_blocked(math::Coordinate{ 3, 3 }));
}

// Comprueba que la propiedad `walkable` del tile de suelo se aplique
// directamente a la transitabilidad (por ejemplo, el agua).
TEST(TomlWorldLoaderTest, AppliesTileWalkableProperty)
{
	WorldFixture fixture;
	std::string body = "width = 3\nheight = 3\noverlays = []\nwalls = []\n"
			   "entities = []\nnpcs = []\nportals = []\n";
	for (int y = 0; y < 3; ++y) {
		for (int x = 0; x < 3; ++x) {
			body += tile_block("farm", "tiles", "Ground", x, y, 16,
					   16, 1, true, !(x == 1 && y == 1),
					   true);
		}
	}
	fixture.farm_body_override = body;

	const TempWorld file{ "sv_world_tile_collision.toml", fixture.build() };
	World world;
	TomlWorldLoader loader;
	ASSERT_NO_THROW(loader.load(world, file.path()));

	const Map *farm = world.find_map(core::MapId{ 0 });
	ASSERT_NE(farm, nullptr);
	EXPECT_FALSE(farm->is_walkable(math::Coordinate{ 1, 1 }));
	EXPECT_FALSE(farm->can_till(math::Coordinate{ 1, 1 }));
	EXPECT_TRUE(farm->is_walkable(math::Coordinate{ 0, 0 }));
	EXPECT_TRUE(farm->can_till(math::Coordinate{ 0, 0 }));
}

// Comprueba que un elemento grande use exactamente las celdas exportadas,
// sin ampliar la ocupación por el tamaño visual de su sprite.
TEST(TomlWorldLoaderTest, UsesExportedCellsForElementOccupancy)
{
	WorldFixture fixture;
	fixture.farm_entities = {
		entity_block("farm", 1, 1, "Generic", 48, 96, 5, false),
	};
	fixture.farm_cells = {
		cell_block("farm", 1, 2),
		cell_block("farm", 2, 2),
	};

	const TempWorld file{ "sv_world_entity_cells.toml", fixture.build() };
	World world;
	TomlWorldLoader loader;
	ASSERT_NO_THROW(loader.load(world, file.path()));

	const Map *farm = world.find_map(core::MapId{ 0 });
	ASSERT_NE(farm, nullptr);

	// El sprite mide 3x6 tiles, pero sólo las celdas exportadas ocupan.
	EXPECT_FALSE(farm->is_blocked(math::Coordinate{ 1, 1 }));
	EXPECT_TRUE(farm->is_blocked(math::Coordinate{ 1, 2 }));
	EXPECT_TRUE(farm->is_blocked(math::Coordinate{ 2, 2 }));
	EXPECT_FALSE(farm->is_blocked(math::Coordinate{ 1, 3 }));
}

// Comprueba que el spawn de la cama quede en un tile libre junto a ella,
// aunque la cama sea colisionable.
TEST(TomlWorldLoaderTest, BedSpawnIsAdjacentAndWalkable)
{
	WorldFixture fixture;
	fixture.home_entities = {
		entity_block("home_interior", 1, 1, "Bed", 32, 32),
	};
	fixture.home_cells = {
		cell_block("home_interior", 1, 1, false, true, "EntityCell",
			   0, "Bed"),
		cell_block("home_interior", 2, 1, false, true, "EntityCell",
			   0, "Bed"),
		cell_block("home_interior", 1, 2, false, true, "EntityCell",
			   0, "Bed"),
		cell_block("home_interior", 2, 2, false, true, "EntityCell",
			   0, "Bed"),
	};
	fixture.home_walls = { wall_block("home_interior", 0, 0) };

	const TempWorld file{ "sv_world_bed_spawn.toml", fixture.build() };
	World world;
	TomlWorldLoader loader;
	ASSERT_NO_THROW(loader.load(world, file.path()));

	auto *player = world.add_player(core::PlayerId{ 1 },
					tests::make_character("Player"));
	ASSERT_NE(player, nullptr);
	const Map *home = world.find_map(core::MapId{ 1 });
	ASSERT_NE(home, nullptr);

	// El spawn queda en una celda libre adyacente a la cama ocupada.
	const math::Coordinate spawn = player->get_position().coordinate;
	EXPECT_TRUE(home->is_walkable(spawn));
	EXPECT_FALSE(home->is_blocked(spawn));
	EXPECT_EQ(spawn, (math::Coordinate{ 1, 0 }));
}
