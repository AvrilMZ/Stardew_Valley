//
// Created by avril on 28/10/26.
//

#include "game_data_loader.h"

#include <toml++/toml.hpp>

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>

#include "server/infrastructure/config/config_loader.h"

namespace infrastructure::config
{
domain::config::GameData TomlGameDataLoader::load(const std::string &path) const
{
	toml::table root;
	try {
		root = toml::parse_file(path);
	} catch (const toml::parse_error &error) {
		throw ConfigError(path + ": " +
				  std::string{ error.description() });
	}

	domain::config::GameData data;
	data.version =
		root["version"].value<std::int32_t>().value_or(data.version);
	if (data.version != 1) {
		throw ConfigError(path + ": sólo se soporta la versión 1");
	}

	if (const toml::array *items = root["items"].as_array()) {
		for (const toml::node &node : *items) {
			const toml::table *table = node.as_table();
			if (table == nullptr) {
				throw ConfigError(
					path +
					": cada entrada de 'items' debe ser una tabla");
			}
			data.items.push_back(parse_item(*table, path));
		}
	}

	if (const toml::array *starting_items =
		    root["starting_items"].as_array()) {
		for (const toml::node &node : *starting_items) {
			const std::optional<std::string> item_id =
				node.value<std::string>();
			if (!item_id || item_id->empty()) {
				throw ConfigError(
					path +
					": cada entrada de 'starting_items' debe ser un ID de item");
			}
			data.starting_items.push_back(core::ItemId{ *item_id });
		}
	}

	for (const core::ItemId &item_id : data.starting_items) {
		const bool exists =
			std::any_of(data.items.begin(), data.items.end(),
				    [&item_id](const domain::item::Item &item) {
					    return item.id == item_id;
				    });
		if (!exists) {
			throw ConfigError(
				path +
				": 'starting_items' referencia al item desconocido '" +
				item_id.value() + "'");
		}
	}

	if (const toml::array *crops = root["crops"].as_array()) {
		for (const toml::node &node : *crops) {
			const toml::table *table = node.as_table();
			if (table == nullptr) {
				throw ConfigError(
					path +
					": cada entrada de 'crops' debe ser una tabla");
			}
			data.crops.push_back(parse_crop(*table, path));
		}
	}

	if (const toml::array *animals = root["animals"].as_array()) {
		for (const toml::node &node : *animals) {
			const toml::table *table = node.as_table();
			if (table == nullptr) {
				throw ConfigError(
					path +
					": cada entrada de 'animals' debe ser una tabla");
			}
			data.animals.push_back(parse_animal(*table, path));
		}
	}

	if (const toml::array *vendors = root["vendors"].as_array()) {
		for (const toml::node &node : *vendors) {
			const toml::table *table = node.as_table();
			if (table == nullptr) {
				throw ConfigError(
					path +
					": cada entrada de 'vendors' debe ser una tabla");
			}

			domain::market::Vendor vendor =
				parse_vendor(*table, path, data.items);
			const bool duplicated = std::any_of(
				data.vendors.begin(), data.vendors.end(),
				[&vendor](const domain::market::Vendor &other) {
					return other.id == vendor.id;
				});
			if (duplicated) {
				throw ConfigError(path + ": el vendedor '" +
						  vendor.id +
						  "' está duplicado");
			}
			data.vendors.push_back(std::move(vendor));
		}
	}

	if (const toml::array *sets = root["community_sets"].as_array()) {
		std::unordered_set<std::string> ids;
		for (const toml::node &node : *sets) {
			const toml::table *table = node.as_table();
			if (table == nullptr) {
				throw ConfigError(
					path +
					": cada entrada de 'community_sets' debe ser una tabla");
			}

			domain::community::CommunitySet set =
				parse_community_set(*table, path, data.items);
			if (!ids.insert(set.id).second) {
				throw ConfigError(
					path + ": el set del centro comunitario '" +
					set.id + "' está duplicado");
			}
			data.community_sets.push_back(std::move(set));
		}
	}

	return data;
}

domain::item::Item TomlGameDataLoader::parse_item(const toml::table &table,
						  const std::string &path) const
{
	domain::item::Item item;
	item.id = core::ItemId{ require_string(table, "id", path, "items") };
	item.name =
		table["name"].value<std::string>().value_or(item.id.value());

	const std::string category =
		table["category"].value<std::string>().value_or("misc");
	item.category = parse_category(category, path);

	const std::int64_t max_stack =
		table["maxStack"].value<std::int64_t>().value_or(
		domain::item::MAX_STACK_SIZE);
	if (max_stack <= 0 || max_stack > domain::item::MAX_STACK_SIZE) {
		throw ConfigError(path + ": 'items." + item.id.value() +
				  ".maxStack' debe estar entre 1 y " +
				  std::to_string(domain::item::MAX_STACK_SIZE));
	}
	item.max_stack = static_cast<std::uint16_t>(max_stack);

	if (const std::optional<std::string> plant_id =
		    table["plantId"].value<std::string>()) {
		item.plant_id = core::ItemId{ *plant_id };
	}
	if (const std::optional<std::string> tool_kind =
		    table["toolKind"].value<std::string>()) {
		item.tool_kind = *tool_kind;
	}

	item.usable = table["usable"].value<bool>().value_or(false);
	item.consumable = table["consumable"].value<bool>().value_or(false);
	item.sellable = table["sellable"].value<bool>().value_or(true);
	item.discardable = table["discardable"].value<bool>().value_or(true);

	return item;
}

domain::farming::CropDefinition
TomlGameDataLoader::parse_crop(const toml::table &table,
			       const std::string &path) const
{
	domain::farming::CropDefinition crop;
	crop.id = require_string(table, "id", path, "crops");
	crop.seed_id = core::ItemId{ require_string(table, "seedId", path,
						    "crops." + crop.id) };
	crop.product_id = core::ItemId{ require_string(table, "productId", path,
						       "crops." + crop.id) };
	crop.growth_days = static_cast<std::int32_t>(
		table["growthDays"].value<std::int64_t>().value_or(0));
	crop.waterings_per_day = static_cast<std::int32_t>(
		table["wateringsPerDay"].value<std::int64_t>().value_or(0));
	crop.regrow_days = static_cast<std::int32_t>(
		table["regrowDays"].value<std::int64_t>().value_or(0));
	crop.regrow_yield = static_cast<std::int32_t>(
		table["regrowYield"].value<std::int64_t>().value_or(0));
	crop.tolerates_skipped_watering =
		table["toleratesSkippedWatering"].value<bool>().value_or(false);
	crop.notes = table["notes"].value<std::string>().value_or("");
	return crop;
}

domain::animal::AnimalDefinition
TomlGameDataLoader::parse_animal(const toml::table &table,
				 const std::string &path) const
{
	domain::animal::AnimalDefinition animal;
	const std::string id = require_string(table, "id", path, "animals");
	animal.species = core::AnimalId{ id };
	animal.product_id = core::ItemId{ require_string(
		table, "productId", path, "animals." + id) };
	animal.requires_interaction =
		table["requiresInteraction"].value<bool>().value_or(false);
	animal.max_per_farm = static_cast<std::uint32_t>(
		table["maxPerFarm"].value<std::int64_t>().value_or(0));
	animal.production_days = static_cast<std::uint32_t>(
		table["productionDays"].value<std::int64_t>().value_or(1));
	return animal;
}

domain::market::Vendor TomlGameDataLoader::parse_vendor(
	const toml::table &table, const std::string &path,
	const std::vector<domain::item::Item> &items) const
{
	domain::market::Vendor vendor;
	vendor.id = require_string(table, "id", path, "vendors");
	vendor.name = table["name"].value<std::string>().value_or(vendor.id);
	if (vendor.name.empty()) {
		vendor.name = vendor.id;
	}
	vendor.role = table["role"].value<std::string>().value_or("");

	const std::string context = "vendors." + vendor.id;
	vendor.buys = parse_item_ids(table, "buys", path, context, items);
	vendor.sells = parse_item_ids(table, "sells", path, context, items);

	const std::string rotation =
		table["catalogRotation"].value<std::string>().value_or("none");
	if (rotation.empty() || rotation == "none") {
		vendor.catalog_rotation = domain::market::CatalogRotation::None;
	} else if (rotation == "daily") {
		vendor.catalog_rotation =
			domain::market::CatalogRotation::Daily;
	} else {
		throw ConfigError(
			path + ": '" + context +
			".catalogRotation' debe ser 'daily' o 'none'");
	}

	return vendor;
}

domain::community::CommunitySet TomlGameDataLoader::parse_community_set(
	const toml::table &table, const std::string &path,
	const std::vector<domain::item::Item> &items) const
{
	domain::community::CommunitySet set;
	set.id = require_string(table, "id", path, "community_sets");
	set.name = table["name"].value<std::string>().value_or(set.id);
	if (set.name.empty()) {
		set.name = set.id;
	}

	const std::string context = "community_sets." + set.id;
	const toml::array *requirements = table["requirements"].as_array();
	if (requirements == nullptr || requirements->empty()) {
		throw ConfigError(path + ": '" + context +
				  ".requirements' debe declarar al menos un requisito");
	}

	for (const toml::node &node : *requirements) {
		const toml::table *requirement = node.as_table();
		if (requirement == nullptr) {
			throw ConfigError(
				path + ": cada requisito de '" + context +
				"' debe ser una tabla");
		}
		set.requirements.push_back(parse_requirement(
			*requirement, path, context + ".requirements", items));
	}

	const toml::table *reward = table["reward"].as_table();
	if (reward == nullptr) {
		throw ConfigError(path + ": '" + context +
				  ".reward' es obligatorio");
	}
	set.reward = parse_reward(*reward, path, context + ".reward", items);

	return set;
}

domain::community::Requirement TomlGameDataLoader::parse_requirement(
	const toml::table &table, const std::string &path,
	const std::string_view context,
	const std::vector<domain::item::Item> &items) const
{
	domain::community::Requirement requirement;
	const std::string kind =
		require_string(table, "kind", path, context);

	if (kind == "item") {
		requirement.kind = domain::community::RequirementKind::Item;
		requirement.item_id = core::ItemId{ require_string(
			table, "itemId", path, context) };
		require_known_item(requirement.item_id, items, path,
				   context);
		requirement.quantity = read_int(table, "quantity", 0);
		if (requirement.quantity <= 0) {
			throw ConfigError(path + ": '" + std::string{ context } +
					  ".quantity' debe ser positivo");
		}

		const std::string quality =
			table["minQuality"].value<std::string>().value_or(
				"base");
		requirement.min_quality =
			parse_quality(quality, path, context);
		return requirement;
	}

	if (kind == "donate_gold") {
		requirement.kind =
			domain::community::RequirementKind::DonateGold;
		requirement.amount = read_int(table, "amount", 0);
		if (requirement.amount <= 0) {
			throw ConfigError(path + ": '" + std::string{ context } +
					  ".amount' debe ser positivo");
		}
		return requirement;
	}

	if (kind == "kill") {
		requirement.kind =
			domain::community::RequirementKind::KillEnemy;
		requirement.enemy_id =
			require_string(table, "enemyId", path, context);
		requirement.quantity = read_int(table, "quantity", 0);
		if (requirement.quantity <= 0) {
			throw ConfigError(path + ": '" + std::string{ context } +
					  ".quantity' debe ser positivo");
		}

		const std::string condition =
			table["condition"].value<std::string>().value_or(
				"none");
		if (condition.empty() || condition == "none") {
			requirement.condition =
				domain::community::KillCondition::None;
		} else if (condition == "consecutive_rooms") {
			requirement.condition =
				domain::community::KillCondition::
					ConsecutiveRooms;
		} else if (condition == "same_pair") {
			requirement.condition =
				domain::community::KillCondition::SamePair;
		} else if (condition == "same_group") {
			requirement.condition =
				domain::community::KillCondition::SameGroup;
		} else {
			throw ConfigError(
				path + ": '" + std::string{ context } +
				".condition' tiene un valor desconocido '" +
				condition + "'");
		}
		return requirement;
	}

	if (kind == "survive") {
		requirement.kind =
			domain::community::RequirementKind::SurviveEnemy;
		requirement.enemy_id =
			require_string(table, "enemyId", path, context);
		requirement.quantity = read_int(table, "quantity", 0);
		if (requirement.quantity <= 0) {
			throw ConfigError(path + ": '" + std::string{ context } +
					  ".quantity' debe ser positivo");
		}

		const std::string condition =
			table["condition"].value<std::string>().value_or(
				"none");
		if (condition == "no_damage_taken_in_room" ||
		    condition.empty() || condition == "none") {
			requirement.condition =
				domain::community::KillCondition::
					NoDamageInRoom;
		} else {
			throw ConfigError(
				path + ": '" + std::string{ context } +
				".condition' tiene un valor desconocido '" +
				condition + "'");
		}
		return requirement;
	}

	throw ConfigError(path + ": '" + std::string{ context } +
			  ".kind' tiene un valor desconocido '" + kind + "'");
}

domain::community::Reward TomlGameDataLoader::parse_reward(
	const toml::table &table, const std::string &path,
	const std::string_view context,
	const std::vector<domain::item::Item> &items) const
{
	domain::community::Reward reward;
	const std::string kind =
		require_string(table, "kind", path, context);

	if (kind == "seeds") {
		reward.kind = domain::community::RewardKind::Seeds;
		reward.seeds_each = read_int(table, "seedsEach", 0);
		if (reward.seeds_each <= 0) {
			throw ConfigError(path + ": '" + std::string{ context } +
					  ".seedsEach' debe ser positivo");
		}
		reward.seeds = parse_item_ids(table, "seeds", path, context,
					      items);
		if (reward.seeds.empty()) {
			throw ConfigError(path + ": '" + std::string{ context } +
					  ".seeds' debe declarar al menos un item");
		}
		return reward;
	}

	if (kind == "gold") {
		reward.kind = domain::community::RewardKind::Gold;
		reward.amount = read_int(table, "amount", 0);
		if (reward.amount <= 0) {
			throw ConfigError(path + ": '" + std::string{ context } +
					  ".amount' debe ser positivo");
		}
		return reward;
	}

	if (kind == "animals") {
		reward.kind = domain::community::RewardKind::Animals;
		reward.fallback_to_gold_if_at_cap =
			table["fallbackToGoldIfAtCap"]
				.value<bool>()
				.value_or(false);

		const toml::array *animals = table["animals"].as_array();
		if (animals == nullptr || animals->empty()) {
			throw ConfigError(
				path + ": '" + std::string{ context } +
				".animals' debe declarar al menos un animal");
		}

		for (const toml::node &node : *animals) {
			const toml::table *animal = node.as_table();
			if (animal == nullptr) {
				throw ConfigError(
					path + ": cada entrada de '" +
					std::string{ context } +
					".animals' debe ser una tabla");
			}

			domain::community::AnimalReward entry;
			entry.animal_id = core::AnimalId{ require_string(
				*animal, "id", path,
				std::string{ context } + ".animals") };
			require_known_item(
				core::ItemId{ entry.animal_id.value() }, items,
				path,
				std::string{ context } + ".animals");
			entry.quantity = read_int(*animal, "quantity", 0);
			if (entry.quantity <= 0) {
				throw ConfigError(
					path + ": '" +
					std::string{ context } +
					".animals.quantity' debe ser positivo");
			}
			reward.animals.push_back(entry);
		}
		return reward;
	}

	if (kind == "stats") {
		reward.kind = domain::community::RewardKind::Stats;
		reward.health_pct = read_double(table, "healthPct", 0.0);
		reward.energy_pct = read_double(table, "energyPct", 0.0);
		if (reward.health_pct < 0.0 || reward.energy_pct < 0.0) {
			throw ConfigError(
				path + ": '" + std::string{ context } +
				".healthPct' y '.energyPct' no pueden ser negativos");
		}
		if (reward.health_pct == 0.0 && reward.energy_pct == 0.0) {
			throw ConfigError(
				path + ": '" + std::string{ context } +
				"' debe aumentar la vida o la energía");
		}
		return reward;
	}

	if (kind == "market_bonus") {
		reward.kind = domain::community::RewardKind::MarketBonus;
		reward.next_day_discount =
			read_double(table, "nextDayDiscount", 0.0);
		reward.next_day_sell_bonus =
			read_double(table, "nextDaySellBonus", 1.0);
		if (reward.next_day_discount < 0.0 ||
		    reward.next_day_discount >= 1.0) {
			throw ConfigError(
				path + ": '" + std::string{ context } +
				".nextDayDiscount' debe estar en [0, 1)");
		}
		if (reward.next_day_sell_bonus <= 0.0) {
			throw ConfigError(path + ": '" + std::string{ context } +
					  ".nextDaySellBonus' debe ser positivo");
		}
		return reward;
	}

	throw ConfigError(path + ": '" + std::string{ context } +
			  ".kind' tiene un valor desconocido '" + kind + "'");
}

std::vector<core::ItemId> TomlGameDataLoader::parse_item_ids(
	const toml::table &table, const std::string_view key,
	const std::string &path, const std::string_view context,
	const std::vector<domain::item::Item> &items) const
{
	std::vector<core::ItemId> result;
	const toml::node *node = table.get(key);
	if (node == nullptr) {
		return result;
	}

	const toml::array *array = node->as_array();
	if (array == nullptr) {
		throw ConfigError(path + ": '" + std::string{ context } + "." +
				  std::string{ key } + "' debe ser un arreglo");
	}

	for (const toml::node &entry : *array) {
		const std::optional<std::string> value =
			entry.value<std::string>();
		if (!value || value->empty()) {
			throw ConfigError(path + ": cada entrada de '" +
					  std::string{ context } + "." +
					  std::string{ key } +
					  "' debe ser un ID de item");
		}

		const core::ItemId item_id{ *value };
		const bool duplicated =
			std::any_of(result.begin(), result.end(),
				    [&item_id](const core::ItemId &other) {
					    return other == item_id;
				    });
		if (duplicated) {
			throw ConfigError(
				path + ": '" + std::string{ context } + "." +
				std::string{ key } + "' repite el item '" +
				item_id.value() + "'");
		}

		const bool exists =
			std::any_of(items.begin(), items.end(),
				    [&item_id](const domain::item::Item &item) {
					    return item.id == item_id;
				    });
		if (!exists) {
			throw ConfigError(path + ": '" +
					  std::string{ context } + "." +
					  std::string{ key } +
					  "' referencia al item desconocido '" +
					  item_id.value() + "'");
		}

		result.push_back(item_id);
	}

	return result;
}

domain::item::ItemCategory
TomlGameDataLoader::parse_category(const std::string_view value,
				   const std::string &path) const
{
	if (value == "tool") {
		return domain::item::ItemCategory::Tool;
	}
	if (value == "weapon") {
		return domain::item::ItemCategory::Weapon;
	}
	if (value == "seed") {
		return domain::item::ItemCategory::Seed;
	}
	if (value == "crop") {
		return domain::item::ItemCategory::Crop;
	}
	if (value == "material") {
		return domain::item::ItemCategory::Material;
	}
	if (value == "animal_product") {
		return domain::item::ItemCategory::AnimalProduct;
	}
	if (value == "animal") {
		return domain::item::ItemCategory::Animal;
	}
	if (value == "decoration") {
		return domain::item::ItemCategory::Decoration;
	}
	if (value == "misc") {
		return domain::item::ItemCategory::Misc;
	}

	throw ConfigError(path + ": categoría de item desconocida '" +
			  std::string{ value } + "'");
}

Quality TomlGameDataLoader::parse_quality(const std::string_view value,
					  const std::string &path,
					  const std::string_view context) const
{
	if (value == "base") {
		return Quality::BASE;
	}
	if (value == "good") {
		return Quality::GOOD;
	}
	if (value == "excellent") {
		return Quality::EXCELLENT;
	}
	if (value == "amazing") {
		return Quality::AMAZING;
	}
	if (value == "perfect") {
		return Quality::PERFECT;
	}

	throw ConfigError(path + ": '" + std::string{ context } +
			  ".minQuality' tiene un valor desconocido '" +
			  std::string{ value } + "'");
}

std::int32_t TomlGameDataLoader::read_int(const toml::table &table,
					  const std::string_view key,
					  const std::int32_t fallback) noexcept
{
	const std::optional<std::int64_t> value =
		table[key].value<std::int64_t>();
	if (!value.has_value()) {
		return fallback;
	}
	return static_cast<std::int32_t>(*value);
}

double TomlGameDataLoader::read_double(const toml::table &table,
				       const std::string_view key,
				       const double fallback) noexcept
{
	if (const std::optional<double> value =
		    table[key].value<double>()) {
		return *value;
	}
	if (const std::optional<std::int64_t> value =
		    table[key].value<std::int64_t>()) {
		return static_cast<double>(*value);
	}
	return fallback;
}

void TomlGameDataLoader::require_known_item(
	const core::ItemId &item_id,
	const std::vector<domain::item::Item> &items, const std::string &path,
	const std::string_view context)
{
	const bool exists =
		std::any_of(items.begin(), items.end(),
			    [&item_id](const domain::item::Item &item) {
				    return item.id == item_id;
			    });
	if (!exists) {
		throw ConfigError(path + ": '" + std::string{ context } +
				  "' referencia al item desconocido '" +
				  item_id.value() + "'");
	}
}

std::string TomlGameDataLoader::require_string(
	const toml::table &table, const std::string_view key,
	const std::string &path, const std::string_view context) const
{
	const std::optional<std::string> value =
		table[key].value<std::string>();
	if (!value || value->empty()) {
		throw ConfigError(path + ": '" + std::string{ context } + "." +
				  std::string{ key } + "' es obligatorio");
	}
	return *value;
}
} // namespace infrastructure::config
