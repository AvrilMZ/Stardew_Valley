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
		std::int32_t initial_health{ 100 };
		std::int32_t initial_energy{ 100 };
		std::int32_t initial_gold_min{ 0 };
		std::int32_t initial_gold_max{ 100 };
		std::int32_t max_health{ 200 };
		std::int32_t max_energy{ 200 };
		std::int32_t weapon_damage{ 10 };
		double move_speed_tiles_per_second{ 4.0 };
	} player;

	struct Game {
		DaySpeed day_speed{ DaySpeed::Medium };
		std::uint32_t max_players{ 4 };
		std::uint32_t tick_rate{ 30 };
	} game;

	struct Prices {
		PriceTable materials;
		PriceTable crops;
		PriceTable animal_products;
		PriceTable animals;
		PriceTable seeds;
	} prices;

	struct EnemyStats {
		std::int32_t health{ 0 };
		std::int32_t damage{ 0 };
		double speed_multiplier{ 1.0 };
	};

	struct SkullStats {
		std::int32_t health{ 99999 };
		std::int32_t damage_flame_blue{ 5 };
		std::int32_t damage_flame_green{ 10 };
		double speed_flame_blue{ 1.0 };
		double speed_flame_green{ 0.5 };
	};

	struct Frenzy {
		double female_speed_multiplier{ 1.0 };
		double male_damage_multiplier{ 1.0 };
	};

	std::unordered_map<std::string, EnemyStats> enemies;
	SkullStats skull;
	Frenzy frenzy;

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
