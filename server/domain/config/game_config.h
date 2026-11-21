//
// Created by avril on 14/10/26.
//

#ifndef STARDEW_VALLEY_GAME_CONFIG_H
#define STARDEW_VALLEY_GAME_CONFIG_H
#include <cstdint>
#include <string>
#include <unordered_map>

namespace domain::config
{
enum class DaySpeed { Slow, Medium, Fast };

struct ProductPrice {
	std::int32_t buy{ 0 };
	std::int32_t sell{ 0 };
};

using PriceTable = std::unordered_map<std::string, ProductPrice>;

/**
 * @brief Valores numéricos configurables del juego.
 */
struct GameConfig {
	std::int32_t version{ 1 };

	struct Player {
		std::int32_t initial_health{ 200 };
		std::int32_t initial_energy{ 200 };
		std::int32_t initial_gold_min{ 0 };
		std::int32_t initial_gold_max{ 100 };
		std::int32_t max_health{ 200 };
		std::int32_t max_energy{ 200 };
		std::int32_t weapon_damage{ 10 };
		std::int32_t action_energy_cost{ 5 };
		double move_speed_tiles_per_second{ 4.0 };
	} player;

	struct TimeConfig {
		std::uint32_t minutes_per_day = 1200;
		std::uint32_t day_start_hour = 6;
		std::uint32_t day_end_hour = 2;
		std::uint32_t real_minutes_per_day = 14;

		/**
		 * @brief Convierte la duración del día a velocidad del reloj.
		 *
		 * @return Minutos de juego que transcurren por segundo real.
		 */
		[[nodiscard]] double
		game_minutes_per_real_second() const noexcept
		{
			return static_cast<double>(minutes_per_day) /
			       (real_minutes_per_day * 60.0);
		}
	} time;

	struct Game {
		DaySpeed day_speed{ DaySpeed::Medium };
		std::uint32_t max_players{ 4 };
		std::uint32_t tick_rate{ 30 };

		/**
		 * @brief Ruta al TOML del mundo generado por el editor.
		 */
		std::string map_path{ "maps/mundo_1_jugadores.toml" };

		/**
		 * @brief Carpeta con los mapas exportados por el editor.
		 */
		std::string maps_dir{ "maps" };
	} game;

	struct Prices {
		PriceTable materials;
		PriceTable crops;
		PriceTable animal_products;
		PriceTable animals;
		PriceTable seeds;
		PriceTable decorations;
	} prices;

	/**
	 * @brief Comportamiento de una piedra con mineral.
	 */
	struct MineralStats {
		std::int32_t spawn_weight{ 0 };
		std::int32_t hits{ 1 };
		double break_chance{ 0.0 };
		double orc_herd_chance{ 0.0 };
		std::int32_t min_cavern_level{ 0 };
	};

	/**
	 * @brief Configuración del sistema de minería.
	 */
	struct Mining {
		double action_radius{ 2.5 };
		double spawn_density{ 0.08 };
		std::uint32_t max_nodes_per_zone{ 8 };
		std::unordered_map<std::string, MineralStats> minerals{
			{ "coal", MineralStats{ .spawn_weight = 60,
						.hits = 1,
						.break_chance = 0.0,
						.orc_herd_chance = 0.0,
						.min_cavern_level = 0 } },
			{ "lapis_lazuli",
			  MineralStats{ .spawn_weight = 25,
					.hits = 2,
					.break_chance = 0.15,
					.orc_herd_chance = 0.0,
					.min_cavern_level = 0 } },
			{ "silver", MineralStats{ .spawn_weight = 12,
						  .hits = 3,
						  .break_chance = 0.0,
						  .orc_herd_chance = 0.10,
						  .min_cavern_level = 0 } },
			{ "gold", MineralStats{ .spawn_weight = 3,
						.hits = 4,
						.break_chance = 0.0,
						.orc_herd_chance = 0.0,
						.min_cavern_level = 5 } },
		};
	} mining;

	struct EnemyStats {
		std::int32_t health{ 0 };
		std::int32_t damage{ 0 };
		double speed_multiplier{ 1.0 };
		std::int32_t spawn_weight{ 0 };
		std::int32_t min_group{ 1 };
		std::int32_t max_group{ 1 };
		std::int32_t min_cavern_level{ 0 };
		double revive_seconds{ 0.0 };
		double drop_chance{ 0.0 };
		std::int32_t gold_reward{ 0 };
	};

