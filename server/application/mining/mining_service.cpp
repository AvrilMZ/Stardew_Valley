#include "mining_service.h"

#include <algorithm>
#include <cmath>
#include <string_view>
#include <utility>

#include "server/domain/inventory/inventory_slot.h"
#include "server/domain/item/item.h"
#include "server/domain/world/interaction_target.h"
#include "server/domain/world/map/position_search.h"
#include "server/domain/world/map/tile_units.h"

namespace application::mining
{
using domain::config::GameConfig;
using domain::inventory::InventorySlot;
using domain::item::Item;
using domain::item::ItemStack;
using domain::mining::MineralNode;
using domain::player::Player;
using domain::world::InteractionTargetResolver;
using domain::world::Map;
using domain::world::MapPosition;
using domain::world::PositionSearch;
using domain::world::Tile;
using domain::world::TileUnits;
using domain::world::World;

constexpr std::string_view PICKAXE_TOOL_KIND = "pickaxe";

MiningService::MiningService(player::PlayerManager &players,
			     const item::ItemRegistry &items, World &world,
			     const GameConfig &config)
	: players_(players)
	, items_(items)
	, world_(world)
	, mining_(config.mining)
	, interaction_radius_(config.player.interaction_radius)
	, action_energy_cost_(config.player.action_energy_cost)
	, rng_(std::random_device{}())
{
}

MiningResult
MiningService::use_selected_tool(const core::PlayerId player_id,
				 const math::Coordinate &target) const
{
	MiningResult result;

	Player *player = players_.find(player_id);
	if (player == nullptr || !is_pickaxe(selected_item(*player))) {
		return result;
	}

	// El pico está seleccionado
	result.handled = true;

	const std::optional<MiningTarget> mining_target =
		resolve_mining_target(*player, target);
	if (!mining_target) {
		return result;
	}

	// Valido inventario y energía antes de tocar el mineral.
	if (mining_target->will_deplete &&
	    !can_receive_mineral(*player, mining_target->mineral_id)) {
		return result;
	}

	if (!player->perform_action(action_energy_cost_)) {
		return result;
	}

	if (!mining_target->map.hit_mineral(mining_target->coordinate)) {
		return result;
	}

	apply_hit(*player, *mining_target, result);
	return result;
}

std::optional<MiningService::MiningTarget>
MiningService::resolve_mining_target(const Player &player,
				     const math::Coordinate &target) const
{
	const std::optional<MapPosition> resolved =
		resolve_target(player, target);
	if (!resolved) {
		return std::nullopt;
	}

	Map *map = world_.find_map(resolved->map_id);
	if (map == nullptr) {
		return std::nullopt;
	}

	const MineralNode *node = map->mineral_at(resolved->coordinate);
	if (node == nullptr) {
		return std::nullopt;
	}

	return MiningTarget{
		.map = *map,
		.coordinate = resolved->coordinate,
		.mineral_id = node->mineral_id,
		.hits_remaining = node->hits_remaining,
		.will_deplete = node->hits_remaining <= 1,
	};
}

bool MiningService::can_receive_mineral(const Player &player,
					const core::ItemId &mineral_id) const
{
	const Item *item = items_.find(mineral_id);
	if (item == nullptr) {
		return false;
	}

	const ItemStack stack{ .id = mineral_id,
			       .quantity = 1,
			       .quality = Quality::BASE };
	return player.get_inventory().free_space_for(stack, item->max_stack) >=
	       1;
}

void MiningService::apply_hit(Player &player, const MiningTarget &target,
			      MiningResult &result) const
{
	result.success = true;
	result.mineral_id = target.mineral_id;
	result.depleted = target.will_deplete;
	result.hits_remaining = std::max(0, target.hits_remaining - 1);

	if (!target.will_deplete) {
		return;
	}

	const GameConfig::MineralStats *stats =
		mineral_stats(target.mineral_id);

	// Probabilidad de que el material se rompa y no pueda obtenerse.
	if (stats != nullptr && stats->break_chance > 0.0 &&
	    roll() < stats->break_chance) {
		result.broke = true;
		return;
	}

	// Ya se valide si entra en el inventario con use_selected_tool.
	const Item *item = items_.find(target.mineral_id);
	if (item == nullptr) {
		return;
	}

	const ItemStack stack{ .id = target.mineral_id,
			       .quantity = 1,
			       .quality = Quality::BASE };
	const std::uint16_t remaining =
		player.get_inventory().add(stack, item->max_stack);
	result.item_obtained = remaining == 0;

	// Probabilidad de manada de orcos
	if (stats != nullptr && stats->orc_herd_chance > 0.0 &&
	    roll() < stats->orc_herd_chance) {
		result.orc_herd = true;
	}
}

double MiningService::roll() const
{
	std::uniform_real_distribution probability(0.0, 1.0);
	return probability(rng_);
}

void MiningService::spawn_minerals() const
{
	for (Map *map : world_.all_maps()) {
		spawn_in_map(*map);
	}
}

const Item *MiningService::selected_item(const Player &player) const noexcept
{
	const InventorySlot *slot = player.get_selected_item();
	if (slot == nullptr) {
		return nullptr;
	}

	return items_.find(slot->id);
}

bool MiningService::is_pickaxe(const Item *item) noexcept
{
	return item != nullptr && item->is_tool() &&
	       item->tool_kind.has_value() &&
	       *item->tool_kind == PICKAXE_TOOL_KIND;
}

const GameConfig::MineralStats *
MiningService::mineral_stats(const core::ItemId &id) const noexcept
{
	const auto found = mining_.minerals.find(id.value());
	if (found == mining_.minerals.end()) {
		return nullptr;
	}
	return &found->second;
}

std::optional<MapPosition>
MiningService::resolve_target(const Player &player,
			      const math::Coordinate &clicked) const
{
	return InteractionTargetResolver::resolve(player, world_, clicked,
						  interaction_radius_);
}

std::vector<MiningService::MineralOption>
MiningService::options_for(const Map &map) const
{
	std::vector<MineralOption> options;
	for (const auto &entry : mining_.minerals) {
		const GameConfig::MineralStats &stats = entry.second;
		if (stats.spawn_weight <= 0 ||
		    stats.min_cavern_level > map.get_cavern_level()) {
			continue;
		}

		const core::ItemId id{ entry.first };
		if (items_.find(id) == nullptr) {
			continue;
		}
		options.push_back(MineralOption{
			.id = entry.first, .weight = stats.spawn_weight });
	}
	return options;
}

void MiningService::spawn_in_map(Map &map) const
{
	map.clear_minerals();
	if (mining_.spawn_density <= 0.0 || mining_.max_nodes_per_zone == 0) {
		return;
	}

	const std::vector<MineralOption> options = options_for(map);
	if (options.empty()) {
		return;
	}

	std::vector<math::Coordinate> candidates;
	for (const math::Coordinate &candidate :
	     PositionSearch::find_free_tiles(map)) {
		const Tile *tile = map.tile_at(candidate);
		if (tile == nullptr || !tile->properties.mineral_zone ||
		    !map.can_place_mineral(candidate)) {
			continue;
		}

		bool blocked_by_player = false;
		for (const Player *player : players_.all()) {
			if (player != nullptr &&
			    player->get_position().map_id == map.get_id() &&
			    TileUnits::covers(player->get_units(), candidate)) {
				blocked_by_player = true;
				break;
			}
		}
		if (blocked_by_player) {
			continue;
		}
		candidates.push_back(candidate);
	}
	if (candidates.empty()) {
		return;
	}

	// Para que no sigan el mismo orden siempre y que sea mas aleatorio
	std::ranges::shuffle(candidates, rng_);
	place_minerals(map, candidates, options,
		       nodes_to_spawn(candidates.size()));
}

std::size_t
MiningService::nodes_to_spawn(const std::size_t candidate_count) const noexcept
{
	std::size_t count = static_cast<std::size_t>(std::lround(
		static_cast<double>(candidate_count) * mining_.spawn_density));
	if (count == 0) {
		count = 1;
	}
	count = std::min(count,
			 static_cast<std::size_t>(mining_.max_nodes_per_zone));
	return std::min(count, candidate_count);
}

void MiningService::place_minerals(
	Map &map, const std::vector<math::Coordinate> &candidates,
	const std::vector<MineralOption> &options,
	const std::size_t count) const
{
	std::vector<double> weights;
	weights.reserve(options.size());
	for (const MineralOption &option : options) {
		weights.push_back(option.weight);
	}
	std::discrete_distribution<std::size_t> pick(weights.begin(),
						     weights.end());

	for (std::size_t index = 0; index < count; ++index) {
		const MineralOption &option = options[pick(rng_)];
		const auto stats = mineral_stats(core::ItemId{ option.id });

		// Si no tiene estadisticas que sea de golpe unico
		std::int32_t hits = 1;
		if (stats != nullptr) {
			hits = stats->hits;
		}

		(void)map.place_mineral(
			candidates[index],
			MineralNode{
				.mineral_id = core::ItemId{ option.id },
				.hits_remaining = hits,
			});
	}
}
} // namespace application::mining
