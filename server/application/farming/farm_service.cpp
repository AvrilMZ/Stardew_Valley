//
// Created by avril on 2/11/26.
//

#include "farm_service.h"

#include <utility>

#include "server/domain/farming/quality_utils.h"
#include "server/domain/inventory/inventory_slot.h"
#include "server/domain/item/item.h"
#include "../../domain/world/map/map.h"
#include "server/domain/world/interaction_target.h"
#include "server/domain/world/map_position.h"

namespace application::farming
{
constexpr std::string_view SHOVEL_TOOL_KIND = "shovel";
constexpr std::string_view HOE_TOOL_KIND = "hoe";
constexpr std::string_view WATERING_CAN_TOOL_KIND = "watering_can";

FarmService::FarmService(player::PlayerManager &players,
			 const item::ItemRegistry &items,
			 domain::world::World &world, const CropRegistry *crops,
			 const domain::config::GameConfig &config)
	: players_(players)
	, items_(items)
	, world_(world)
	, crops_(crops)
	, crop_prices_(config.prices.crops)
	, quality_multipliers_(config.quality_multipliers)
	, action_energy_cost_(config.player.action_energy_cost)
	, interaction_radius_(config.player.interaction_radius)
	, rng_(std::random_device{}())
{
}

std::optional<FarmService::FarmTile>
FarmService::resolve_farm_tile(const domain::player::Player &player,
			       const math::Coordinate &target) const
{
	// Valido alcance + existencia del mapa.
	const std::optional<domain::world::MapPosition> resolved =
		resolve_target(player, target);
	if (!resolved) {
		return std::nullopt;
	}

	// Verifico que el mapa sea de granja.
	domain::world::Map *map = world_.find_map(resolved->map_id);
	if (map == nullptr || !map->is_farm()) {
		return std::nullopt;
	}

	return FarmTile{ .map = *map, .coordinate = resolved->coordinate };
}

std::optional<FarmService::HarvestContext>
FarmService::resolve_harvest_context(const core::PlayerId player_id,
				     const math::Coordinate &target) const
{
	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr) {
		return std::nullopt;
	}

	// Alcance + Mapa de granja
	const std::optional<FarmTile> tile = resolve_farm_tile(*player, target);
	if (!tile) {
		return std::nullopt;
	}

	// Verifico si hay cultivo en la tile para cosechar.
	const domain::farming::Crop *crop = tile->map.crop_at(tile->coordinate);
	if (crop == nullptr) {
		return std::nullopt;
	}

	return HarvestContext{ .player = *player,
			       .map = tile->map,
			       .coordinate = tile->coordinate,
			       .crop = *crop };
}

bool FarmService::till(const core::PlayerId player_id,
		       const math::Coordinate &target) const
{
	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr) {
		return false;
	}

	const domain::item::Item *item = selected_item(*player);
	if (!is_tool(item, SHOVEL_TOOL_KIND) && !is_tool(item, HOE_TOOL_KIND)) {
		return false;
	}

	return use_shovel_or_hoe(*player, target).success;
}

bool FarmService::water(const core::PlayerId player_id,
			const math::Coordinate &target) const
{
	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr) {
		return false;
	}

	if (!is_tool(selected_item(*player), WATERING_CAN_TOOL_KIND)) {
		return false;
	}

	return use_watering_can(*player, target).success;
}

ToolUseResult
FarmService::use_selected_tool(const core::PlayerId player_id,
			       const math::Coordinate &target) const
{
	ToolUseResult result;

	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr) {
		return result;
	}

	const domain::item::Item *item = selected_item(*player);

	if (is_tool(item, SHOVEL_TOOL_KIND) || is_tool(item, HOE_TOOL_KIND)) {
		return use_shovel_or_hoe(*player, target);
	}

	if (is_tool(item, WATERING_CAN_TOOL_KIND)) {
		return use_watering_can(*player, target);
	}

	if (item != nullptr &&
	    item->category == domain::item::ItemCategory::Seed) {
		return use_seed(*player, target);
	}

	return result;
}

ToolUseResult
FarmService::use_shovel_or_hoe(domain::player::Player &player,
			       const math::Coordinate &target) const
{
	ToolUseResult result;
	result.handled = true;

	// Alcance + Mapa de granja
	const std::optional<FarmTile> tile = resolve_farm_tile(player, target);
	if (!tile || !tile->map.can_till(tile->coordinate)) {
		result.success = false;
		return result;
	}

	// El coste de energía lo cobro antes: si no hay energía, no se labra.
	if (!player.perform_action(action_energy_cost_)) {
		result.success = false;
		return result;
	}

	result.success = tile->map.till(tile->coordinate);
	return result;
}

ToolUseResult
FarmService::use_watering_can(domain::player::Player &player,
			      const math::Coordinate &target) const
{
	ToolUseResult result;
	result.handled = true;

	// Alcance + Mapa de granja
	const std::optional<FarmTile> tile = resolve_farm_tile(player, target);
	if (!tile) {
		result.success = false;
		return result;
	}

	// Riego solo si el cultivo lo necesita.
	const domain::farming::Crop *crop = tile->map.crop_at(tile->coordinate);
	if (crop == nullptr || !crop->needs_water()) {
		result.success = false;
		return result;
	}

	// El coste de energía lo cobro antes: si no hay energía, no riego.
	if (!player.perform_action(action_energy_cost_)) {
		result.success = false;
		return result;
	}

	result.success = tile->map.water(tile->coordinate);
	return result;
}

