#include "config_loader.h"

#include <toml++/toml.hpp>

#include <functional>
#include <string>
#include <string_view>

namespace infrastructure::config
{
domain::config::GameConfig TomlConfigLoader::load(const std::string &path) const
{
	toml::table root;
	try {
		root = toml::parse_file(path);
	} catch (const toml::parse_error &error) {
		throw ConfigError(path + ": " +
				  std::string{ error.description() });
	}

	domain::config::GameConfig config;

	config.version =
		root["version"].value<std::int32_t>().value_or(config.version);
	if (config.version != 1) {
		throw ConfigError(path + ": sólo se soporta la versión 1");
	}

	if (const toml::table *player = root["player"].as_table()) {
		domain::config::GameConfig::Player &values = config.player;
		values.initial_health =
			(*player)["initial_health"]
				.value<std::int32_t>()
				.value_or(values.initial_health);
		values.initial_energy =
			(*player)["initial_energy"]
				.value<std::int32_t>()
				.value_or(values.initial_energy);
		values.initial_gold_min =
			(*player)["initial_gold_min"]
				.value<std::int32_t>()
				.value_or(values.initial_gold_min);
		values.initial_gold_max =
			(*player)["initial_gold_max"]
				.value<std::int32_t>()
				.value_or(values.initial_gold_max);
		if (values.initial_gold_min < 0 ||
		    values.initial_gold_max < values.initial_gold_min) {
			throw ConfigError(
				path +
				": 'player.initial_gold_min' y 'player.initial_gold_max' deben cumplir 0 <= min <= max");
		}
		values.max_health =
			(*player)["max_health"].value<std::int32_t>().value_or(
				values.max_health);
		values.max_energy =
			(*player)["max_energy"].value<std::int32_t>().value_or(
				values.max_energy);
		values.weapon_damage = (*player)["weapon_damage"]
					       .value<std::int32_t>()
					       .value_or(values.weapon_damage);
		values.action_energy_cost =
			(*player)["action_energy_cost"]
				.value<std::int32_t>()
				.value_or(values.action_energy_cost);
		if (values.action_energy_cost < 0) {
			throw ConfigError(
				path +
				": 'player.action_energy_cost' no puede ser negativo");
		}
		values.move_speed_tiles_per_second =
			(*player)["move_speed_tiles_per_second"]
				.value<double>()
				.value_or(values.move_speed_tiles_per_second);
		values.interaction_radius =
			(*player)["interaction_radius"].value<double>().value_or(
				values.interaction_radius);
		if (values.interaction_radius <= 0.0) {
			throw ConfigError(
				path +
				": 'player.interaction_radius' debe ser mayor que cero");
		}
	}

	if (const toml::table *game = root["game"].as_table()) {
		domain::config::GameConfig::Game &values = config.game;
		values.max_players =
			(*game)["max_players"].value<std::uint32_t>().value_or(
				values.max_players);
		values.tick_rate =
			(*game)["tick_rate"].value<std::uint32_t>().value_or(
				values.tick_rate);
		values.maps_dir =
			(*game)["maps_dir"].value<std::string>().value_or(
				values.maps_dir);
		if (values.maps_dir.empty()) {
			throw ConfigError(
				path +
				": 'game.maps_dir' no puede estar vacío");
		}
		values.saves_dir =
			(*game)["saves_dir"].value<std::string>().value_or(
				values.saves_dir);
		if (values.saves_dir.empty()) {
			throw ConfigError(
				path +
				": 'game.saves_dir' no puede estar vacío");
		}
		const std::string day_speed =
			(*game)["day_speed"].value<std::string>().value_or(
				"medium");
		if (day_speed == "slow") {
			values.day_speed = domain::config::DaySpeed::Slow;
		} else if (day_speed == "medium") {
			values.day_speed = domain::config::DaySpeed::Medium;
		} else if (day_speed == "fast") {
			values.day_speed = domain::config::DaySpeed::Fast;
		} else {
			throw ConfigError(
				path +
				": 'game.day_speed' debe ser 'slow', 'medium' o 'fast'");
		}
	}

	if (const toml::table *time = root["time"].as_table()) {
		if (const toml::table *day_speeds =
			    (*time)["day_speeds"].as_table()) {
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

			std::uint32_t &real_minutes =
				config.time.real_minutes_per_day;
			real_minutes = (*day_speeds)[selected_speed]
					       .value<std::uint32_t>()
					       .value_or(real_minutes);
			if (real_minutes == 0) {
				throw ConfigError(
					path +
					": la duración real de un día debe ser mayor que cero");
			}
		}
	}

	const std::function<void(const toml::table &, std::string_view,
				 domain::config::PriceTable &)>
		load_prices = [&path](const toml::table &prices,
				      // cppcheck-suppress passedByValue
				      const std::string_view category,
				      domain::config::PriceTable &target) {
			const toml::table *table = prices[category].as_table();
			if (table == nullptr) {
				return;
			}

			for (const toml::const_table_iterator::value_type
				     &entry : *table) {
				const toml::key &key = entry.first;
				const toml::node &node = entry.second;
				const toml::table *product = node.as_table();
				if (product == nullptr) {
					throw ConfigError(
						path + ": 'prices." +
						std::string{ category } + "." +
						std::string{ key.str() } +
						"' debe ser una tabla");
				}

				domain::config::ProductPrice price;
				price.buy = (*product)["buy"]
						    .value<std::int32_t>()
						    .value_or(0);
				price.sell = (*product)["sell"]
						     .value<std::int32_t>()
						     .value_or(0);
				target.emplace(std::string{ key.str() }, price);
			}
		};

	if (const toml::table *prices = root["prices"].as_table()) {
		load_prices(*prices, "materials", config.prices.materials);
		load_prices(*prices, "crops", config.prices.crops);
		load_prices(*prices, "animal_products",
			    config.prices.animal_products);
		load_prices(*prices, "animals", config.prices.animals);
		load_prices(*prices, "seeds", config.prices.seeds);
		load_prices(*prices, "decorations", config.prices.decorations);
	}

	if (const toml::table *mining = root["mining"].as_table()) {
		domain::config::GameConfig::Mining &values = config.mining;
		values.action_radius =
			(*mining)["action_radius"].value<double>().value_or(
				values.action_radius);
		values.spawn_density =
			(*mining)["spawn_density"].value<double>().value_or(
				values.spawn_density);
		values.max_nodes_per_zone =
			(*mining)["max_nodes_per_zone"]
				.value<std::uint32_t>()
				.value_or(values.max_nodes_per_zone);

		if (values.action_radius <= 0.0) {
			throw ConfigError(
				path +
				": 'mining.action_radius' debe ser mayor que cero");
		}
		if (values.spawn_density < 0.0 || values.spawn_density > 1.0) {
			throw ConfigError(
				path +
				": 'mining.spawn_density' debe estar entre 0 y 1");
		}

		if (const toml::table *minerals =
			    (*mining)["minerals"].as_table()) {
			for (const toml::const_table_iterator::value_type
				     &entry : *minerals) {
				const std::string id{ entry.first.str() };
				const toml::table *stats =
					entry.second.as_table();
				if (stats == nullptr) {
					throw ConfigError(
						path + ": 'mining.minerals." +
						id + "' debe ser una tabla");
				}

				domain::config::GameConfig::MineralStats
					&mineral = values.minerals[id];
				mineral.spawn_weight =
					(*stats)["spawn_weight"]
						.value<std::int32_t>()
						.value_or(mineral.spawn_weight);
				mineral.hits = (*stats)["hits"]
						       .value<std::int32_t>()
						       .value_or(mineral.hits);
				mineral.break_chance =
					(*stats)["break_chance"]
						.value<double>()
						.value_or(mineral.break_chance);
				mineral.orc_herd_chance =
					(*stats)["orc_herd_chance"]
						.value<double>()
						.value_or(
							mineral.orc_herd_chance);
				mineral.min_cavern_level =
					(*stats)["min_cavern_level"]
						.value<std::int32_t>()
						.value_or(
							mineral.min_cavern_level);

				if (mineral.spawn_weight < 0 ||
				    mineral.hits <= 0 ||
				    mineral.break_chance < 0.0 ||
				    mineral.break_chance > 1.0 ||
				    mineral.orc_herd_chance < 0.0 ||
				    mineral.orc_herd_chance > 1.0 ||
				    mineral.min_cavern_level < 0) {
					throw ConfigError(
						path +
						": valores inválidos en 'mining.minerals." +
						id + "'");
				}
			}
		}
	}

	if (const toml::table *enemies = root["enemies"].as_table()) {
		for (const toml::const_table_iterator::value_type &entry :
		     *enemies) {
			const toml::key &key = entry.first;
			const toml::node &node = entry.second;
			const std::string name = std::string{ key.str() };
			const toml::table *enemy = node.as_table();
			if (enemy == nullptr) {
				throw ConfigError(path + ": 'enemies." + name +
						  "' debe ser una tabla");
			}

			if (name == "skull") {
				domain::config::GameConfig::SkullStats &values =
					config.skull;
				values.health =
					(*enemy)["health"]
						.value<std::int32_t>()
						.value_or(values.health);
				values.damage_flame_blue =
					(*enemy)["damage_flame_blue"]
						.value<std::int32_t>()
						.value_or(
							values.damage_flame_blue);
				values.damage_flame_green =
					(*enemy)["damage_flame_green"]
						.value<std::int32_t>()
						.value_or(
							values.damage_flame_green);
				values.speed_flame_blue =
					(*enemy)["speed_flame_blue"]
						.value<double>()
						.value_or(
							values.speed_flame_blue);
				values.speed_flame_green =
					(*enemy)["speed_flame_green"]
						.value<double>()
						.value_or(
							values.speed_flame_green);
				values.spawn_weight =
					(*enemy)["spawn_weight"]
						.value<std::int32_t>()
						.value_or(values.spawn_weight);
				values.min_cavern_level =
					(*enemy)["min_cavern_level"]
						.value<std::int32_t>()
						.value_or(
							values.min_cavern_level);
				if (values.spawn_weight < 0 ||
				    values.min_cavern_level < 0) {
					throw ConfigError(
						path +
						": valores inválidos en 'enemies.skull'");
				}
				continue;
			}

			if (name == "frenzy") {
				domain::config::GameConfig::Frenzy &values =
					config.frenzy;
				values.female_speed_multiplier =
					(*enemy)["female_speed_multiplier"]
						.value<double>()
						.value_or(
							values.female_speed_multiplier);
				values.male_damage_multiplier =
					(*enemy)["male_damage_multiplier"]
						.value<double>()
						.value_or(
							values.male_damage_multiplier);
				continue;
			}

			domain::config::GameConfig::EnemyStats values;
			if (const auto existing = config.enemies.find(name);
			    existing != config.enemies.end()) {
				values = existing->second;
			}
			values.health = (*enemy)["health"]
						.value<std::int32_t>()
						.value_or(values.health);
			values.damage = (*enemy)["damage"]
						.value<std::int32_t>()
						.value_or(values.damage);
			values.speed_multiplier =
				(*enemy)["speed_multiplier"]
					.value<double>()
					.value_or(values.speed_multiplier);
			values.spawn_weight =
				(*enemy)["spawn_weight"]
					.value<std::int32_t>()
					.value_or(values.spawn_weight);
			values.min_group = (*enemy)["min_group"]
						   .value<std::int32_t>()
						   .value_or(values.min_group);
			values.max_group = (*enemy)["max_group"]
						   .value<std::int32_t>()
						   .value_or(values.max_group);
			values.min_cavern_level =
				(*enemy)["min_cavern_level"]
					.value<std::int32_t>()
					.value_or(values.min_cavern_level);
			values.revive_seconds =
				(*enemy)["revive_seconds"]
					.value<double>()
					.value_or(values.revive_seconds);
			values.drop_chance =
				(*enemy)["drop_chance"].value<double>().value_or(
					values.drop_chance);
			values.gold_reward =
				(*enemy)["gold_reward"]
					.value<std::int32_t>()
					.value_or(values.gold_reward);

			if (values.health <= 0 || values.damage < 0 ||
			    values.speed_multiplier <= 0.0 ||
			    values.spawn_weight < 0 || values.min_group <= 0 ||
			    values.max_group < values.min_group ||
			    values.min_cavern_level < 0 ||
			    values.revive_seconds < 0.0 ||
			    values.drop_chance < 0.0 ||
			    values.drop_chance > 1.0) {
				throw ConfigError(
					path +
					": valores inválidos en 'enemies." +
					name + "'");
			}
			config.enemies.insert_or_assign(name, values);
		}
	}

	if (const toml::table *ai = root["enemy_ai"].as_table()) {
		domain::config::GameConfig::EnemyAI &values = config.enemy_ai;
		values.move_speed_tiles_per_second =
			(*ai)["move_speed_tiles_per_second"]
				.value<double>()
				.value_or(values.move_speed_tiles_per_second);
		values.aggro_radius =
			(*ai)["aggro_radius"].value<double>().value_or(
				values.aggro_radius);
		values.groups_per_zone =
			(*ai)["groups_per_zone"].value<std::uint32_t>().value_or(
				values.groups_per_zone);
		values.blood_radius =
			(*ai)["blood_radius"].value<double>().value_or(
				values.blood_radius);
		values.blood_revive_seconds =
			(*ai)["blood_revive_seconds"].value<double>().value_or(
				values.blood_revive_seconds);
		values.grave_health_fraction =
			(*ai)["grave_health_fraction"].value<double>().value_or(
				values.grave_health_fraction);
		values.attack_radius =
			(*ai)["attack_radius"].value<double>().value_or(
				values.attack_radius);
		values.attack_cooldown_seconds =
			(*ai)["attack_cooldown_seconds"]
				.value<double>()
				.value_or(values.attack_cooldown_seconds);

		if (values.move_speed_tiles_per_second <= 0.0 ||
		    values.aggro_radius < 0.0 || values.blood_radius < 0.0 ||
		    values.blood_revive_seconds < 0.0 ||
		    values.grave_health_fraction < 0.0 ||
		    values.grave_health_fraction > 1.0 ||
		    values.attack_radius < 0.0 ||
		    values.attack_cooldown_seconds < 0.0) {
			throw ConfigError(path +
					  ": valores inválidos en 'enemy_ai'");
		}
	}

	if (const toml::table *combat = root["combat"].as_table()) {
		domain::config::GameConfig::Combat &values = config.combat;
		values.player_attack_radius =
			(*combat)["player_attack_radius"]
				.value<double>()
				.value_or(values.player_attack_radius);

		if (values.player_attack_radius <= 0.0) {
			throw ConfigError(path +
					  ": valores inválidos en 'combat'");
		}
	}

	if (const toml::table *dungeon = root["dungeon"].as_table()) {
		if (const toml::table *chests =
			    (*dungeon)["chests"].as_table()) {
			domain::config::GameConfig::Dungeon::Chests &values =
				config.dungeon.chests;
			values.spawn_chance =
				(*chests)["spawn_chance"]
					.value<double>()
					.value_or(values.spawn_chance);
			values.max_per_map =
				(*chests)["max_per_map"]
					.value<std::uint32_t>()
					.value_or(values.max_per_map);
			values.gold_min = (*chests)["gold_min"]
						  .value<std::int32_t>()
						  .value_or(values.gold_min);
			values.gold_max = (*chests)["gold_max"]
						  .value<std::int32_t>()
						  .value_or(values.gold_max);
		}

		if (config.dungeon.chests.spawn_chance < 0.0 ||
		    config.dungeon.chests.spawn_chance > 1.0 ||
		    config.dungeon.chests.gold_min < 0 ||
		    config.dungeon.chests.gold_max <
			    config.dungeon.chests.gold_min) {
			throw ConfigError(
				path +
				": valores inválidos en 'dungeon.chests'");
		}
	}

	if (const toml::table *traps = root["traps"].as_table()) {
		for (const toml::const_table_iterator::value_type &entry :
		     *traps) {
			const toml::key &key = entry.first;
			const toml::node &node = entry.second;
			const toml::table *trap = node.as_table();
			if (trap == nullptr) {
				throw ConfigError(path + ": 'traps." +
						  std::string{ key.str() } +
						  "' debe ser una tabla");
			}

			domain::config::GameConfig::TrapStats values;
			values.damage =
				(*trap)["damage"].value<std::int32_t>().value_or(
					values.damage);
			values.activation_ms =
				(*trap)["activation_ms"]
					.value<std::uint32_t>()
					.value_or(values.activation_ms);
			values.cooldown_ms =
				(*trap)["cooldown_ms"]
					.value<std::uint32_t>()
					.value_or(values.cooldown_ms);
			values.spawn_chance =
				(*trap)["spawn_chance"].value<double>().value_or(
					values.spawn_chance);
			if (values.spawn_chance < 0.0 ||
			    values.spawn_chance > 1.0) {
				throw ConfigError(
					path +
					": valores inválidos en 'traps." +
					std::string{ key.str() } + "'");
			}
			config.traps.emplace(std::string{ key.str() }, values);
		}
	}

	if (const toml::table *qualities =
		    root["quality_multipliers"].as_table()) {
		for (const toml::const_table_iterator::value_type &entry :
		     *qualities) {
			const toml::key &key = entry.first;
			const toml::node &node = entry.second;
			config.quality_multipliers.emplace(
				std::string{ key.str() },
				node.value<double>().value_or(1.0));
		}
	}

	if (const toml::table *animals = root["animals"].as_table()) {
		for (const toml::const_table_iterator::value_type &entry :
		     *animals) {
			const toml::key &key = entry.first;
			const toml::node &node = entry.second;
			const toml::table *animal = node.as_table();
			if (animal == nullptr) {
				throw ConfigError(path + ": 'animals." +
						  std::string{ key.str() } +
						  "' debe ser una tabla");
			}

			domain::config::GameConfig::AnimalStats values;
			values.max_per_farm =
				(*animal)["max_per_farm"]
					.value<std::uint32_t>()
					.value_or(values.max_per_farm);
			values.production_days =
				(*animal)["production_days"]
					.value<std::uint32_t>()
					.value_or(values.production_days);
			values.move_speed_tiles_per_second =
				(*animal)["move_speed_tiles_per_second"]
					.value<double>()
					.value_or(
						values.move_speed_tiles_per_second);
			values.pause_min_seconds =
				(*animal)["pause_min_seconds"]
					.value<double>()
					.value_or(values.pause_min_seconds);
			values.pause_max_seconds =
				(*animal)["pause_max_seconds"]
					.value<double>()
					.value_or(values.pause_max_seconds);
			config.animals.emplace(std::string{ key.str() },
					       values);
		}
	}

	if (const toml::table *market = root["market"].as_table()) {
		config.market.robin_catalog_size =
			(*market)["robin_catalog_size"]
				.value<std::uint32_t>()
				.value_or(config.market.robin_catalog_size);
	}

	if (const toml::table *center = root["community_center"].as_table()) {
		domain::config::GameConfig::CommunityCenter &values =
			config.community_center;
		values.crops_reward_seeds_each =
			(*center)["crops_reward_seeds_each"]
				.value<std::uint32_t>()
				.value_or(values.crops_reward_seeds_each);
		values.metals_reward_gold =
			(*center)["metals_reward_gold"]
				.value<std::int32_t>()
				.value_or(values.metals_reward_gold);
		values.combat_reward_health_pct =
			(*center)["combat_reward_health_pct"]
				.value<double>()
				.value_or(values.combat_reward_health_pct);
		values.combat_reward_energy_pct =
			(*center)["combat_reward_energy_pct"]
				.value<double>()
				.value_or(values.combat_reward_energy_pct);
		values.money_reward_donation =
			(*center)["money_reward_donation"]
				.value<std::int32_t>()
				.value_or(values.money_reward_donation);
		values.money_reward_discount =
			(*center)["money_reward_discount"]
				.value<double>()
				.value_or(values.money_reward_discount);
		values.money_reward_sell_bonus =
			(*center)["money_reward_sell_bonus"]
				.value<double>()
				.value_or(values.money_reward_sell_bonus);
	}

	return config;
} // NOLINT(readability/fn_size)
} // namespace infrastructure::config
