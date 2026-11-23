#ifndef STARDEW_VALLEY_ENEMY_SPAWN_SERVICE_H
#define STARDEW_VALLEY_ENEMY_SPAWN_SERVICE_H

#include <memory>
#include <random>
#include <unordered_map>
#include <vector>

#include "behaviors/i_enemy_behavior.h"
#include "server/application/player/player_manager.h"
#include "server/core/types.h"
#include "server/domain/config/game_config.h"
#include "server/domain/enemy/enemy.h"
#include "../../domain/world/map/map.h"
#include "server/domain/world/world.h"

namespace application::enemy
{
/**
 * @brief Crea grupos de enemigos en zonas de aparición de cavernas.
 */
class EnemySpawnService final {
    public:
	EnemySpawnService(
		player::PlayerManager &players, domain::world::World &world,
		const domain::config::GameConfig::EnemyAI &ai,
		const std::vector<std::unique_ptr<IEnemyBehavior> > &behaviors,
		const std::unordered_map<EnemyKind, const IEnemyBehavior *>
			&behavior_by_kind,
		std::unordered_map<core::EnemyId, domain::enemy::Enemy> &enemies,
		std::mt19937 &rng, core::EnemyId &next_id,
		core::EnemyGroupId &next_group_id);

	/**
	 * @brief Llena las zonas de aparición de las cavernas con grupos.
	 *
	 * @pre El mundo, los comportamientos y el estado de enemigos son válidos.
	 */
	void spawn_enemies();

    private:
	player::PlayerManager &players_;
	domain::world::World &world_;
	const domain::config::GameConfig::EnemyAI &ai_;
	const std::vector<std::unique_ptr<IEnemyBehavior> > &behaviors_;
	const std::unordered_map<EnemyKind, const IEnemyBehavior *>
		&behavior_by_kind_;
	std::unordered_map<core::EnemyId, domain::enemy::Enemy> &enemies_;
	std::mt19937 &rng_;
	core::EnemyId &next_id_;
	core::EnemyGroupId &next_group_id_;

	/**
	 * @brief Comprueba si el mapa ya contiene un enemigo del tipo indicado.
	 *
	 * @param map Mapa que se inspeccionará.
	 * @param kind Tipo de enemigo buscado.
	 * @return true si el mapa ya contiene un enemigo de ese tipo.
	 */
	[[nodiscard]] bool has_enemy_kind(const domain::world::Map &map,
					  EnemyKind kind) const noexcept;

	/**
	 * @brief Selecciona los tipos de comportamiento habilitados en un mapa.
	 *
	 * @param map Mapa donde pueden aparecer enemigos.
	 * @return Comportamientos de grupo habilitados.
	 */
	[[nodiscard]] std::vector<const IEnemyBehavior *>
	group_options(const domain::world::Map &map) const;

	/**
	 * @brief Crea un enemigo e inicializa sus estadísticas según su tipo.
	 *
	 * @param kind Tipo asignado al enemigo.
	 * @param position Posición inicial en el mapa.
	 * @return Enemigo configurado.
	 */
	[[nodiscard]] domain::enemy::Enemy
	make_enemy(EnemyKind kind, domain::world::MapPosition position);

	/**
	 * @brief Selecciona un comportamiento según sus pesos de aparición.
	 *
	 * @param options Comportamientos habilitados.
	 * @return Puntero al comportamiento seleccionado.
	 */
	[[nodiscard]] const IEnemyBehavior *
	select_group(const std::vector<const IEnemyBehavior *> &options);

	/**
	 * @brief Ordena los candidatos por distancia desde la primera coordenada.
	 *
	 * @param candidates Coordenadas que se ordenarán en el mismo vector.
	 */
	void sort_by_distance(std::vector<math::Coordinate> &candidates);

	/**
	 * @brief Crea y registra un grupo de enemigos.
	 *
	 * @param map Mapa donde aparecerá el grupo.
	 * @param behavior Comportamiento que crea y vincula el grupo.
	 * @param candidates Coordenadas de aparición disponibles.
	 */
	void spawn_group(const domain::world::Map &map,
			 const IEnemyBehavior &behavior,
			 const std::vector<math::Coordinate> &candidates);

	/**
	 * @brief Genera los grupos configurados en un mapa de caverna.
	 *
	 * @param map Mapa cuyas zonas de aparición se procesarán.
	 */
	void spawn_in_map(const domain::world::Map &map);

	/**
	 * @brief Lista las coordenadas transitables y libres de la zona de aparición.
	 *
	 * @param map Mapa que se inspeccionará.
	 * @return Coordenadas disponibles para aparecer.
	 */
	[[nodiscard]] std::vector<math::Coordinate>
	available_tiles(const domain::world::Map &map) const;

	/**
	 * @brief Comprueba si un jugador o enemigo ocupa una coordenada.
	 *
	 * @param coordinate Coordenada que se comprobará.
	 * @param map Mapa al que pertenece la coordenada.
	 * @return true si un jugador o enemigo registrado ocupa la ubicación.
	 */
	[[nodiscard]] bool is_occupied(const math::Coordinate &coordinate,
				       const domain::world::Map &map) const;
};
} // namespace application::enemy

#endif // STARDEW_VALLEY_ENEMY_SPAWN_SERVICE_H
