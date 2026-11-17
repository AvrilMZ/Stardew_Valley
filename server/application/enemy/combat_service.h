//
// Combate entre jugadores y enemigos.
//

#ifndef STARDEW_VALLEY_COMBAT_SERVICE_H
#define STARDEW_VALLEY_COMBAT_SERVICE_H

#include <chrono>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "server/application/enemy/i_combat_event_listener.h"
#include "server/application/enemy/enemy_service.h"
#include "server/application/item/item_registry.h"
#include "server/application/ports/i_player_manager.h"
#include "server/core/types.h"
#include "server/domain/config/game_config.h"
#include "server/domain/player/player.h"
#include "server/domain/world/map.h"
#include "server/domain/world/world.h"

namespace application::enemy
{
/**
 * @brief Ataque realizado por un enemigo durante una actualización.
 */
struct EnemyAttackEvent {
	core::EnemyId enemy_id{};
	core::PlayerId player_id{};
	std::int32_t damage{ 0 };
	bool player_died{ false };
};

/**
 * @brief Resultado del ataque de la espada de un jugador.
 */
struct CombatResult {
	bool handled{ false };
	bool hit{ false };
	bool target_died{ false };
	std::int32_t damage{ 0 };
	std::int32_t gold_reward{ 0 };
};

/**
 * @brief Resuelve el combate del jugador contra los enemigos y viceversa.
 *
 * La espada del jugador hace el daño configurado en `player.weapon_damage`.
 * Los enemigos atacan al jugador más cercano dentro de su radio de ataque,
 * respetando un enfriamiento. Al morir un enemigo, el oro configurado se
 * entrega al jugador que hizo el golpe final.
 */
class CombatService final {
    public:
	CombatService(ports::IPlayerManager &players,
		      const item::ItemRegistry &items,
		      domain::world::World &world, EnemyService &enemies,
		      const domain::config::GameConfig *config = nullptr);

	/**
	 * @brief Ataca con la espada al enemigo situado en la coordenada.
	 *
	 * Requiere que el jugador tenga una espada seleccionada y que el
	 * objetivo esté dentro del radio de ataque configurado.
	 */
	[[nodiscard]] CombatResult
	player_attack(core::PlayerId player_id, const math::Coordinate &target);

	/**
	 * @brief Registra un observador de muertes de enemigos.
	 */
	void add_listener(ICombatEventListener *listener) noexcept;

	/**
	 * @brief Actualiza los enfriamientos y hace atacar a los enemigos.
	 *
	 * @param dt Tiempo transcurrido desde la actualización anterior.
	 * @return Ataques realizados durante esta actualización.
	 */
	[[nodiscard]] std::vector<EnemyAttackEvent>
	update(std::chrono::duration<double> dt);

	/**
	 * @brief Reinicia los enfriamientos al comenzar un día.
	 */
	void advance_day();

	/**
	 * @brief Aplica daño directo a cualquier entidad dañable.
	 *
	 * @return Daño efectivamente aplicado
	 */
	std::int32_t apply_damage(domain::capabilities::IDamageable &target,
				  std::int32_t amount);

	CombatService(const CombatService &) = delete;
	CombatService &operator=(const CombatService &) = delete;

    private:
	ports::IPlayerManager &players_;
	const item::ItemRegistry &items_;
	domain::world::World &world_;
	EnemyService &enemies_;
	domain::config::GameConfig::Combat combat_;
	domain::config::GameConfig::EnemyAI ai_;
	std::int32_t weapon_damage_{ 10 };
	int action_energy_cost_{ 5 };
	std::unordered_map<core::EnemyId, double> attack_cooldowns_;
	std::vector<ICombatEventListener *> listeners_;

	void notify_enemy_killed(const domain::enemy::Enemy &enemy,
				 core::PlayerId player_id,
				 std::int32_t cavern_level) const;

	[[nodiscard]] const domain::item::Item *
	selected_item(const domain::player::Player &player) const noexcept;

	[[nodiscard]] static bool
	is_sword(const domain::item::Item *item) noexcept;

	[[nodiscard]] const domain::enemy::Enemy *
	find_attack_target(const domain::player::Player &player,
			   const math::Coordinate &target) const;

	[[nodiscard]] domain::player::Player *
	nearest_player(const domain::enemy::Enemy &enemy) const;
};
} // namespace application::enemy

#endif // STARDEW_VALLEY_COMBAT_SERVICE_H
