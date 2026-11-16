#include "server/infrastructure/config/config_loader.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace
{
class TempConfig {
    public:
	TempConfig(std::string filename, const std::string &contents)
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

	~TempConfig()
	{
		std::error_code error;
		std::filesystem::remove(path_, error);
	}

	TempConfig(const TempConfig &) = delete;
	TempConfig &operator=(const TempConfig &) = delete;

	[[nodiscard]] std::string path() const
	{
		return path_.string();
	}

    private:
	std::filesystem::path path_;
};
} // namespace

// Comprueba que la configuración TOML del proyecto cargue sus valores principales.
TEST(TomlConfigLoaderTest, LoadsBundledConfiguration)
{
	infrastructure::config::TomlConfigLoader loader;
	const auto config = loader.load(SV_TEST_CONFIG_FILE);

	EXPECT_EQ(config.version, 1);
	EXPECT_EQ(config.game.day_speed, domain::config::DaySpeed::Medium);
	EXPECT_EQ(config.game.max_players, 4U);
	EXPECT_EQ(config.game.tick_rate, 30U);
	EXPECT_EQ(config.game.map_path, "maps/mundo_1_jugadores.toml");
	EXPECT_EQ(config.time.real_minutes_per_day, 14U);
	EXPECT_DOUBLE_EQ(config.time.game_minutes_per_real_second(),
			 1200.0 / (14.0 * 60.0));

	EXPECT_EQ(config.player.initial_health, 200);
	EXPECT_EQ(config.player.initial_energy, 200);
	EXPECT_EQ(config.player.max_health, 200);
	EXPECT_EQ(config.player.max_energy, 200);
	EXPECT_EQ(config.player.initial_gold_min, 0);
	EXPECT_EQ(config.player.initial_gold_max, 100);
	EXPECT_EQ(config.player.weapon_damage, 10);
	EXPECT_EQ(config.player.action_energy_cost, 5);
	EXPECT_DOUBLE_EQ(config.player.move_speed_tiles_per_second, 4.0);

	const auto coal = config.prices.materials.at("coal");
	EXPECT_EQ(coal.buy, 10);
	EXPECT_EQ(coal.sell, 5);

	const auto strawberry = config.prices.crops.at("strawberry");
	EXPECT_EQ(strawberry.buy, 25);
	EXPECT_EQ(strawberry.sell, 12);

	const auto chest = config.prices.decorations.at("chest");
	EXPECT_EQ(chest.buy, 100);
	EXPECT_EQ(chest.sell, 50);

	const auto skeleton = config.enemies.at("skeleton");
	EXPECT_EQ(skeleton.health, 50);
	EXPECT_EQ(skeleton.damage, 5);
	EXPECT_DOUBLE_EQ(skeleton.speed_multiplier, 1.0);
	EXPECT_EQ(skeleton.spawn_weight, 50);
	EXPECT_EQ(skeleton.min_group, 1);
	EXPECT_EQ(skeleton.max_group, 1);
	EXPECT_DOUBLE_EQ(skeleton.revive_seconds, 8.0);

	const auto orc = config.enemies.at("orc");
	EXPECT_EQ(orc.min_group, 3);
	EXPECT_EQ(orc.max_group, 6);
	EXPECT_DOUBLE_EQ(orc.drop_chance, 0.20);
	EXPECT_EQ(orc.gold_reward, 10);

	const auto vampire = config.enemies.at("vampire_female");
	EXPECT_EQ(vampire.health, 80);
	EXPECT_EQ(vampire.damage, 8);
	EXPECT_DOUBLE_EQ(vampire.speed_multiplier, 1.5);

	EXPECT_DOUBLE_EQ(config.enemy_ai.move_speed_tiles_per_second, 2.0);
	EXPECT_DOUBLE_EQ(config.enemy_ai.aggro_radius, 6.0);
	EXPECT_EQ(config.enemy_ai.groups_per_zone, 1U);
	EXPECT_DOUBLE_EQ(config.enemy_ai.attack_radius, 1.5);
	EXPECT_DOUBLE_EQ(config.enemy_ai.attack_cooldown_seconds, 1.2);

	EXPECT_DOUBLE_EQ(config.combat.player_attack_radius, 1.5);
	EXPECT_DOUBLE_EQ(config.dungeon.chests.spawn_chance, 0.35);
	EXPECT_EQ(config.dungeon.chests.max_per_map, 1U);
	EXPECT_EQ(config.dungeon.chests.gold_min, 20);
	EXPECT_EQ(config.dungeon.chests.gold_max, 80);
	EXPECT_DOUBLE_EQ(config.dungeon.chests.interaction_radius, 2.0);

	EXPECT_EQ(config.skull.health, 99999);
	EXPECT_EQ(config.skull.damage_flame_green, 10);
	EXPECT_DOUBLE_EQ(config.skull.speed_flame_green, 0.5);
	EXPECT_EQ(config.skull.spawn_weight, 5);

	const auto spikes = config.traps.at("spikes");
	EXPECT_EQ(spikes.damage, 8);
	EXPECT_EQ(spikes.activation_ms, 2000U);
	EXPECT_EQ(spikes.cooldown_ms, 1000U);

	EXPECT_DOUBLE_EQ(config.quality_multipliers.at("perfect"), 8.0);
	EXPECT_EQ(config.animals.at("cow").max_per_farm, 5U);
	EXPECT_EQ(config.market.robin_catalog_size, 7U);
	EXPECT_EQ(config.community_center.money_reward_donation, 10000);
}

