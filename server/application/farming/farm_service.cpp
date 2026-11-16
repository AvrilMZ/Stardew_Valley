//
// Created by avril on 2/11/26.
//

#include "farm_service.h"

#include <utility>

#include "server/domain/farming/quality_utils.h"
#include "server/domain/inventory/inventory_slot.h"
#include "server/domain/item/item.h"
#include "server/domain/world/map.h"
#include "server/domain/world/map_position.h"

namespace application::farming
{
constexpr std::string_view SHOVEL_TOOL_KIND = "shovel";
constexpr std::string_view HOE_TOOL_KIND = "hoe";
constexpr std::string_view WATERING_CAN_TOOL_KIND = "watering_can";

constexpr double MAX_FARM_ACTION_DISTANCE = 2.5;

FarmService::FarmService(ports::IPlayerManager &players,
			 const item::ItemRegistry &items,
			 domain::world::World &world,
			 const CropRegistry *crops,
			 const domain::config::GameConfig *config)
	: players_(players)
	, items_(items)
	, world_(world)
	, crops_(crops)
	, rng_(std::random_device{}())
{
	if (config != nullptr) {
		crop_prices_ = config->prices.crops;
		quality_multipliers_ = config->quality_multipliers;
		action_energy_cost_ = config->player.action_energy_cost;
	}
}

bool FarmService::till(const core::PlayerId player_id,
		       const math::Coordinate &target) const
{
	domain::player::Player *player = players_.find(player_id);
	const domain::item::Item *item = player == nullptr
		? nullptr
		: selected_item(*player);

	if (player == nullptr ||
	    (!is_tool(item, SHOVEL_TOOL_KIND) &&
	     !is_tool(item, HOE_TOOL_KIND))) {
		return false;
	}

	return till_at(*player, target);
}

ToolUseResult FarmService::use_selected_tool(
	const core::PlayerId player_id, const math::Coordinate &target) const
{
	ToolUseResult result;
	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr) {
		return result;
	}

	const domain::item::Item *item = selected_item(*player);
	if (is_tool(item, SHOVEL_TOOL_KIND) || is_tool(item, HOE_TOOL_KIND)) {
		result.handled = true;
		if (!player->perform_action(action_energy_cost_)) {
			result.success = false;
			return result;
		}
		result.success = till_at(*player, target);
		return result;
	}
	if (is_tool(item, WATERING_CAN_TOOL_KIND)) {
		result.handled = true;
		if (!player->perform_action(action_energy_cost_)) {
			result.success = false;
			return result;
		}
		result.success = water_at(*player, target);
		return result;
	}
	if (item != nullptr &&
	    item->category == domain::item::ItemCategory::Seed) {
		result.handled = true;
		if (!player->perform_action(action_energy_cost_)) {
			result.success = false;
			return result;
		}
		result.success = plant_at(*player, target);
		return result;
	}

	return result;
}

bool FarmService::water(const core::PlayerId player_id,
			const math::Coordinate &target) const
{
	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr ||
	    !is_tool(selected_item(*player), WATERING_CAN_TOOL_KIND)) {
		return false;
	}

	return water_at(*player, target);
}

std::optional<domain::farming::HarvestResult>
FarmService::harvest(const core::PlayerId player_id,
		     const math::Coordinate &target, const double luck) const
{
	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr) {
		return std::nullopt;
	}

	const std::optional<domain::world::MapPosition> resolved =
		resolve_target(*player, target);
	if (!resolved) {
		return std::nullopt;
	}

	domain::world::Map *map = world_.find_map(resolved->map_id);
	if (map == nullptr) {
		return std::nullopt;
	}

	const domain::farming::Crop *crop =
		map->crop_at(resolved->coordinate);
	if (crop == nullptr) {
		return std::nullopt;
	}

	const std::optional<domain::farming::HarvestResult> preview =
		crop->preview_harvest(luck);
	if (!preview) {
		return std::nullopt;
	}

	const domain::item::Item *product = items_.find(preview->product_id);
	if (product == nullptr) {
		return std::nullopt;
	}

	const domain::item::ItemStack preview_stack{ preview->product_id,
						     preview->quantity,
						     preview->quality };
	if (player->get_inventory().free_space_for(preview_stack,
						   product->max_stack) <
	    preview->quantity) {
		return std::nullopt;
	}

	const std::optional<domain::farming::HarvestResult> harvested =
		map->harvest(resolved->coordinate, luck);
	if (!harvested) {
		return std::nullopt;
	}

	domain::farming::HarvestResult result = *harvested;
	apply_pricing(result);

	const domain::item::ItemStack stack{ result.product_id,
					     result.quantity,
					     result.quality };
	(void)player->get_inventory().add(stack, product->max_stack);
	return result;
}

