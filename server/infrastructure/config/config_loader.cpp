#include "config_loader.h"

#include <toml++/toml.hpp>

#include "server/infrastructure/config/toml_utils.h"

#include <string>
#include <string_view>

namespace infrastructure::config
{
domain::config::DaySpeed
TomlConfigLoader::read_day_speed(const toml::table &table)
{
	const std::string value =
		TomlUtils::get(table, "day_speed", std::string{ "medium" });
	if (value == "slow") {
		return domain::config::DaySpeed::Slow;
	}
	if (value == "fast") {
		return domain::config::DaySpeed::Fast;
	}
	return domain::config::DaySpeed::Medium;
}

void TomlConfigLoader::load_prices(
	const toml::table &prices, const std::string_view category,
	domain::config::GameConfig::PriceTable &target)
{
	const toml::table *table = prices[category].as_table();
	if (table == nullptr) {
		return;
	}
	for (const auto &[key, node] : *table) {
		if (const toml::table *product = node.as_table()) {
			target.emplace(std::string{ key.str() },
				       domain::config::ProductPrice{
					       .buy = TomlUtils::get(
						       *product, "buy",
						       std::int32_t{ 0 }),
					       .sell = TomlUtils::get(
						       *product, "sell",
						       std::int32_t{ 0 }),
				       });
		}
	}
}

void TomlConfigLoader::parse_player(const toml::table &table,
				    domain::config::GameConfig &config)
{
	domain::config::GameConfig::Player &values = config.player;
	values.initial_health =
		TomlUtils::get(table, "initial_health", values.initial_health);
	values.initial_energy =
		TomlUtils::get(table, "initial_energy", values.initial_energy);
	values.initial_gold_min = TomlUtils::get(table, "initial_gold_min",
						 values.initial_gold_min);
	values.initial_gold_max = TomlUtils::get(table, "initial_gold_max",
						 values.initial_gold_max);
	values.max_health =
		TomlUtils::get(table, "max_health", values.max_health);
	values.max_energy =
		TomlUtils::get(table, "max_energy", values.max_energy);
	values.weapon_damage =
		TomlUtils::get(table, "weapon_damage", values.weapon_damage);
	values.action_energy_cost = TomlUtils::get(table, "action_energy_cost",
						   values.action_energy_cost);
	values.move_speed_tiles_per_second =
		TomlUtils::get(table, "move_speed_tiles_per_second",
			       values.move_speed_tiles_per_second);
	values.interaction_radius = TomlUtils::get(table, "interaction_radius",
						   values.interaction_radius);
}

void TomlConfigLoader::parse_game(const toml::table &table,
				  domain::config::GameConfig &config)
{
	domain::config::GameConfig::Game &values = config.game;
	values.max_players =
		TomlUtils::get(table, "max_players", values.max_players);
	values.tick_rate = TomlUtils::get(table, "tick_rate", values.tick_rate);
	values.maps_dir = TomlUtils::get(table, "maps_dir", values.maps_dir);
	values.saves_dir = TomlUtils::get(table, "saves_dir", values.saves_dir);
	values.day_speed = read_day_speed(table);
}

void TomlConfigLoader::parse_time(const toml::table &table,
				  domain::config::GameConfig &config)
{
	const toml::table *day_speeds = table["day_speeds"].as_table();
	if (day_speeds == nullptr) {
		return;
	}

	std::string_view selected_speed;
	switch (config.game.day_speed) {
	case domain::config::DaySpeed::Slow:
		selected_speed = "slow";
		break;
	case domain::config::DaySpeed::Medium:
		selected_speed = "medium";
		break;
	case domain::config::DaySpeed::Fast:
		selected_speed = "fast";
		break;
	}
	config.time.real_minutes_per_day = TomlUtils::get(
		*day_speeds, selected_speed, config.time.real_minutes_per_day);
}

void TomlConfigLoader::parse_prices(const toml::table &table,
				    domain::config::GameConfig &config)
{
	load_prices(table, "materials", config.prices.materials);
	load_prices(table, "crops", config.prices.crops);
	load_prices(table, "animal_products", config.prices.animal_products);
	load_prices(table, "animals", config.prices.animals);
	load_prices(table, "seeds", config.prices.seeds);
	load_prices(table, "decorations", config.prices.decorations);
}

void TomlConfigLoader::parse_mining(const toml::table &table,
				    domain::config::GameConfig &config)
{
	domain::config::GameConfig::Mining &values = config.mining;
	values.action_radius =
		TomlUtils::get(table, "action_radius", values.action_radius);
	values.spawn_density =
		TomlUtils::get(table, "spawn_density", values.spawn_density);
	values.max_nodes_per_zone = TomlUtils::get(table, "max_nodes_per_zone",
						   values.max_nodes_per_zone);

	const toml::table *minerals = table["minerals"].as_table();
	if (minerals == nullptr) {
		return;
	}
	for (const auto &[key, node] : *minerals) {
		const toml::table *stats = node.as_table();
		if (stats == nullptr) {
			continue;
		}
		const std::string id{ key.str() };
		domain::config::GameConfig::MineralStats &mineral =
			values.minerals[id];
		mineral.spawn_weight = TomlUtils::get(*stats, "spawn_weight",
						      mineral.spawn_weight);
		mineral.hits = TomlUtils::get(*stats, "hits", mineral.hits);
		mineral.break_chance = TomlUtils::get(*stats, "break_chance",
						      mineral.break_chance);
		mineral.orc_herd_chance = TomlUtils::get(
			*stats, "orc_herd_chance", mineral.orc_herd_chance);
		mineral.min_cavern_level = TomlUtils::get(
			*stats, "min_cavern_level", mineral.min_cavern_level);
	}
}

void TomlConfigLoader::parse_enemies(const toml::table &table,
				     domain::config::GameConfig &config)
{
	for (const auto &[key, node] : table) {
		const toml::table *enemy = node.as_table();
		if (enemy == nullptr) {
			continue;
		}
		const std::string name{ key.str() };

		if (name == "skull") {
			domain::config::GameConfig::SkullStats &values =
				config.skull;
			values.health =
				TomlUtils::get(*enemy, "health", values.health);
			values.damage_flame_blue =
				TomlUtils::get(*enemy, "damage_flame_blue",
					       values.damage_flame_blue);
			values.damage_flame_green =
				TomlUtils::get(*enemy, "damage_flame_green",
					       values.damage_flame_green);
			values.speed_flame_blue =
				TomlUtils::get(*enemy, "speed_flame_blue",
					       values.speed_flame_blue);
			values.speed_flame_green =
				TomlUtils::get(*enemy, "speed_flame_green",
					       values.speed_flame_green);
			values.spawn_weight = TomlUtils::get(
				*enemy, "spawn_weight", values.spawn_weight);
			values.min_cavern_level =
				TomlUtils::get(*enemy, "min_cavern_level",
					       values.min_cavern_level);
			continue;
		}

		if (name == "frenzy") {
			domain::config::GameConfig::Frenzy &values =
				config.frenzy;
			values.female_speed_multiplier = TomlUtils::get(
				*enemy, "female_speed_multiplier",
				values.female_speed_multiplier);
			values.male_damage_multiplier =
				TomlUtils::get(*enemy, "male_damage_multiplier",
					       values.male_damage_multiplier);
			continue;
		}

		domain::config::GameConfig::EnemyStats values;
		if (const auto existing = config.enemies.find(name);
		    existing != config.enemies.end()) {
			values = existing->second;
		}
		values.health = TomlUtils::get(*enemy, "health", values.health);
		values.damage = TomlUtils::get(*enemy, "damage", values.damage);
		values.speed_multiplier = TomlUtils::get(
			*enemy, "speed_multiplier", values.speed_multiplier);
		values.spawn_weight = TomlUtils::get(*enemy, "spawn_weight",
						     values.spawn_weight);
		values.min_group =
			TomlUtils::get(*enemy, "min_group", values.min_group);
		values.max_group =
			TomlUtils::get(*enemy, "max_group", values.max_group);
		values.min_cavern_level = TomlUtils::get(
			*enemy, "min_cavern_level", values.min_cavern_level);
		values.revive_seconds = TomlUtils::get(*enemy, "revive_seconds",
						       values.revive_seconds);
		values.drop_chance = TomlUtils::get(*enemy, "drop_chance",
						    values.drop_chance);
		values.gold_reward = TomlUtils::get(*enemy, "gold_reward",
						    values.gold_reward);
		config.enemies.insert_or_assign(name, values);
	}
}

void TomlConfigLoader::parse_enemy_ai(const toml::table &table,
				      domain::config::GameConfig &config)
{
	domain::config::GameConfig::EnemyAI &values = config.enemy_ai;
	values.move_speed_tiles_per_second =
		TomlUtils::get(table, "move_speed_tiles_per_second",
			       values.move_speed_tiles_per_second);
	values.aggro_radius =
		TomlUtils::get(table, "aggro_radius", values.aggro_radius);
	values.groups_per_zone = TomlUtils::get(table, "groups_per_zone",
						values.groups_per_zone);
	values.blood_radius =
		TomlUtils::get(table, "blood_radius", values.blood_radius);
	values.blood_revive_seconds = TomlUtils::get(
		table, "blood_revive_seconds", values.blood_revive_seconds);
	values.grave_health_fraction = TomlUtils::get(
		table, "grave_health_fraction", values.grave_health_fraction);
	values.attack_radius =
		TomlUtils::get(table, "attack_radius", values.attack_radius);
	values.attack_cooldown_seconds =
		TomlUtils::get(table, "attack_cooldown_seconds",
			       values.attack_cooldown_seconds);
}

void TomlConfigLoader::parse_combat(const toml::table &table,
				    domain::config::GameConfig &config)
{
	config.combat.player_attack_radius =
		TomlUtils::get(table, "player_attack_radius",
			       config.combat.player_attack_radius);
}

void TomlConfigLoader::parse_dungeon(const toml::table &table,
				     domain::config::GameConfig &config)
{
	const toml::table *chests = table["chests"].as_table();
	if (chests == nullptr) {
		return;
	}
	domain::config::GameConfig::Dungeon::Chests &values =
		config.dungeon.chests;
	values.spawn_chance =
		TomlUtils::get(*chests, "spawn_chance", values.spawn_chance);
	values.max_per_map =
		TomlUtils::get(*chests, "max_per_map", values.max_per_map);
	values.gold_min = TomlUtils::get(*chests, "gold_min", values.gold_min);
	values.gold_max = TomlUtils::get(*chests, "gold_max", values.gold_max);
}

void TomlConfigLoader::parse_traps(const toml::table &table,
				   domain::config::GameConfig &config)
{
	for (const auto &[key, node] : table) {
		const toml::table *trap = node.as_table();
		if (trap == nullptr) {
			continue;
		}
		const std::string name{ key.str() };
		domain::config::GameConfig::TrapStats values;
		values.damage = TomlUtils::get(*trap, "damage", values.damage);
		values.activation_ms = TomlUtils::get(*trap, "activation_ms",
						      values.activation_ms);
		values.cooldown_ms = TomlUtils::get(*trap, "cooldown_ms",
						    values.cooldown_ms);
		values.spawn_chance = TomlUtils::get(*trap, "spawn_chance",
						     values.spawn_chance);
		config.traps.emplace(name, values);
	}
}

void TomlConfigLoader::parse_quality_multipliers(
	const toml::table &table, domain::config::GameConfig &config)
{
	for (const auto &[key, node] : table) {
		config.quality_multipliers.emplace(
			std::string{ key.str() },
			node.value<double>().value_or(1.0));
	}
}

void TomlConfigLoader::parse_animals(const toml::table &table,
				     domain::config::GameConfig &config)
{
	for (const auto &[key, node] : table) {
		const toml::table *animal = node.as_table();
		if (animal == nullptr) {
			continue;
		}
		const std::string name{ key.str() };
		domain::config::GameConfig::AnimalStats values;
		values.max_per_farm = TomlUtils::get(*animal, "max_per_farm",
						     values.max_per_farm);
		values.production_days = TomlUtils::get(
			*animal, "production_days", values.production_days);
		values.move_speed_tiles_per_second =
			TomlUtils::get(*animal, "move_speed_tiles_per_second",
				       values.move_speed_tiles_per_second);
		values.pause_min_seconds = TomlUtils::get(
			*animal, "pause_min_seconds", values.pause_min_seconds);
		values.pause_max_seconds = TomlUtils::get(
			*animal, "pause_max_seconds", values.pause_max_seconds);
		config.animals.emplace(name, values);
	}
}

void TomlConfigLoader::parse_market(const toml::table &table,
				    domain::config::GameConfig &config)
{
	config.market.robin_catalog_size = TomlUtils::get(
		table, "robin_catalog_size", config.market.robin_catalog_size);
}

void TomlConfigLoader::parse_community_center(
	const toml::table &table, domain::config::GameConfig &config)
{
	domain::config::GameConfig::CommunityCenter &values =
		config.community_center;
	values.crops_reward_seeds_each =
		TomlUtils::get(table, "crops_reward_seeds_each",
			       values.crops_reward_seeds_each);
	values.metals_reward_gold = TomlUtils::get(table, "metals_reward_gold",
						   values.metals_reward_gold);
	values.combat_reward_health_pct =
		TomlUtils::get(table, "combat_reward_health_pct",
			       values.combat_reward_health_pct);
	values.combat_reward_energy_pct =
		TomlUtils::get(table, "combat_reward_energy_pct",
			       values.combat_reward_energy_pct);
	values.money_reward_donation = TomlUtils::get(
		table, "money_reward_donation", values.money_reward_donation);
	values.money_reward_discount = TomlUtils::get(
		table, "money_reward_discount", values.money_reward_discount);
	values.money_reward_sell_bonus =
		TomlUtils::get(table, "money_reward_sell_bonus",
			       values.money_reward_sell_bonus);
}

domain::config::GameConfig TomlConfigLoader::load(const std::string &path) const
{
	const toml::table root = toml::parse_file(path);
	domain::config::GameConfig config = {};

	config.version = TomlUtils::get(root, "version", config.version);

	if (const toml::table *section = root["player"].as_table()) {
		parse_player(*section, config);
	}
	if (const toml::table *section = root["game"].as_table()) {
		parse_game(*section, config);
	}
	if (const toml::table *section = root["time"].as_table()) {
		parse_time(*section, config);
	}
	if (const toml::table *section = root["prices"].as_table()) {
		parse_prices(*section, config);
	}
	if (const toml::table *section = root["mining"].as_table()) {
		parse_mining(*section, config);
	}
	if (const toml::table *section = root["enemies"].as_table()) {
		parse_enemies(*section, config);
	}
	if (const toml::table *section = root["enemy_ai"].as_table()) {
		parse_enemy_ai(*section, config);
	}
	if (const toml::table *section = root["combat"].as_table()) {
		parse_combat(*section, config);
	}
	if (const toml::table *section = root["dungeon"].as_table()) {
		parse_dungeon(*section, config);
	}
	if (const toml::table *section = root["traps"].as_table()) {
		parse_traps(*section, config);
	}
	if (const toml::table *section =
		    root["quality_multipliers"].as_table()) {
		parse_quality_multipliers(*section, config);
	}
	if (const toml::table *section = root["animals"].as_table()) {
		parse_animals(*section, config);
	}
	if (const toml::table *section = root["market"].as_table()) {
		parse_market(*section, config);
	}
	if (const toml::table *section = root["community_center"].as_table()) {
		parse_community_center(*section, config);
	}

	return config;
}
} // namespace infrastructure::config
