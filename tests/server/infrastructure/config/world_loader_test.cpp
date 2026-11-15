#include "server/infrastructure/config/world_loader.h"

#include <gtest/gtest.h>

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
#include "server/domain/world/map.h"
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

std::string tile_block(const std::string &prefix, const std::string &array,
		       const std::string &layer, const int x, const int y,
		       const int width = 16, const int height = 16)
{
	std::ostringstream out;
	out << "[[" << prefix << "." << array << "]]\n"
	    << "x = " << x << "\n"
	    << "y = " << y << "\n"
	    << "asset_path = \"test.png\"\n"
	    << "layer = \"" << layer << "\"\n"
	    << "sprite_x = 0\n"
	    << "sprite_y = 0\n"
	    << "sprite_width = " << width << "\n"
	    << "sprite_height = " << height << "\n";
	return out.str();
}

std::string entity_block(const std::string &prefix, const int x, const int y,
			 const std::string &type, const int width = 16,
			 const int height = 16)
{
	return tile_block(prefix, "entities", "Entity", x, y, width, height) +
	       "type = \"" + type + "\"\n";
}

std::string portal_block(const std::string &prefix, const int x, const int y,
			 const std::string &target_map, const int target_x,
			 const int target_y)
{
	std::ostringstream out;
	out << entity_block(prefix, x, y, "Portal") << "target_map = \""
	    << target_map << "\"\n"
	    << "target_x = " << target_x << "\n"
	    << "target_y = " << target_y << "\n";
	return out.str();
}

std::string editor_portal_block(const std::string &prefix, const int x,
				const int y, const std::string &destination_map,
				const int destination_level,
				const int destination_x,
				const int destination_y)
{
	std::ostringstream out;
	out << "[[" << prefix << ".portals]]\n"
	    << "x = " << x << "\n"
	    << "y = " << y << "\n"
	    << "destination_map = \"" << destination_map << "\"\n"
	    << "destination_level = " << destination_level << "\n"
	    << "destination_x = " << destination_x << "\n"
	    << "destination_y = " << destination_y << "\n";
	return out.str();
}

std::string wall_block(const std::string &prefix, const int x, const int y,
		       const int width = 16, const int height = 16)
{
	return tile_block(prefix, "walls", "Wall", x, y, width, height);
}

std::string npc_block(const std::string &prefix, const int x, const int y,
		      const std::string &name, const int width = 16,
		      const int height = 32)
{
	return tile_block(prefix, "npcs", "NPC", x, y, width, height) +
	       "name = \"" + name + "\"\n";
}

std::string overlay_block(const std::string &prefix, const int x, const int y)
{
	return tile_block(prefix, "overlays", "Overlay", x, y);
}

