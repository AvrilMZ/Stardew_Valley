//
// Creación, movimiento y estado interno de los enemigos.
//

#ifndef STARDEW_VALLEY_ENEMY_SERVICE_H
#define STARDEW_VALLEY_ENEMY_SERVICE_H

#include <chrono>
#include <cstddef>
#include <memory>
#include <random>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "behaviors/i_enemy_behavior.h"
#include "server/application/enemy/enemy_spawn_service.h"
#include "server/application/enemy/nearest_player_service.h"
#include "server/application/player/player_manager.h"
#include "server/core/types.h"
#include "server/domain/config/game_config.h"
#include "server/domain/enemy/enemy.h"
#include "../../domain/world/map/map.h"
#include "server/domain/world/map_position.h"
#include "server/domain/world/world.h"

namespace application::enemy
{
/**
 * @brief Gestiona la aparición, el movimiento y las habilidades de enemigos.
 *
 * Los enemigos sólo aparecen en los tiles marcados como `spawn_zone`.
 * Si un jugador está dentro del radio de cercanía, el enemigo lo persigue,
 * en caso contrario se mueve en una dirección aleatoria.
 */
class EnemyService final {
    public:
	EnemyService(player::PlayerManager &players,
		     domain::world::World &world,
		     const domain::config::GameConfig *config = nullptr);

	/**
	 * @brief Inicia un día nuevo y genera nuevamente los enemigos.
	 */
	void advance_day();

	/**
	 * @brief Elimina los enemigos actuales y genera nuevos en zonas de aparición.
	 */
	void spawn_enemies();

	/**
	 * @brief Actualiza el estado, reaparición y movimiento de los enemigos.
	 *
	 * @param dt Tiempo transcurrido desde la actualización anterior.
	 */
	void update(std::chrono::duration<double> dt);

	/**
	 * @brief Aplica daño a un enemigo y resuelve los efectos de su muerte.
	 *
	 * @param id Identificador del enemigo.
	 * @param amount Cantidad de daño que se desea aplicar.
	 * @return Resultado del impacto y sus efectos.
	 */
	[[nodiscard]] domain::enemy::AttackOutcome
	damage_enemy(core::EnemyId id, std::int32_t amount);

	/**
	 * @brief Registra que un jugador murió o está gravemente herido.
	 *
	 * @param player_id Identificador del jugador.
	 */
	void notify_player_gravely_wounded(core::PlayerId player_id);

	/**
	 * @brief Busca un enemigo por su identificador.
	 *
	 * @param id Identificador del enemigo.
	 * @return Puntero constante al enemigo o nullptr si no existe.
	 */
	[[nodiscard]] const domain::enemy::Enemy *
	find(core::EnemyId id) const noexcept;

	/**
	 * @brief Obtiene todos los enemigos registrados.
	 *
	 * @return Vector de punteros constantes.
	 */
	[[nodiscard]] std::vector<const domain::enemy::Enemy *> all() const;

	/**
	 * @brief Obtiene los enemigos ubicados en un mapa.
	 *
	 * @param map_id Identificador del mapa.
	 * @return Vector de punteros constantes.
	 */
	[[nodiscard]] std::vector<const domain::enemy::Enemy *>
	in_map(core::MapId map_id) const;

	/**
	 * @brief Obtiene la cantidad de enemigos registrados.
	 *
	 * @return Cantidad de enemigos vivos o muertos aún registrados.
	 */
	[[nodiscard]] std::size_t count() const noexcept;

	EnemyService(const EnemyService &) = delete;
	EnemyService &operator=(const EnemyService &) = delete;

    private:
	player::PlayerManager &players_;
	NearestPlayerService nearest_player_service_;
	domain::world::World &world_;
	domain::config::GameConfig::EnemyAI ai_;
	std::vector<std::unique_ptr<IEnemyBehavior> > behaviors_;
	std::unordered_map<EnemyKind, const IEnemyBehavior *> behavior_by_kind_;
	std::unordered_map<core::EnemyId, domain::enemy::Enemy> enemies_;
	std::unordered_map<core::EnemyId, double> move_accumulators_;
	std::unordered_set<core::PlayerId> wounded_players_;
	mutable std::mt19937 rng_;
	core::EnemyId next_id_{ 1 };
	core::EnemyGroupId next_group_id_{ 1 };
	EnemySpawnService spawner_;

	/**
	 * @brief Obtiene la configuración de una especie o sus valores por defecto.
	 *
	 * @param config Configuración que contiene las estadísticas.
	 * @param kind Identificador textual de la especie.
	 * @return Estadísticas configuradas o estadísticas por defecto.
	 */
	[[nodiscard]] domain::config::GameConfig::EnemyStats
	stats_or(const domain::config::GameConfig &config,
		 const std::string_view &kind) const;

	/**
	 * @brief Registra un comportamiento y su búsqueda por tipo.
	 *
	 * @param behavior Comportamiento que se agrega al servicio.
	 */
	void add_behavior(std::unique_ptr<IEnemyBehavior> behavior);

	/**
	 * @brief Busca el comportamiento asociado a un tipo de enemigo.
	 *
	 * @param kind Tipo de enemigo.
	 * @return Puntero constante al comportamiento o nullptr si no existe.
	 */
	[[nodiscard]] const IEnemyBehavior *
	behavior_for(EnemyKind kind) const noexcept;

	/**
	 * @brief Avanza un enemigo una unidad del mundo.
	 *
	 * @param enemy Enemigo cuya posición se actualizará.
	 * @param map Mapa en el que se encuentra.
	 * @return true si avanzó; false si quedó bloqueado.
	 */
	[[nodiscard]] bool move_enemy(domain::enemy::Enemy &enemy,
				      const domain::world::Map &map) const;

	/**
	 * @brief Comprueba si un jugador está gravemente herido.
	 *
	 * @param player Jugador que se desea comprobar.
	 * @return true si está inconsciente o bajo el umbral configurado.
	 */
	[[nodiscard]] bool
	is_gravely_wounded(const domain::player::Player &player) const noexcept;

	/**
	 * @brief Actualiza el registro de jugadores gravemente heridos.
	 */
	void update_wounded_players();

	/**
	 * @brief Activa el efecto de sangre en una posición del mundo.
	 *
	 * @param position Posición que provoca el efecto.
	 */
	void trigger_blood(const domain::world::MapPosition &position);
};
} // namespace application::enemy

#endif // STARDEW_VALLEY_ENEMY_SERVICE_H