std::optional<domain::farming::HarvestResult>
FarmService::harvest(const core::PlayerId player_id,
		     const math::Coordinate &target) const
{
	std::uniform_real_distribution<double> luck(0.0, 1.0);
	return harvest(player_id, target, luck(rng_));
}

std::vector<WateringNotice> FarmService::advance_day() const
{
	for (domain::world::Map *map : world_.all_maps()) {
		map->advance_crops();
	}

	std::vector<WateringNotice> notices;
	for (domain::world::Map *map : world_.all_maps()) {
		for (const math::Coordinate coordinate :
		     map->crop_positions()) {
			const domain::farming::Crop *crop =
				map->crop_at(coordinate);
			if (crop == nullptr || !crop->needs_water()) {
				continue;
			}

			notices.push_back(WateringNotice{
				.map_id = map->get_id(),
				.coordinate = coordinate,
				.crop_id = crop->get_definition().id,
				.waterings_needed =
					crop->get_waterings_per_day(),
			});
		}
	}
	return notices;
}

void FarmService::apply_pricing(
	domain::farming::HarvestResult &result) const noexcept
{
	const domain::config::PriceTable::const_iterator price =
		crop_prices_.find(result.product_id.value());
	if (price == crop_prices_.end()) {
		return;
	}

	result.base_price = price->second.sell;
	result.quality_multiplier =
		domain::farming::QualityUtils::quality_multiplier(
			result.quality, quality_multipliers_);
	result.unit_price = domain::farming::QualityUtils::adjusted_price(
		result.base_price, result.quality, quality_multipliers_);
	result.total_price = static_cast<std::int32_t>(
		static_cast<std::int64_t>(result.unit_price) *
		static_cast<std::int64_t>(result.quantity));
}

const domain::item::Item *FarmService::selected_item(
	const domain::player::Player &player) const noexcept
{
	const domain::inventory::InventorySlot *slot =
		player.get_selected_item();
	if (slot == nullptr) {
		return nullptr;
	}

	return items_.find(slot->id);
}

bool FarmService::is_tool(const domain::item::Item *item,
			  const std::string_view tool_kind) noexcept
{
	return item != nullptr && item->is_tool() &&
	       item->tool_kind.has_value() && *item->tool_kind == tool_kind;
}

bool FarmService::till_at(const domain::player::Player &player,
			  const math::Coordinate &target) const
{
	const std::optional<domain::world::MapPosition> resolved =
		resolve_target(player, target);
	if (!resolved) {
		return false;
	}

	domain::world::Map *map = world_.find_map(resolved->map_id);
	return map != nullptr && map->is_farm() &&
	       map->till(resolved->coordinate);
}

bool FarmService::water_at(const domain::player::Player &player,
			   const math::Coordinate &target) const
{
	const std::optional<domain::world::MapPosition> resolved =
		resolve_target(player, target);
	if (!resolved) {
		return false;
	}

	domain::world::Map *map = world_.find_map(resolved->map_id);
	return map != nullptr && map->water(resolved->coordinate);
}

bool FarmService::plant_at(domain::player::Player &player,
			   const math::Coordinate &target) const
{
	if (crops_ == nullptr) {
		return false;
	}

	const std::optional<domain::world::MapPosition> resolved =
		resolve_target(player, target);
	if (!resolved) {
		return false;
	}

	domain::world::Map *map = world_.find_map(resolved->map_id);
	if (map == nullptr) {
		return false;
	}

	const domain::inventory::InventorySlot *selected =
		player.get_selected_item();
	if (selected == nullptr || selected->empty()) {
		return false;
	}

	const domain::config::Crop *definition =
		crops_->find_by_seed(selected->id);
	if (definition == nullptr) {
		return false;
	}

	domain::farming::Crop crop{ *definition };
	if (!map->plant(resolved->coordinate, std::move(crop))) {
		return false;
	}

	(void)player.get_inventory().remove(player.get_selected_slot(), 1);
	return true;
}

std::optional<domain::world::MapPosition>
FarmService::resolve_target(const domain::player::Player &player,
			    const math::Coordinate &clicked) const
{
	const domain::world::MapPosition &position = player.get_position();
	domain::world::Map *map = world_.find_map(position.map_id);
	if (map == nullptr || !map->in_bounds(clicked)) {
		return std::nullopt;
	}

	if (position.coordinate.distance_to(clicked) >
	    MAX_FARM_ACTION_DISTANCE) {
		return std::nullopt;
	}

	return domain::world::MapPosition{ .map_id = position.map_id,
					   .coordinate = clicked };
}
} // namespace application::farming