// Comprueba que se apliquen valores predeterminados cuando faltan secciones opcionales.
TEST(TomlConfigLoaderTest, UsesDefaultsWhenOptionalSectionsAreMissing)
{
	const TempConfig file{ "sv_config_defaults.toml", "version = 1\n" };
	infrastructure::config::TomlConfigLoader loader;

	const auto config = loader.load(file.path());

	EXPECT_EQ(config.game.day_speed, domain::config::DaySpeed::Medium);
	EXPECT_EQ(config.game.max_players, 4U);
	EXPECT_EQ(config.game.tick_rate, 30U);
	EXPECT_EQ(config.game.map_path, "maps/mundo_1_jugadores.toml");
	EXPECT_EQ(config.player.initial_health, 200);
	EXPECT_EQ(config.player.initial_gold_min, 0);
	EXPECT_EQ(config.player.initial_gold_max, 100);
	EXPECT_EQ(config.player.weapon_damage, 10);
	EXPECT_DOUBLE_EQ(config.player.move_speed_tiles_per_second, 4.0);
	EXPECT_TRUE(config.prices.materials.empty());
	EXPECT_FALSE(config.enemies.empty());
	EXPECT_EQ(config.enemies.at("skeleton").health, 50);
	EXPECT_EQ(config.enemies.at("orc").min_group, 3);
	EXPECT_EQ(config.enemy_ai.aggro_radius, 6.0);
	EXPECT_DOUBLE_EQ(config.enemy_ai.attack_radius, 1.5);
	EXPECT_DOUBLE_EQ(config.combat.player_attack_radius, 1.5);
	EXPECT_EQ(config.dungeon.chests.gold_min, 20);
}

// Comprueba que se rechace un rango de oro inicial inválido en la configuración.
TEST(TomlConfigLoaderTest, RejectsInvalidInitialGoldRange)
{
	const TempConfig file{ "sv_config_invalid_gold_range.toml",
			       "version = 1\n"
			       "[player]\n"
			       "initial_gold_min = 10\n"
			       "initial_gold_max = 5\n" };
	infrastructure::config::TomlConfigLoader loader;

	EXPECT_THROW((void)loader.load(file.path()),
		     infrastructure::config::ConfigError);
}

// Comprueba que se rechace una ruta de mapa vacía.
TEST(TomlConfigLoaderTest, RejectsEmptyMapPath)
{
	const TempConfig file{ "sv_config_empty_map_path.toml",
			       "version = 1\n"
			       "[game]\n"
			       "map_path = \"\"\n" };
	infrastructure::config::TomlConfigLoader loader;

	EXPECT_THROW((void)loader.load(file.path()),
		     infrastructure::config::ConfigError);
}

// Comprueba que se rechace una velocidad de día no válida.
TEST(TomlConfigLoaderTest, RejectsInvalidDaySpeed)
{
	const TempConfig file{ "sv_config_invalid_speed.toml",
			       "version = 1\n"
			       "[game]\n"
			       "day_speed = \"turbo\"\n" };
	infrastructure::config::TomlConfigLoader loader;

	EXPECT_THROW((void)loader.load(file.path()),
		     infrastructure::config::ConfigError);
}

// Comprueba que la velocidad seleccionada determine la duración configurada del día.
TEST(TomlConfigLoaderTest, UsesDurationForSelectedDaySpeed)
{
	const TempConfig file{ "sv_config_slow_day.toml",
			       "version = 1\n"
			       "[game]\n"
			       "day_speed = \"slow\"\n"
			       "[time.day_speeds]\n"
			       "slow = 21\n"
			       "medium = 14\n"
			       "fast = 7\n" };
	infrastructure::config::TomlConfigLoader loader;

	const auto config = loader.load(file.path());

	EXPECT_EQ(config.time.real_minutes_per_day, 21U);
	EXPECT_DOUBLE_EQ(config.time.game_minutes_per_real_second(),
			 1200.0 / (21.0 * 60.0));
}

// Comprueba que no se acepte una duración real del día igual a cero.
TEST(TomlConfigLoaderTest, RejectsZeroRealDayDuration)
{
	const TempConfig file{ "sv_config_zero_day_duration.toml",
			       "version = 1\n"
			       "[time.day_speeds]\n"
			       "medium = 0\n" };
	infrastructure::config::TomlConfigLoader loader;

	EXPECT_THROW((void)loader.load(file.path()),
		     infrastructure::config::ConfigError);
}

// Comprueba que un archivo TOML mal formado produzca un error de carga.
TEST(TomlConfigLoaderTest, RejectsMalformedToml)
{
	const TempConfig file{ "sv_config_malformed.toml", "version = 1\n"
							   "[player\n" };
	infrastructure::config::TomlConfigLoader loader;

	EXPECT_THROW((void)loader.load(file.path()),
		     infrastructure::config::ConfigError);
}