	struct SkullStats {
		std::int32_t health{ 99999 };
		std::int32_t damage_flame_blue{ 5 };
		std::int32_t damage_flame_green{ 10 };
		double speed_flame_blue{ 1.0 };
		double speed_flame_green{ 0.5 };
		std::int32_t spawn_weight{ 5 };
		std::int32_t min_cavern_level{ 1 };
	};

	struct Frenzy {
		double female_speed_multiplier{ 1.0 };
		double male_damage_multiplier{ 1.0 };
	};

	struct EnemyAI {
		double move_speed_tiles_per_second{ 2.0 };
		double aggro_radius{ 6.0 };
		std::uint32_t groups_per_zone{ 1 };
		double blood_radius{ 3.0 };
		double blood_revive_seconds{ 6.0 };
		double grave_health_fraction{ 0.20 };
		double attack_radius{ 1.5 };
		double attack_cooldown_seconds{ 1.2 };
	};

	struct Combat {
		double player_attack_radius{ 1.5 };
	};

	struct Dungeon {
		struct Chests {
			double spawn_chance{ 0.35 };
			std::uint32_t max_per_map{ 1 };
			std::int32_t gold_min{ 20 };
			std::int32_t gold_max{ 80 };
			double interaction_radius{ 2.0 };
		} chests;
	};

	std::unordered_map<std::string, EnemyStats> enemies{
		{ "skeleton", EnemyStats{ .health = 50,
					  .damage = 5,
					  .speed_multiplier = 1.0,
					  .spawn_weight = 50,
					  .min_group = 1,
					  .max_group = 1,
					  .min_cavern_level = 1,
					  .revive_seconds = 8.0,
					  .drop_chance = 0.0,
					  .gold_reward = 0 } },
		{ "orc", EnemyStats{ .health = 100,
				     .damage = 10,
				     .speed_multiplier = 1.0,
				     .spawn_weight = 30,
				     .min_group = 3,
				     .max_group = 6,
				     .min_cavern_level = 1,
				     .drop_chance = 0.20,
				     .gold_reward = 10 } },
		{ "vampire_female", EnemyStats{ .health = 80,
						.damage = 8,
						.speed_multiplier = 1.5,
						.spawn_weight = 15,
						.min_group = 1,
						.max_group = 1,
						.min_cavern_level = 1,
						.revive_seconds = 0.0,
						.drop_chance = 0.0,
						.gold_reward = 0 } },
		{ "vampire_male", EnemyStats{ .health = 120,
					      .damage = 15,
					      .speed_multiplier = 1.0,
					      .spawn_weight = 15,
					      .min_group = 1,
					      .max_group = 1,
					      .min_cavern_level = 1,
					      .revive_seconds = 0.0,
					      .drop_chance = 0.0,
					      .gold_reward = 0 } },
	};
	SkullStats skull;
	Frenzy frenzy;
	EnemyAI enemy_ai;
	Combat combat;
	Dungeon dungeon;

	struct TrapStats {
		std::int32_t damage{ 0 };
		std::uint32_t activation_ms{ 0 };
		std::uint32_t cooldown_ms{ 0 };
	};
	std::unordered_map<std::string, TrapStats> traps;

	std::unordered_map<std::string, double> quality_multipliers;

	struct AnimalStats {
		std::uint32_t max_per_farm{ 0 };
		std::uint32_t production_days{ 1 };
		double move_speed_tiles_per_second{ 1.0 };
		double pause_min_seconds{ 1.0 };
		double pause_max_seconds{ 3.0 };
	};
	std::unordered_map<std::string, AnimalStats> animals;

	struct Market {
		std::uint32_t robin_catalog_size{ 7 };
	} market;

	struct CommunityCenter {
		std::uint32_t crops_reward_seeds_each{ 5 };
		std::int32_t metals_reward_gold{ 500 };
		double combat_reward_health_pct{ 0.25 };
		double combat_reward_energy_pct{ 0.25 };
		std::int32_t money_reward_donation{ 10000 };
		double money_reward_discount{ 0.50 };
		double money_reward_sell_bonus{ 2.00 };
	} community_center;
};
} // namespace domain::config

#endif //STARDEW_VALLEY_GAME_CONFIG_H
