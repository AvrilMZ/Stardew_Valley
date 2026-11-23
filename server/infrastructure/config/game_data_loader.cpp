//
// Created by avril on 28/10/26.
//

#include "game_data_loader.h"

#include <toml++/toml.hpp>

#include "server/infrastructure/config/toml_utils.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace infrastructure::config
{
domain::config::GameData TomlGameDataLoader::load(const std::string &path) const
{
	const toml::table root = toml::parse_file(path);
	domain::config::GameData data;
	data.version = TomlUtils::get(root, "version", data.version);

	TomlUtils::for_each_table(root["items"].as_array(),
				 [&](const toml::table &table) {
					 data.items.push_back(parse_item(table));
				 });

	if (const toml::array *starting_items =
		    root["starting_items"].as_array()) {
		for (const toml::node &node : *starting_items) {
			if (const std::optional<std::string> id =
				    node.value<std::string>();
			    id && !id->empty()) {
				data.starting_items.push_back(core::ItemId{ *id });
			}
		}
	}

	TomlUtils::for_each_table(root["crops"].as_array(),
				 [&](const toml::table &table) {
					 data.crops.push_back(parse_crop(table));
				 });
	TomlUtils::for_each_table(root["animals"].as_array(),
				 [&](const toml::table &table) {
					 data.animals.push_back(parse_animal(table));
				 });
	TomlUtils::for_each_table(root["vendors"].as_array(),
				 [&](const toml::table &table) {
					 data.vendors.push_back(parse_vendor(table));
				 });
	TomlUtils::for_each_table(root["community_sets"].as_array(),
		       [&](const toml::table &table) {
			       data.community_sets.push_back(
				       parse_community_set(table));
		       });

	return data;
}

domain::item::Item
TomlGameDataLoader::parse_item(const toml::table &table) const
{
	domain::item::Item item;
	item.id = core::ItemId{ TomlUtils::get(table, "id", std::string{}) };
	item.name = TomlUtils::get(table, "name", item.id.value());
	item.category =
		parse_category(TomlUtils::get(table, "category", std::string{ "misc" }));
	item.max_stack = static_cast<std::uint16_t>(TomlUtils::get(
		table, "maxStack",
		std::int64_t{ domain::item::MAX_STACK_SIZE }));

	if (const std::optional<std::string> plant_id =
		    table["plantId"].value<std::string>()) {
		item.plant_id = core::ItemId{ *plant_id };
	}
	if (const std::optional<std::string> tool_kind =
		    table["toolKind"].value<std::string>()) {
		item.tool_kind = *tool_kind;
	}

	item.usable = TomlUtils::get(table, "usable", false);
	item.consumable = TomlUtils::get(table, "consumable", false);
	item.sellable = TomlUtils::get(table, "sellable", true);
	item.discardable = TomlUtils::get(table, "discardable", true);
	return item;
}

domain::farming::CropDefinition
TomlGameDataLoader::parse_crop(const toml::table &table) const
{
	domain::farming::CropDefinition crop;
	crop.id = TomlUtils::get(table, "id", std::string{});
	crop.seed_id =
		core::ItemId{ TomlUtils::get(table, "seedId", std::string{}) };
	crop.product_id =
		core::ItemId{ TomlUtils::get(table, "productId", std::string{}) };
	crop.growth_days = read_int(table, "growthDays", 0);
	crop.waterings_per_day = read_int(table, "wateringsPerDay", 0);
	crop.regrow_days = read_int(table, "regrowDays", 0);
	crop.regrow_yield = read_int(table, "regrowYield", 0);
	crop.tolerates_skipped_watering =
		TomlUtils::get(table, "toleratesSkippedWatering", false);
	crop.notes = TomlUtils::get(table, "notes", std::string{});
	return crop;
}

domain::animal::AnimalDefinition
TomlGameDataLoader::parse_animal(const toml::table &table) const
{
	domain::animal::AnimalDefinition animal;
	animal.species = core::AnimalId{ TomlUtils::get(table, "id", std::string{}) };
	animal.product_id =
		core::ItemId{ TomlUtils::get(table, "productId", std::string{}) };
	animal.requires_interaction =
		TomlUtils::get(table, "requiresInteraction", false);
	animal.max_per_farm = static_cast<std::uint32_t>(
		TomlUtils::get(table, "maxPerFarm", std::int64_t{ 0 }));
	animal.production_days = static_cast<std::uint32_t>(
		TomlUtils::get(table, "productionDays", std::int64_t{ 1 }));
	return animal;
}

domain::market::Vendor
TomlGameDataLoader::parse_vendor(const toml::table &table) const
{
	domain::market::Vendor vendor;
	vendor.id = TomlUtils::get(table, "id", std::string{});
	vendor.name = TomlUtils::get(table, "name", vendor.id);
	if (vendor.name.empty()) {
		vendor.name = vendor.id;
	}
	vendor.role = TomlUtils::get(table, "role", std::string{});
	vendor.buys = parse_item_ids(table, "buys");
	vendor.sells = parse_item_ids(table, "sells");

	const std::string rotation =
		TomlUtils::get(table, "catalogRotation", std::string{ "none" });
	if (rotation == "daily") {
		vendor.catalog_rotation =
			domain::market::CatalogRotation::Daily;
	} else {
		vendor.catalog_rotation =
			domain::market::CatalogRotation::None;
	}
	return vendor;
}

domain::community::CommunitySet
TomlGameDataLoader::parse_community_set(const toml::table &table) const
{
	domain::community::CommunitySet set;
	set.id = TomlUtils::get(table, "id", std::string{});
	set.name = TomlUtils::get(table, "name", set.id);
	if (set.name.empty()) {
		set.name = set.id;
	}

	TomlUtils::for_each_table(table["requirements"].as_array(),
		       [&](const toml::table &requirement) {
			       set.requirements.push_back(
				       parse_requirement(requirement));
		       });
	if (const toml::table *reward = table["reward"].as_table()) {
		set.reward = parse_reward(*reward);
	}
	return set;
}

domain::community::Requirement
TomlGameDataLoader::parse_requirement(const toml::table &table) const
{
	domain::community::Requirement requirement;
	const std::string kind = TomlUtils::get(table, "kind", std::string{});

	if (kind == "item") {
		requirement.kind = domain::community::RequirementKind::Item;
		requirement.item_id =
			core::ItemId{ TomlUtils::get(table, "itemId", std::string{}) };
		requirement.quantity = read_int(table, "quantity", 0);
		requirement.min_quality = parse_quality(
			TomlUtils::get(table, "minQuality", std::string{ "base" }));
		return requirement;
	}

	if (kind == "donate_gold") {
		requirement.kind =
			domain::community::RequirementKind::DonateGold;
		requirement.amount = read_int(table, "amount", 0);
		return requirement;
	}

	if (kind == "kill") {
		requirement.kind =
			domain::community::RequirementKind::KillEnemy;
		requirement.enemy_id = TomlUtils::get(table, "enemyId", std::string{});
		requirement.quantity = read_int(table, "quantity", 0);
		const std::string condition =
			TomlUtils::get(table, "condition", std::string{ "none" });
		if (condition == "consecutive_rooms") {
			requirement.condition = domain::community::KillCondition::
				ConsecutiveRooms;
		} else if (condition == "same_pair") {
			requirement.condition =
				domain::community::KillCondition::SamePair;
		} else if (condition == "same_group") {
			requirement.condition =
				domain::community::KillCondition::SameGroup;
		} else {
			requirement.condition =
				domain::community::KillCondition::None;
		}
		return requirement;
	}

	if (kind == "survive") {
		requirement.kind =
			domain::community::RequirementKind::SurviveEnemy;
		requirement.enemy_id = TomlUtils::get(table, "enemyId", std::string{});
		requirement.quantity = read_int(table, "quantity", 0);
		requirement.condition = domain::community::KillCondition::
			NoDamageInRoom;
		return requirement;
	}

	return requirement;
}

domain::community::Reward
TomlGameDataLoader::parse_reward(const toml::table &table) const
{
	domain::community::Reward reward;
	const std::string kind = TomlUtils::get(table, "kind", std::string{});

	if (kind == "seeds") {
		reward.kind = domain::community::RewardKind::Seeds;
		reward.seeds_each = read_int(table, "seedsEach", 0);
		reward.seeds = parse_item_ids(table, "seeds");
		return reward;
	}

	if (kind == "gold") {
		reward.kind = domain::community::RewardKind::Gold;
		reward.amount = read_int(table, "amount", 0);
		return reward;
	}

	if (kind == "animals") {
		reward.kind = domain::community::RewardKind::Animals;
		reward.fallback_to_gold_if_at_cap =
			TomlUtils::get(table, "fallbackToGoldIfAtCap", false);

		TomlUtils::for_each_table(table["animals"].as_array(),
			       [&](const toml::table &animal) {
				       domain::community::AnimalReward entry;
				       entry.animal_id = core::AnimalId{ TomlUtils::get(
					       animal, "id", std::string{}) };
				       entry.quantity =
					       read_int(animal, "quantity", 0);
				       reward.animals.push_back(entry);
			       });
		return reward;
	}

	if (kind == "stats") {
		reward.kind = domain::community::RewardKind::Stats;
		reward.health_pct = read_double(table, "healthPct", 0.0);
		reward.energy_pct = read_double(table, "energyPct", 0.0);
		return reward;
	}

	if (kind == "market_bonus") {
		reward.kind = domain::community::RewardKind::MarketBonus;
		reward.next_day_discount =
			read_double(table, "nextDayDiscount", 0.0);
		reward.next_day_sell_bonus =
			read_double(table, "nextDaySellBonus", 1.0);
		return reward;
	}

	return reward;
}

std::vector<core::ItemId>
TomlGameDataLoader::parse_item_ids(const toml::table &table,
				   const std::string_view key) const
{
	std::vector<core::ItemId> result;
	if (const toml::array *array = table[key].as_array()) {
		for (const toml::node &node : *array) {
			if (const std::optional<std::string> id =
				    node.value<std::string>();
			    id && !id->empty()) {
				result.emplace_back(*id);
			}
		}
	}
	return result;
}

domain::item::ItemCategory
TomlGameDataLoader::parse_category(const std::string_view value) const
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
	return domain::item::ItemCategory::Misc;
}

Quality TomlGameDataLoader::parse_quality(const std::string_view value) const
{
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
	return Quality::BASE;
}

std::int32_t TomlGameDataLoader::read_int(const toml::table &table,
					  const std::string_view key,
					  const std::int32_t fallback) noexcept
{
	return static_cast<std::int32_t>(
		TomlUtils::get(table, key, std::int64_t{ fallback }));
}

double TomlGameDataLoader::read_double(const toml::table &table,
				       const std::string_view key,
				       const double fallback) noexcept
{
	if (const std::optional<double> value = table[key].value<double>()) {
		return *value;
	}
	if (const std::optional<std::int64_t> value =
		    table[key].value<std::int64_t>()) {
		return static_cast<double>(*value);
	}
	return fallback;
}
} // namespace infrastructure::config
