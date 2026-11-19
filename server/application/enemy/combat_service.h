//
// Combate entre jugadores y enemigos.
//

#ifndef STARDEW_VALLEY_COMBAT_SERVICE_H
#define STARDEW_VALLEY_COMBAT_SERVICE_H

#include <chrono>
#include <unordered_map>
#include <vector>

#include "server/application/enemy/i_combat_event_listener.h"
#include "server/application/enemy/enemy_service.h"
#include "server/application/item/item_registry.h"
#include "server/application/player/player_manager.h"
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
	CombatService(player::PlayerManager &players,
		      const item::ItemRegistry &items,
		      domain::world::World &world, EnemyService &enemies,
		      const domain::config::GameConfig *config = nullptr);

	/**
	 * @brief Ataca con la espada al enemigo situado en la coordenada.
	 *
	 * Requiere que el jugador tenga una espada seleccionada y que el
	 * objetivo esté dentro del radio de ataque configurado.
	 *
	 * @param player_id Identificador del jugador que ataca.
	 * @param target Coordenada del tile cliqueado.
	 * @return Resultado con `handled`, `hit`, `target_died`, daño y oro.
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
	struct AttackTarget {
		domain::world::Map &map;
		const domain::enemy::Enemy &enemy;
	};

	player::PlayerManager &players_;
	const item::ItemRegistry &items_;
	domain::world::World &world_;
	EnemyService &enemies_;
	domain::config::GameConfig::Combat combat_;
	domain::config::GameConfig::EnemyAI ai_;
	std::int32_t weapon_damage_{ 10 };
	int action_energy_cost_{ 5 };
	std::unordered_map<core::EnemyId, double> attack_cooldowns_;
	std::vector<ICombatEventListener *> listeners_;

	/**
	 * @brief Notifica a los listeners la muerte de un enemigo.
	 *
	 * @param event Datos del enemigo derrotado y del jugador que lo mató.
	 */
	void
	notify_enemy_killed(const domain::community::EnemyDefeat &event) const;

	/**
	 * @brief Obtiene el objeto seleccionado actualmente por el jugador.
	 *
	 * @param player Jugador cuyo objeto seleccionado se consulta.
	 * @return Puntero al objeto seleccionado o nullptr si no tiene uno válido.
	 */
	[[nodiscard]] const domain::item::Item *
	selected_item(const domain::player::Player &player) const noexcept;

	/**
	 * @brief Determina si un objeto corresponde a una espada.
	 *
	 * @param item Objeto que se desea comprobar.
	 * @return true si el objeto es una espada, false en caso contrario.
	 */
	[[nodiscard]] static bool
	is_sword(const domain::item::Item *item) noexcept;

	/**
	 * @brief Resuelve mapa, bounds, radio y enemigo objetivo del ataque.
	 *
	 * Valida que el mapa del jugador exista, que el clic esté dentro de
	 * sus límites y del radio de ataque, y busca el enemigo vivo más
	 * cercano al clic dentro del radio.
	 *
	 * @param player Jugador que ataca.
	 * @param target Coordenada cliqueada.
	 * @return Mapa y enemigo resueltos, o std::nullopt si no hay objetivo
	 * válido al alcance.
	 */
	[[nodiscard]] std::optional<AttackTarget>
	resolve_attack_target(const domain::player::Player &player,
			      const math::Coordinate &target) const;

	/**
	 * @brief Aplica el ataque al enemigo y completa el resultado.
	 *
	 * @param player Jugador que ataca.
	 * @param target Enemigo y mapa ya validados.
	 * @param result Resultado de combate.
	 */
	void apply_attack(domain::player::Player &player,
			  const AttackTarget &target, CombatResult &result);

	/**
	 * @brief Busca un enemigo que pueda ser atacado en una posición determinada.
	 *
	 * @param player Jugador que realiza el ataque.
	 * @param target Coordenada hacia la que se dirige el ataque.
	 * @return Puntero al enemigo encontrado o nullptr si no hay un objetivo válido.
	 */
	[[nodiscard]] const domain::enemy::Enemy *
	find_attack_target(const domain::player::Player &player,
			   const math::Coordinate &target) const;

	/**
	 * @brief Busca al jugador más cercano a un enemigo.
	 *
	 * @param enemy Enemigo desde cuya posición se calcula la distancia.
	 * @return Puntero al jugador más cercano o nullptr si no hay jugadores disponibles.
	 */
	[[nodiscard]] domain::player::Player *
	nearest_player(const domain::enemy::Enemy &enemy) const;
};
} // namespace application::enemy

#endif // STARDEW_VALLEY_COMBAT_SERVICE_H
