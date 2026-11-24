//
// Cofres abandonados de las cavernas.
//

#ifndef STARDEW_VALLEY_DUNGEON_CHEST_SERVICE_H
#define STARDEW_VALLEY_DUNGEON_CHEST_SERVICE_H

#include <cstdint>
#include <random>
#include <unordered_set>
#include <vector>

#include "server/application/enemy/enemy_service.h"
#include "server/application/player/player_manager.h"
#include "server/core/types.h"
#include "server/domain/config/game_config.h"
#include "../../domain/world/map/map.h"
#include "server/domain/world/map_position.h"
#include "server/domain/world/world.h"
#include "server/domain/decoration/chest.h"

namespace application::dungeon
{
/**
 * @brief Genera y abre los cofres abandonados de las cavernas.
 *
 * Los cofres se renuevan al comenzar cada día.
 */
class DungeonChestService final {
    public:
	DungeonChestService(player::PlayerManager &players,
			    domain::world::World &world,
			    enemy::EnemyService &enemies,
			    const domain::config::GameConfig &config);

	/**
	 * @brief Elimina los cofres actuales y genera los del nuevo día.
	 */
	void advance_day();

	/**
	 * @brief Genera cofres abandonados en las cavernas del mundo.
	 */
	void spawn_chests();

	/**
	 * @brief Intenta abrir el cofre situado en una coordenada.
	 *
	 * @param player_id Jugador que interactúa.
	 * @param coordinate Coordenada cliqueada.
	 * @return Resultado de la interacción.
	 */
	[[nodiscard]] domain::decoration::DungeonChestOpenResult
	open_at(core::PlayerId player_id, const math::Coordinate &coordinate);

	/**
	 * @brief Abre un cofre concreto y entrega su oro al jugador.
	 */
	[[nodiscard]] domain::decoration::DungeonChestOpenResult
	open(core::PlayerId player_id, core::PlaceableId chest_id);

	/** @brief Obtiene todos los cofres generados. */
	[[nodiscard]] const std::vector<domain::decoration::DungeonChest> &
	chests() const noexcept;

	/**
	 * @brief Busca el cofre situado en una coordenada.
	 *
	 * @param map_id Identificador del mapa.
	 * @param coordinate Coordenada a inspeccionar.
	 * @return Cofre encontrado o nullptr.
	 */
	[[nodiscard]] const domain::decoration::DungeonChest *
	find_at(core::MapId map_id,
		const math::Coordinate &coordinate) const noexcept;

	/**
	 * @brief Obtiene los cofres ubicados en un mapa.
	 *
	 * @param map_id Identificador del mapa.
	 * @return Vector de punteros constantes a los cofres del mapa.
	 */
	[[nodiscard]] std::vector<const domain::decoration::DungeonChest *>
	in_map(core::MapId map_id) const;

	/**
	 * @brief Devuelve los mapas cuyos cofres cambiaron (se abrió uno o se
	 * generaron los del día) y todavía no fueron enviados a los jugadores.
	 */
	[[nodiscard]] const std::unordered_set<core::MapId> &
	maps_with_changed_chests() const noexcept;

	/**
	 * @brief Borra los cambios ya avisados a los jugadores.
	 */
	void clear_changed_maps() noexcept;

	DungeonChestService(const DungeonChestService &) = delete;
	DungeonChestService &operator=(const DungeonChestService &) = delete;

    private:
	player::PlayerManager &players_;
	domain::world::World &world_;
	enemy::EnemyService &enemies_;
	domain::config::GameConfig::Dungeon::Chests config_;
	std::vector<domain::decoration::DungeonChest> chests_;
	// Mapas cuyos cofres cambiaron y todavía no se enviaron a los jugadores.
	std::unordered_set<core::MapId> changed_maps_;
	double interaction_radius_{ 2.5 };
	std::uint32_t next_chest_id_{ 1 };
	mutable std::mt19937 rng_;

	/**
	 * @brief Busca un cofre por su identificador de lugar.
	 *
	 * @param chest_id Identificador del cofre.
	 * @return Cofre encontrado o nullptr.
	 */
	[[nodiscard]] domain::decoration::DungeonChest *
	find_chest(core::PlaceableId chest_id) noexcept;

	/**
	 * @brief Comprueba si un jugador o enemigo ocupa la coordenada.
	 *
	 * @param map Mapa al que pertenece la coordenada.
	 * @param coordinate Coordenada a comprobar.
	 * @return true si la casilla está ocupada.
	 */
	[[nodiscard]] bool
	is_occupied(const domain::world::Map &map,
		    const math::Coordinate &coordinate) const;

	/**
	 * @brief Genera los cofres fijos declarados en el mapa.
	 *
	 * @param map Mapa que se inspecciona.
	 * @return true si el mapa tenía cofres fijos.
	 */
	bool spawn_fixed_chests(const domain::world::Map &map);

	/**
	 * @brief Lista los tiles libres donde puede aparecer un cofre.
	 *
	 * @param map Mapa que se inspecciona.
	 * @return Coordenadas disponibles.
	 */
	[[nodiscard]] std::vector<math::Coordinate>
	free_tiles(const domain::world::Map &map) const;

	/**
	 * @brief Genera cofres aleatorios sobre los tiles indicados.
	 *
	 * @param map Mapa donde aparecen.
	 * @param candidates Tiles disponibles ya mezclados.
	 */
	void spawn_random_chests(const domain::world::Map &map,
				 std::vector<math::Coordinate> &candidates);

	/**
	 * @brief Añade un cofre con oro aleatorio en una coordenada.
	 *
	 * @param map Mapa donde se coloca.
	 * @param coordinate Coordenada del cofre.
	 */
	void add_chest(const domain::world::Map &map,
		       const math::Coordinate &coordinate);
};
} // namespace application::dungeon

#endif // STARDEW_VALLEY_DUNGEON_CHEST_SERVICE_H
