//
// Combate entre jugadores y enemigos.
//

#include "combat_service.h"

#include <algorithm>
#include <string>
#include <string_view>

#include "server/application/enemy/enemy_service.h"
#include "server/application/item/item_registry.h"
#include "server/domain/enemy/enemy.h"
#include "server/domain/inventory/inventory_slot.h"
#include "server/domain/item/item.h"
#include "server/domain/player/player.h"
#include "server/domain/world/map.h"
#include "server/domain/world/world.h"

namespace application::enemy
{
constexpr std::string_view SWORD_TOOL_KIND = "sword";
// TODO: Unificar con INTERACTION_RADIUS
constexpr double CLICK_TOLERANCE = 1.0;

CombatService::CombatService(player::PlayerManager &players,
			     const item::ItemRegistry &items,
			     domain::world::World &world, EnemyService &enemies,
			     const domain::config::GameConfig *config)
	: players_(players)
	, items_(items)
	, world_(world)
	, enemies_(enemies)
	, combat_(config->combat)
	, ai_(config->enemy_ai)
	, weapon_damage_(config->player.weapon_damage)
	, action_energy_cost_(config->player.action_energy_cost)
{
	if (action_energy_cost_ <= 0) {
		action_energy_cost_ = 5;
	}
}

CombatResult CombatService::player_attack(const core::PlayerId player_id,
					  const math::Coordinate &target)
{
	CombatResult result;

	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr || !player->can_act()) {
		return result;
	}

	if (!is_sword(selected_item(*player))) {
		return result;
	}

	// Selecciono la espada
	result.handled = true;

	// Verifico mapa + bounds + radio + enemigo.
	const std::optional<AttackTarget> target_info =
		resolve_attack_target(*player, target);
	if (!target_info) {
		return result;
	}

	// Consumo energía si hay objetivo.
	if (!player->perform_action(action_energy_cost_)) {
		return result;
	}

	apply_attack(*player, *target_info, result);
	return result;
}

std::optional<CombatService::AttackTarget>
CombatService::resolve_attack_target(const domain::player::Player &player,
				     const math::Coordinate &target) const
{
	domain::world::Map *map = world_.find_map(player.get_position().map_id);
	if (map == nullptr || !map->in_bounds(target)) {
		return std::nullopt;
	}

	// El clic debe estar dentro del radio de ataque del jugador.
	if (player.get_position().coordinate.distance_to(target) >
	    combat_.player_attack_radius) {
		return std::nullopt;
	}

	// Busco el enemigo vivo más cercano al clic dentro del radio.
	const domain::enemy::Enemy *enemy = find_attack_target(player, target);
	if (enemy == nullptr) {
		return std::nullopt;
	}

	return AttackTarget{ .map = *map, .enemy = *enemy };
}

void CombatService::apply_attack(domain::player::Player &player,
				 const AttackTarget &target,
				 CombatResult &result)
{
	// Snapshot de los datos del enemigo antes de `damage_enemy` porque si
	// se muere lo pierdo.
	const domain::community::EnemyDefeat defeat{
		.player_id = player.get_id(),
		.enemy_id = target.enemy.get_id(),
		.enemy_type = std::string{ domain::enemy::Enemy::enemy_kind_id(
			target.enemy.get_kind()) },
		.group_id = target.enemy.get_group_id(),
		.partner_id = target.enemy.get_partner_id(),
		.cavern_level = target.map.get_cavern_level(),
	};

	const domain::enemy::AttackOutcome damage =
		enemies_.damage_enemy(target.enemy.get_id(), weapon_damage_);
	result.hit = damage.hit;
	result.target_died = damage.target_died;
	if (result.hit) {
		result.damage = damage.damage_dealt;
	}

	if (damage.gold_reward > 0) {
		player.set_gold(player.get_gold() + damage.gold_reward);
		result.gold_reward = damage.gold_reward;
	}

	if (damage.target_died) {
		notify_enemy_killed(defeat);
	}
}

void CombatService::add_listener(ICombatEventListener *listener) noexcept
{
	if (listener != nullptr) {
		listeners_.push_back(listener);
	}
}