ToolUseResult FarmService::use_seed(domain::player::Player &player,
				    const math::Coordinate &target) const
{
	ToolUseResult result;
	result.handled = true;

	// Alcance + Mapa de granja
	const std::optional<FarmTile> tile = resolve_farm_tile(player, target);
	if (!tile || !tile->map.can_plant(tile->coordinate)) {
		result.success = false;
		return result;
	}

	// Valido que sea una semilla valida.
	if (crops_ == nullptr) {
		result.success = false;
		return result;
	}

	const domain::inventory::InventorySlot *selected =
		player.get_selected_item();
	if (selected == nullptr || selected->empty()) {
		result.success = false;
		return result;
	}

	const domain::farming::CropDefinition *definition =
		crops_->find_by_seed(selected->id);
	if (definition == nullptr) {
		result.success = false;
		return result;
	}

	// El coste de energía lo cobro antes: si no hay energía, no planto.
	if (!player.perform_action(action_energy_cost_)) {
		result.success = false;
		return result;
	}

	result.success = plant_at(player, *tile, *definition);
	return result;
}

std::optional<domain::farming::HarvestResult>
FarmService::harvest_with_random_luck(const core::PlayerId player_id,
				      const math::Coordinate &target) const
{
	// Multiplicador de "suerte" del enunciado.
	std::uniform_real_distribution<double> luck(0.0, 1.0);
	return harvest(player_id, target, luck(rng_));
}

std::optional<domain::farming::HarvestResult>
FarmService::harvest(const core::PlayerId player_id,
		     const math::Coordinate &target, const double luck) const
{
	const std::optional<HarvestContext> ctx =
		resolve_harvest_context(player_id, target);
	if (!ctx) {
		return std::nullopt;
	}

	// Previsualizo la cosecha con el `luck` actual.
	const std::optional<domain::farming::HarvestResult> preview =
		ctx->crop.preview_harvest(luck);
	if (!preview) {
		return std::nullopt; // cultivo no maduro
	}

	// El producto debe existir en el catálogo de items.
	const domain::item::Item *product = items_.find(preview->product_id);
	if (product == nullptr) {
		return std::nullopt;
	}

	// Comprobar espacio en inventario con el stack previsualizado.
	// (Uso `preview` para no modificar nada si no entra).
	const domain::item::ItemStack preview_stack{
		.id = preview->product_id,
		.quantity = preview->quantity,
		.quality = preview->quality
	};
	if (ctx->player.get_inventory().free_space_for(
		    preview_stack, product->max_stack) < preview->quantity) {
		return std::nullopt;
	}

	// Realizo la cosecha con el mismo `luck` que el preview.
	const std::optional<domain::farming::HarvestResult> harvested =
		ctx->map.harvest(ctx->coordinate, luck);
	if (!harvested) {
		return std::nullopt;
	}

	domain::farming::HarvestResult result = *harvested;
	apply_pricing(result);

	// Agrego al inventario.
	const domain::item::ItemStack stack{ .id = result.product_id,
					     .quantity = result.quantity,
					     .quality = result.quality };
	(void)ctx->player.get_inventory().add(stack, product->max_stack);
	return result;
}

std::vector<WateringNotice> FarmService::advance_day() const
{
	for (domain::world::Map *map : world_.all_maps()) {
		map->advance_crops();
	}

	// Notifico sobre los cultivos que necesitan regarse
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
	const auto price = crop_prices_.find(result.product_id.value());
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

const domain::item::Item *
FarmService::selected_item(const domain::player::Player &player) const noexcept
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

bool FarmService::plant_at(
	domain::player::Player &player, const FarmTile &tile,
	const domain::farming::CropDefinition &definition) const
{
	domain::farming::Crop crop{ definition };
	if (!tile.map.plant(tile.coordinate, std::move(crop))) {
		return false;
	}

	(void)player.get_inventory().remove(player.get_selected_slot(), 1);
	return true;
}

std::optional<domain::world::MapPosition>
FarmService::resolve_target(const domain::player::Player &player,
			    const math::Coordinate &clicked) const
{
	return domain::world::InteractionTargetResolver::resolve(
		player, world_, clicked, interaction_radius_);
}

void FarmService::restore_tilled(const core::MapId map_id,
				 const math::Coordinate position)
{
	domain::world::Map *map = world_.find_map(map_id);
	if (map == nullptr) {
		return;
	}
	(void)map->till(position);
}

void FarmService::restore_crop(const core::MapId map_id,
			       const math::Coordinate position,
			       const std::string &crop_id,
			       const domain::farming::CropState &state)
{
	domain::world::Map *map = world_.find_map(map_id);
	if (map == nullptr || crops_ == nullptr) {
		return;
	}
	const domain::farming::CropDefinition *definition =
		crops_->find_by_id(crop_id);
	if (definition == nullptr) {
		return;
	}
	(void)map->plant(position, domain::farming::Crop{ *definition, state });
}
} // namespace application::farming
