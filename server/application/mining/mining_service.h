//
// Created by avril on 15/11/26.
//

#ifndef STARDEW_VALLEY_MINING_SERVICE_H
#define STARDEW_VALLEY_MINING_SERVICE_H

#include <cstdint>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "server/application/item/item_registry.h"
#include "server/application/ports/i_player_manager.h"
#include "server/core/types.h"
#include "server/domain/config/game_config.h"
#include "server/domain/world/map.h"
#include "server/domain/world/map_position.h"
#include "server/domain/world/spawn_zone.h"
#include "server/domain/world/world.h"

namespace application::mining
{
/**
 * @brief Resultado de usar el pico sobre una piedra.
 *
 * `handled` indica que el objeto seleccionado era el pico, aunque el golpe
 * no haya podido aplicarse. `success` indica que la piedra recibió el golpe.
 */
struct MiningResult {
	bool handled{ false };
	bool success{ false };
	bool depleted{ false }; // Agotado de minerales
	bool item_obtained{ false };
	bool broke{ false };
	bool orc_herd{ false };
	core::ItemId mineral_id{};
	std::int32_t hits_remaining{ 0 };
};

/**
 * @brief Gestiona la aparición de minerales y la acción de minar.
 *
 * Los minerales se generan dentro de las zonas declaradas por el editor
 * (`spawn_zones` de tipo MINERALS) y se renuevan al comenzar un nuevo día.
 * Minar requiere tener el pico seleccionado y cliquea un tile dentro del
 * radio de acción del jugador.
 */
class MiningService final {
    public:
	MiningService(ports::IPlayerManager &players,
		      const item::ItemRegistry &items,
		      domain::world::World &world,
		      const domain::config::GameConfig *config = nullptr);

	/**
	 * @brief Ejecuta la acción de minar sobre la coordenada cliqueada.
	 *
	 * Verifica que el jugador tenga el pico equipado, que la coordenada
	 * esté dentro de su mapa y del radio de acción, y que exista una
	 * piedra con mineral. Cada golpe descuenta golpes restantes; al
	 * romperse la piedra se intenta entregar el material.
	 *
	 * @param player_id Identificador del jugador.
	 * @param target Coordenada del tile cliqueado.
	 * @return Resultado del intento de minado.
	 */
	[[nodiscard]] MiningResult
	use_selected_tool(core::PlayerId player_id,
			  const math::Coordinate &target) const;

	/**
	 * @brief Elimina los minerales actuales y genera los del nuevo día.
	 */
	void advance_day() const;

	/**
	 * @brief Genera minerales en todas las zonas válidas del mundo.
	 *
	 * También se usa al iniciar la partida para que las cavernas tengan
	 * minerales desde el primer día.
	 */
	void spawn_minerals() const;

	MiningService(const MiningService &) = delete;
	MiningService &operator=(const MiningService &) = delete;

    private:
	struct MineralOption {
		std::string id;
		std::int32_t weight{ 0 };
	};

	ports::IPlayerManager &players_;
	const item::ItemRegistry &items_;
	domain::world::World &world_;
	domain::config::GameConfig::Mining mining_;
	int action_energy_cost_{ 5 };
	mutable std::mt19937 rng_;

	[[nodiscard]] const domain::item::Item *
	selected_item(const domain::player::Player &player) const noexcept;

	[[nodiscard]] static bool
	is_pickaxe(const domain::item::Item *item) noexcept;

	[[nodiscard]] const domain::config::GameConfig::MineralStats *
	mineral_stats(const core::ItemId &id) const noexcept;

	[[nodiscard]] std::optional<domain::world::MapPosition>
	resolve_target(const domain::player::Player &player,
		       const math::Coordinate &clicked) const;

	/**
	 * @brief Reúne los minerales que pueden aparecer en un mapa.
	 *
	 * Descarta los que todavía no están habilitados para el nivel de
	 * caverna o cuyo objeto no exista en el registro.
	 */
	[[nodiscard]] std::vector<MineralOption>
	options_for(const domain::world::Map &map) const;

	/**
	 * @brief Genera los minerales de una zona rectangular.
	 */
	void spawn_in_zone(domain::world::Map &map,
			   const domain::world::SpawnZone &zone) const;

	void spawn_in_map(domain::world::Map &map) const;
};
} // namespace application::mining

#endif // STARDEW_VALLEY_MINING_SERVICE_H
