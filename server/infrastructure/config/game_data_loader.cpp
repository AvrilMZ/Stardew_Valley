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

domain::config::Crop
TomlGameDataLoader::parse_crop(const toml::table &table,
			       const std::string &path) const
{
	domain::config::Crop crop;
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

domain::config::Animal
TomlGameDataLoader::parse_animal(const toml::table &table,
				 const std::string &path) const
{
	domain::config::Animal animal;
	animal.id = require_string(table, "id", path, "animals");
	animal.name =
		require_string(table, "name", path, "animals." + animal.id);
	animal.product_id = core::ItemId{ require_string(
		table, "productId", path, "animals." + animal.id) };
	animal.requires_interaction =
		table["requiresInteraction"].value<bool>().value_or(false);
	animal.interaction_name =
		table["interactionName"].value<std::string>().value_or("");
	animal.notes = table["notes"].value<std::string>().value_or("");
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
