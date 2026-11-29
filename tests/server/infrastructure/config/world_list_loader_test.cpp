#include "server/infrastructure/config/world_list_loader.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "tests/server/support/test_files.h"

using infrastructure::config::WorldEntry;
using infrastructure::config::WorldListLoader;
using infrastructure::config::WorldLoadError;

namespace
{
std::string world_file(const std::string &name, const std::uint32_t max_players)
{
	return "[world]\nname = \"" + name + "\"\nmax_players = " +
	       std::to_string(max_players) + "\n";
}
} // namespace

// Comprueba que se lean todos los mundos válidos y se limite el máximo de jugadores.
TEST(WorldListLoaderTest, LoadsWorldsAndCapsMaxPlayers)
{
	tests::TempTomlDir dir;
	dir.add_file("small.toml", world_file("Small", 2));
	dir.add_file("large.toml", world_file("Large", 10));

	const std::vector<WorldEntry> worlds =
		WorldListLoader{}.load(dir.path(), 4);

	ASSERT_EQ(worlds.size(), 2U);
	const auto find = [&worlds](const std::string &name) -> const WorldEntry * {
		for (const auto &world : worlds) {
			if (world.name == name) {
				return &world;
			}
		}
		return nullptr;
	};

	const auto *small = find("Small");
	ASSERT_NE(small, nullptr);
	EXPECT_EQ(small->max_players, 2U);

	const auto *large = find("Large");
	ASSERT_NE(large, nullptr);
	EXPECT_EQ(large->max_players, 4U);
	EXPECT_EQ(large->path, dir.path() + "/large.toml");
}

// Comprueba que se lea sólo [world]: el resto del TOML se valida al cargar el mundo.
TEST(WorldListLoaderTest, ListsWorldWithInvalidTomlOutsideWorldSection)
{
	tests::TempTomlDir dir;
	dir.add_file("map.toml",
		     "[farm]\nesto no es una tabla TOML válida\n\n"
			     "[world]\nname = 'Lobby'\nmax_players = 2\n");

	const auto worlds = WorldListLoader{}.load(dir.path(), 4);

	ASSERT_EQ(worlds.size(), 1U);
	EXPECT_EQ(worlds[0].name, "Lobby");
	EXPECT_EQ(worlds[0].max_players, 2U);
	EXPECT_EQ(worlds[0].path, dir.path() + "/map.toml");
}

// Comprueba que se ignoren archivos no TOML, con sintaxis inválida o sin [world] válido.
TEST(WorldListLoaderTest, IgnoresInvalidFiles)
{
	tests::TempTomlDir dir;
	dir.add_file("valid.toml", world_file("Valid", 1));
	dir.add_file("broken.toml", "esto no es toml");
	dir.add_file("no_world.toml", "[tiles]\nwidth = 4\n");
	dir.add_file("zero_players.toml", world_file("Zero", 0));
	dir.add_file("notes.txt", world_file("Notes", 2));

	const auto worlds = WorldListLoader{}.load(dir.path(), 8);

	ASSERT_EQ(worlds.size(), 1U);
	EXPECT_EQ(worlds[0].name, "Valid");
}

// Comprueba que se informe un error si la carpeta no tiene mundos utilizables.
TEST(WorldListLoaderTest, ThrowsWhenNoValidWorldsExist)
{
	tests::TempTomlDir dir;
	dir.add_file("broken.toml", "esto no es toml");

	EXPECT_THROW((void)WorldListLoader{}.load(dir.path(), 4),
		     WorldLoadError);
}