std::string map_body(const std::string &prefix, const int width,
		     const int height,
		     const std::vector<std::string> &walls = {},
		     const std::vector<std::string> &entities = {},
		     const std::vector<std::string> &overlays = {},
		     const std::vector<std::string> &portals = {},
		     const std::vector<std::string> &npcs = {})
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
	std::vector<std::string> home_walls;
	std::vector<std::string> home_entities;
	std::vector<std::string> home_portals;
	std::vector<std::string> home_npcs;
	std::vector<std::string> town_walls;
	std::vector<std::string> town_entities;
	std::vector<std::string> town_portals;
	std::vector<std::string> town_npcs;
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
					 farm_npcs));
		if (use_home_interiors) {
			for (int index = 1; index <= home_interior_count;
			     ++index) {
				out << "[[home_interiors]]\n"
				    << "number = " << index << "\n"
				    << map_body("home_interiors", home_width,
						home_height, home_walls,
						home_entities, {}, home_portals,
						home_npcs);
			}
		}
		if (!use_home_interiors || also_legacy_home) {
			out << "[home_interior]\n"
			    << map_body("home_interior", home_width,
					home_height, home_walls, home_entities,
					{}, home_portals, home_npcs);
		}
		out << "[town]\n"
		    << map_body("town", town_width, town_height, town_walls,
				town_entities, {}, town_portals, town_npcs);

		for (int level = 1; level <= cavern_levels; ++level) {
			out << "[[cavern_levels]]\n"
			    << "number = " << level + cavern_number_offset
			    << "\n"
			    << map_body("cavern_levels", cavern_width,
					cavern_height);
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
	EXPECT_GT(farm->get_collidables().size(), 0U);
	EXPECT_TRUE(farm->has_overlay(math::Coordinate{ 14, 14 }));
	EXPECT_TRUE(farm->has_element_type(MapElementType::Cabin));
	EXPECT_TRUE(farm->has_element_type(MapElementType::Portal));
	// La puerta de la cabaña es un portal dentro del sprite del edificio.
	EXPECT_TRUE(farm->is_blocked(math::Coordinate{ 7, 10 }));
	EXPECT_TRUE(farm->is_walkable(math::Coordinate{ 7, 10 }));

	const std::optional<domain::world::MapPosition> farm_to_town =
		farm->portal_at(math::Coordinate{ 34, 10 });
	ASSERT_TRUE(farm_to_town.has_value());
	EXPECT_EQ(farm_to_town->map_id, core::MapId{ 2 });
	EXPECT_EQ(farm_to_town->coordinate, (math::Coordinate{ 1, 10 }));

	const Map *home = world.find_map(core::MapId{ 1 });
	ASSERT_NE(home, nullptr);
	EXPECT_EQ(home->get_type(), MapType::HomeInterior);
	EXPECT_EQ(home->bed_count(), 1U);
	EXPECT_TRUE(home->has_element_type(MapElementType::Bed));
	// El borde superior debe estar cerrado en todo el ancho. Antes faltaban
	// las dos últimas columnas y se podía caminar fuera de la habitación.
	for (int x = 0; x < home->get_width(); ++x) {
		EXPECT_TRUE(home->is_blocked(math::Coordinate{ x, 6 }))
			<< "hueco en la pared superior, x=" << x;
	}

	const Map *town = world.find_map(core::MapId{ 2 });
	ASSERT_NE(town, nullptr);
	EXPECT_EQ(town->get_type(), MapType::Town);
	EXPECT_EQ(town->get_width(), 35);
	EXPECT_EQ(town->get_height(), 30);
	// Los NPCs exportados por el editor ahora forman parte del mapa.
	EXPECT_TRUE(town->has_element_type(MapElementType::Npc));
	EXPECT_TRUE(town->is_blocked(math::Coordinate{ 11, 8 }));

	const std::optional<domain::world::MapPosition> town_to_farm =
		town->portal_at(math::Coordinate{ 0, 10 });
	ASSERT_TRUE(town_to_farm.has_value());
	EXPECT_EQ(town_to_farm->map_id, core::MapId{ 0 });
	EXPECT_EQ(town_to_farm->coordinate, (math::Coordinate{ 33, 10 }));

	const Map *first_cavern = world.find_map(core::MapId{ 3 });
	ASSERT_NE(first_cavern, nullptr);
	EXPECT_EQ(first_cavern->get_type(), MapType::Cavern);

	const std::optional<domain::world::MapPosition> cavern_to_farm =
		first_cavern->portal_at(math::Coordinate{ 11, 0 });
	ASSERT_TRUE(cavern_to_farm.has_value());
	EXPECT_EQ(cavern_to_farm->map_id, core::MapId{ 0 });
	EXPECT_EQ(cavern_to_farm->coordinate, (math::Coordinate{ 11, 28 }));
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
		editor_portal_block("farm", 4, 2, "HomeInterior", -1, 2, 2),
		editor_portal_block("farm", 0, 2, "HomeInterior", 2, 3, 3),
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

// Comprueba el tratamiento del loader para una entidad ubicada fuera de los límites del mapa.
TEST(TomlWorldLoaderTest, LoadsEntityOutsideMapBounds)
{
	WorldFixture fixture;
	fixture.farm_entities = {
		entity_block("farm", 4, 4, "Cabin", 48, 64),
	};
	expect_load(fixture.build());
}

// Comprueba que varias entradas para la misma coordenada no impidan cargar el mapa.
TEST(TomlWorldLoaderTest, LoadsDuplicateTileCoordinates)
{
	WorldFixture fixture;
	std::string body = "width = 2\nheight = 2\noverlays = []\nwalls = []\n"
			   "entities = []\n";
	body += tile_block("farm", "tiles", "Ground", 0, 0);
	body += tile_block("farm", "tiles", "Ground", 1, 0);
	body += tile_block("farm", "tiles", "Ground", 0, 1);
	body += tile_block("farm", "tiles", "Ground", 0, 0);
	fixture.farm_body_override = body;
	expect_load(fixture.build());
}

// Comprueba que el mapa pueda cargarse aunque el arreglo de tiles no cubra todas las coordenadas.
TEST(TomlWorldLoaderTest, LoadsMapWithIncompleteTileArray)
{
	WorldFixture fixture;
	std::string body = "width = 3\nheight = 3\noverlays = []\nwalls = []\n"
			   "entities = []\n";
	body += tile_block("farm", "tiles", "Ground", 0, 0);
	fixture.farm_body_override = body;
	expect_load(fixture.build());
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
		entity_block("town", 1, 1, "Npc") + "npc_id = \"marnie\"\n",
		entity_block("town", 2, 1, "Npc") + "id = \"clint\"\n",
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

// Comprueba que la colisión de un NPC use su posición y no el tamaño del sprite.
TEST(TomlWorldLoaderTest, LoadsEditorNpcsCollidingOnlyAtTheirPosition)
{
	WorldFixture fixture;
	fixture.town_npcs = {
		npc_block("town", 2, 2, "Marnie", 32, 32),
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
	EXPECT_FALSE(town->is_blocked(math::Coordinate{ 3, 2 }));
}

// Comprueba que el spawn de la cama quede en un tile libre junto a ella,
// aunque la cama sea colisionable.
TEST(TomlWorldLoaderTest, BedSpawnIsAdjacentAndWalkable)
{
	WorldFixture fixture;
	fixture.home_entities = {
		entity_block("home_interior", 1, 1, "Bed", 32, 32),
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

	// Aunque el sprite de la cama mida 32x32, colisiona en su posición (1,1).
	const math::Coordinate spawn = player->get_position().coordinate;
	EXPECT_TRUE(home->is_walkable(spawn));
	EXPECT_FALSE(home->is_blocked(spawn));
	EXPECT_EQ(spawn, (math::Coordinate{ 1, 2 }));
}