void CombatService::notify_enemy_killed(
	const domain::community::EnemyDefeat &event) const
{
	for (ICombatEventListener *listener : listeners_) {
		if (listener != nullptr) {
			listener->on_enemy_killed(event);
		}
	}
}

std::vector<EnemyAttackEvent>
CombatService::update(const std::chrono::duration<double> dt)
{
	std::vector<EnemyAttackEvent> events;
	const double seconds = dt.count();
	if (seconds <= 0.0) {
		return events;
	}

	for (const domain::enemy::Enemy *enemy : enemies_.all()) {
		if (enemy == nullptr || !enemy->is_alive() ||
		    enemy->get_damage() <= 0) {
			continue;
		}

		// Cooldown de ataque enemigo
		double &remaining = attack_cooldowns_[enemy->get_id()];
		if (remaining > 0.0) {
			remaining = std::max(0.0, remaining - seconds);
		}
		if (remaining > 0.0) {
			continue;
		}

		// Ataca al jugador mas cercano
		domain::player::Player *target = nearest_player(*enemy);
		if (target == nullptr) {
			continue;
		}

		apply_damage(*target, enemy->get_damage());
		const bool player_died = target->is_unconscious();
		remaining = std::max(0.0, ai_.attack_cooldown_seconds);

		events.push_back(EnemyAttackEvent{
			.enemy_id = enemy->get_id(),
			.player_id = target->get_id(),
			.damage = enemy->get_damage(),
			.player_died = player_died,
		});
		enemies_.start_attack(enemy->get_id());
	}

	return events;
}

void CombatService::advance_day()
{
	attack_cooldowns_.clear();
}

std::int32_t
CombatService::apply_damage(domain::capabilities::IDamageable &target,
			    const std::int32_t amount)
{
	if (amount <= 0) {
		return 0;
	}

	const std::int32_t before = target.get_health();
	target.take_damage(amount);
	const std::int32_t after = target.get_health();

	return std::max<std::int32_t>(0, before - after);
}

const domain::item::Item *CombatService::selected_item(
	const domain::player::Player &player) const noexcept
{
	const domain::inventory::InventorySlot *slot =
		player.get_selected_item();
	if (slot == nullptr) {
		return nullptr;
	}
	return items_.find(slot->id);
}

bool CombatService::is_sword(const domain::item::Item *item) noexcept
{
	return item != nullptr && item->is_tool() &&
	       item->tool_kind.has_value() &&
	       *item->tool_kind == SWORD_TOOL_KIND;
}

const domain::enemy::Enemy *
CombatService::find_attack_target(const domain::player::Player &player,
				  const math::Coordinate &target) const
{
	const domain::world::MapPosition &position = player.get_position();
	const domain::enemy::Enemy *best = nullptr;
	double best_click_distance = CLICK_TOLERANCE;

	for (const domain::enemy::Enemy *enemy :
	     enemies_.in_map(position.map_id)) {
		if (enemy == nullptr || !enemy->is_alive()) {
			continue;
		}

		// El enemigo debe estar dentro del radio de ataque del jugador.
		if (enemy->get_position().coordinate.distance_to(
			    position.coordinate) >
		    combat_.player_attack_radius) {
			continue;
		}

		// Entre los candidatos, me quedo con el más cercano al clic.
		const double click_distance =
			enemy->get_position().coordinate.distance_to(target);
		if (click_distance <= best_click_distance) {
			best_click_distance = click_distance;
			best = enemy;
		}
	}

	return best;
}

domain::player::Player *
CombatService::nearest_player(const domain::enemy::Enemy &enemy) const
{
	domain::player::Player *nearest = nullptr;
	double best_distance = ai_.attack_radius;

	for (domain::player::Player *player : players_.all()) {
		// Solo jugadores activos en el mismo mapa que el enemigo.
		if (player == nullptr || !player->can_act() ||
		    player->get_position().map_id !=
			    enemy.get_position().map_id) {
			continue;
		}

		const double distance =
			enemy.get_position().coordinate.distance_to(
				player->get_position().coordinate);
		if (distance <= best_distance) {
			best_distance = distance;
			nearest = player;
		}
	}

	return nearest;
}
} // namespace application::enemy
