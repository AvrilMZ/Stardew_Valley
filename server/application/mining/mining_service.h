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
#include "server/application/player/player_manager.h"
#include "server/core/types.h"
#include "server/domain/config/game_config.h"
#include "../../domain/world/map/map.h"
#include "server/domain/world/map_position.h"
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
 * Los minerales se generan en tiles marcados como `mineral_zone` por el
 * editor y se renuevan al comenzar un nuevo día.
 * Minar requiere tener el pico seleccionado y cliquea un tile dentro del
 * radio de interacción del jugador.
 */
class MiningService final {
    public:
	MiningService(player::PlayerManager &players,
		      const item::ItemRegistry &items,
		      domain::world::World &world,
		      const domain::config::GameConfig &config);

	/**
	 * @brief Ejecuta la acción de minar sobre la coordenada cliqueada.
	 *
	 * Verifica que el jugador tenga el pico equipado, que la coordenada
	 * esté dentro de su mapa y del radio de interacción, y que exista una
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

	struct MiningTarget {
		domain::world::Map &map;
		math::Coordinate coordinate;
		core::ItemId mineral_id{};
		std::int32_t hits_remaining{ 0 };
		bool will_deplete{ false };
	};

	player::PlayerManager &players_;
	const item::ItemRegistry &items_;
	domain::world::World &world_;
	domain::config::GameConfig::Mining mining_;
	double interaction_radius_{ 2.5 };
	int action_energy_cost_{ 5 };
	mutable std::mt19937 rng_;

	/**
	 * @brief Obtiene el objeto seleccionado por el jugador.
	 *
	 * @param player Jugador cuyo inventario se consulta.
	 * @return Objeto seleccionado o nullptr.
	 */
	[[nodiscard]] const domain::item::Item *
	selected_item(const domain::player::Player &player) const noexcept;

	/**
	 * @brief Comprueba si un objeto es un pico.
	 *
	 * @param item Objeto a comprobar.
	 * @return true si es un pico.
	 */
	[[nodiscard]] static bool
	is_pickaxe(const domain::item::Item *item) noexcept;

	/**
	 * @brief Busca la configuración de un mineral.
	 *
	 * @param id Identificador del mineral.
	 * @return Estadísticas del mineral o nullptr.
	 */
	[[nodiscard]] const domain::config::GameConfig::MineralStats *
	mineral_stats(const core::ItemId &id) const noexcept;

	/**
	 * @brief Resuelve el tile cliqueado dentro del radio del jugador.
	 *
	 * @param player Jugador que mina.
	 * @param clicked Coordenada del clic.
	 * @return Posición válida en el mapa o std::nullopt.
	 */
	[[nodiscard]] std::optional<domain::world::MapPosition>
	resolve_target(const domain::player::Player &player,
		       const math::Coordinate &clicked) const;

	/**
	 * @brief Resuelve mapa, coordenada y nodo de mineral del target.
	 *
	 * Valida alcance, existencia del mapa y que haya un nodo de mineral
	 * vivo en la casilla. Devuelve nullopt si no se puede minar ahí.
	 *
	 * @param player Jugador que mina.
	 * @param target Coordenada cliqueada.
	 * @return Objetivo de minado con datos del nodo, o nullopt.
	 */
	[[nodiscard]] std::optional<MiningTarget>
	resolve_mining_target(const domain::player::Player &player,
			      const math::Coordinate &target) const;

	/**
	 * @brief Comprueba que el inventario pueda recibir el mineral.
	 *
	 * @param player Jugador que mina.
	 * @param mineral_id Mineral que se entregaría.
	 * @return true si hay espacio y el item existe en el registro.
	 */
	[[nodiscard]] bool
	can_receive_mineral(const domain::player::Player &player,
			    const core::ItemId &mineral_id) const;

	/**
	 * @brief Aplica el golpe al nodo y completa el resultado.
	 *
	 * @param player Jugador que mina.
	 * @param target Objetivo ya validado.
	 * @param result Resultado a completar.
	 */
	void apply_hit(domain::player::Player &player,
		       const MiningTarget &target, MiningResult &result) const;

	/**
	 * @brief Tira una probabilidad uniforme [0, 1).
	 */
	[[nodiscard]] double roll() const;

	/**
	 * @brief Reúne los minerales que pueden aparecer en un mapa.
	 *
	 * Descarta los que todavía no están habilitados para el nivel de
	 * caverna o cuyo objeto no exista en el registro.
	 */
	[[nodiscard]] std::vector<MineralOption>
	options_for(const domain::world::Map &map) const;

	/**
	 * @brief Genera nodos de mineral en un mapa.
	 *
	 * @param map Mapa donde se generan los nodos.
	 */
	void spawn_in_map(domain::world::Map &map) const;

	/**
	 * @brief Reúne tiles de mineral libres de jugadores cercanos.
	 *
	 * @param map Mapa que se inspecciona.
	 * @return Coordenadas disponibles para colocar nodos.
	 */
	[[nodiscard]] std::vector<math::Coordinate>
	spawn_candidates(const domain::world::Map &map) const;

	/**
	 * @brief Calcula cuántos nodos se generan según la densidad configurada.
	 *
	 * @param candidate_count Cantidad de tiles disponibles.
	 * @return Número de nodos a colocar.
	 */
	[[nodiscard]] std::size_t
	nodes_to_spawn(std::size_t candidate_count) const noexcept;

	/**
	 * @brief Coloca los nodos elegidos en los tiles disponibles.
	 *
	 * @param map Mapa donde se colocan.
	 * @param candidates Tiles disponibles ya mezclados.
	 * @param options Minerales que pueden aparecer.
	 * @param count Cantidad de nodos a generar.
	 */
	void place_minerals(domain::world::Map &map,
			    const std::vector<math::Coordinate> &candidates,
			    const std::vector<MineralOption> &options,
			    std::size_t count) const;
};
} // namespace application::mining

#endif // STARDEW_VALLEY_MINING_SERVICE_H
