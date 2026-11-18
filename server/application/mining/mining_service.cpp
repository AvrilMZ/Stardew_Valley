//
// Created by avril on 15/11/26.
//

#include "mining_service.h"

#include <algorithm>
#include <cmath>
#include <string_view>
#include <utility>

#include "server/domain/inventory/inventory_slot.h"
#include "server/domain/item/item.h"

namespace application::mining
{
constexpr std::string_view PICKAXE_TOOL_KIND = "pickaxe";
constexpr double DIST_MINERAL_PLAYER =
	1.0; // Evita que aparezcan piedras sobre jugadores.

MiningService::MiningService(player::PlayerManager &players,
			     const item::ItemRegistry &items,
			     domain::world::World &world,
			     const domain::config::GameConfig *config)
	: players_(players)
	, items_(items)
	, world_(world)
	, mining_(config->mining)
	, action_energy_cost_(config->player.action_energy_cost)
	, rng_(std::random_device{}())
{
	if (mining_.minerals.empty()) {
		mining_ = domain::config::GameConfig::Mining{};
	}
}

MiningResult
MiningService::use_selected_tool(const core::PlayerId player_id,
				 const math::Coordinate &target) const
{
	MiningResult result;

	domain::player::Player *player = players_.find(player_id);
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

	// Valido inventario antes de romper el mineral
	if (mining_target->will_deplete &&
	    !can_receive_mineral(*player, mining_target->mineral_id)) {
		return result;
	}

	if (!mining_target->map.hit_mineral(mining_target->coordinate)) {
		return result;
	}

	if (!player->perform_action(action_energy_cost_)) {
		return result;
	}

	apply_hit(*player, *mining_target, result);
	return result;
}

std::optional<MiningService::MiningTarget>
MiningService::resolve_mining_target(const domain::player::Player &player,
				     const math::Coordinate &target) const
{
	const std::optional<domain::world::MapPosition> resolved =
		resolve_target(player, target);
	if (!resolved) {
		return std::nullopt;
	}

	domain::world::Map *map = world_.find_map(resolved->map_id);
	if (map == nullptr) {
		return std::nullopt;
	}

	const domain::mining::MineralNode *node =
		map->mineral_at(resolved->coordinate);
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

bool MiningService::can_receive_mineral(const domain::player::Player &player,
					const core::ItemId &mineral_id) const
{
	const domain::item::Item *item = items_.find(mineral_id);
	if (item == nullptr) {
		return false;
	}

	const domain::item::ItemStack stack{ .id = mineral_id,
					     .quantity = 1,
					     .quality = Quality::BASE };
	return player.get_inventory().free_space_for(stack, item->max_stack) >=
	       1;
}

void MiningService::apply_hit(domain::player::Player &player,
			      const MiningTarget &target,
			      MiningResult &result) const
{
	result.success = true;
	result.mineral_id = target.mineral_id;
	result.depleted = target.will_deplete;
	result.hits_remaining = std::max(0, target.hits_remaining - 1);

	if (!target.will_deplete) {
		return;
	}

	const domain::config::GameConfig::MineralStats *stats =
		mineral_stats(target.mineral_id);

	// Probabilidad de que el material se rompa y no pueda obtenerse.
	if (stats != nullptr && stats->break_chance > 0.0 &&
	    roll() < stats->break_chance) {
		result.broke = true;
		return;
	}

	// Ya se valide si entra en el inventario con use_selected_tool.
	const domain::item::Item *item = items_.find(target.mineral_id);
	if (item == nullptr) {
		return;
	}

	const domain::item::ItemStack stack{ .id = target.mineral_id,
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
	std::uniform_real_distribution<double> probability(0.0, 1.0);
	return probability(rng_);
}

void MiningService::advance_day() const
{
	spawn_minerals();
}

void MiningService::spawn_minerals() const
{
	for (domain::world::Map *map : world_.all_maps()) {
		spawn_in_map(*map);
	}
}

const domain::item::Item *MiningService::selected_item(
	const domain::player::Player &player) const noexcept
{
	const domain::inventory::InventorySlot *slot =
		player.get_selected_item();
	if (slot == nullptr) {
		return nullptr;
	}

	return items_.find(slot->id);
}

bool MiningService::is_pickaxe(const domain::item::Item *item) noexcept
{
	return item != nullptr && item->is_tool() &&
	       item->tool_kind.has_value() &&
	       *item->tool_kind == PICKAXE_TOOL_KIND;
}

const domain::config::GameConfig::MineralStats *
MiningService::mineral_stats(const core::ItemId &id) const noexcept
{
	const auto found = mining_.minerals.find(id.value());
	if (found == mining_.minerals.end()) {
		return nullptr;
	}
	return &found->second;
}

std::optional<domain::world::MapPosition>
MiningService::resolve_target(const domain::player::Player &player,
			      const math::Coordinate &clicked) const
{
	const domain::world::MapPosition &position = player.get_position();
	domain::world::Map *map = world_.find_map(position.map_id);
	if (map == nullptr || !map->in_bounds(clicked)) {
		return std::nullopt;
	}

	if (position.coordinate.distance_to(clicked) > mining_.action_radius) {
		return std::nullopt;
	}

	return domain::world::MapPosition{ .map_id = position.map_id,
					   .coordinate = clicked };
}

std::vector<MiningService::MineralOption>
MiningService::options_for(const domain::world::Map &map) const
{
	std::vector<MineralOption> options;
	for (const auto &entry : mining_.minerals) {
		const domain::config::GameConfig::MineralStats &stats =
			entry.second;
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

void MiningService::spawn_in_zone(domain::world::Map &map,
				  const domain::world::SpawnZone &zone) const
{
	if (zone.type != domain::world::SpawnZoneType::Minerals ||
	    mining_.spawn_density <= 0.0 || mining_.max_nodes_per_zone == 0) {
		return;
	}

	const std::vector<MineralOption> options = options_for(map);
	if (options.empty()) {
		return;
	}

	// Verifico que los minerales no aparezcan sobre los jugadores
	std::vector<math::Coordinate> occupied;
	for (const domain::player::Player *player : players_.all()) {
		if (player != nullptr &&
		    player->get_position().map_id == map.get_id()) {
			occupied.push_back(player->get_position().coordinate);
		}
	}

	// Uso las tiles que sean de mineral_zone
	std::vector<math::Coordinate> candidates;
	for (int y = zone.origin.y; y < zone.origin.y + zone.height; ++y) {
		for (int x = zone.origin.x; x < zone.origin.x + zone.width;
		     ++x) {
			const math::Coordinate coordinate{ x, y };
			if (!zone.contains(coordinate) ||
			    !map.can_place_mineral(coordinate)) {
				continue;
			}

			bool blocked_by_player = false;
			for (const math::Coordinate &occupied_coordinate :
			     occupied) {
				if (coordinate.distance_to(
					    occupied_coordinate) <
				    DIST_MINERAL_PLAYER) {
					blocked_by_player = true;
					break;
				}
			}
			if (!blocked_by_player) {
				candidates.push_back(coordinate);
			}
		}
	}
	if (candidates.empty()) {
		return;
	}

	// Para que no sigan el mismo orden siempre y que sea mas aleatorio
	std::shuffle(candidates.begin(), candidates.end(), rng_);

	const std::size_t max_nodes =
		static_cast<std::size_t>(mining_.max_nodes_per_zone);

	// Calcula la cantidad de nodos en función de las posiciones disponibles
	// y la densidad configurada.
	std::size_t count = static_cast<std::size_t>(
		std::lround(static_cast<double>(candidates.size()) *
			    mining_.spawn_density));
	if (count == 0) {
		count = 1;
	}
	count = std::min(count, max_nodes);
	count = std::min(count, candidates.size());

	// Probabilidad relativa de aparición de cada mineral.
	std::vector<double> weights;
	weights.reserve(options.size());
	for (const MineralOption &option : options) {
		weights.push_back(static_cast<double>(option.weight));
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
			domain::mining::MineralNode{
				.mineral_id = core::ItemId{ option.id },
				.hits_remaining = hits,
			});
	}
}

void MiningService::spawn_in_map(domain::world::Map &map) const
{
	map.clear_minerals();
	for (const domain::world::SpawnZone &zone : map.get_spawn_zones()) {
		spawn_in_zone(map, zone);
	}
}
} // namespace application::mining
