//
// Created by avril on 2/11/26.
//

#ifndef STARDEW_VALLEY_FARM_SERVICE_H
#define STARDEW_VALLEY_FARM_SERVICE_H

#include "server/application/farming/crop_registry.h"
#include "server/application/item/item_registry.h"
#include "server/application/player/player_manager.h"
#include "server/core/types.h"
#include "server/domain/config/game_config.h"
#include "server/domain/farming/crop.h"
#include "server/domain/world/world.h"

#include <cstdint>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace application::farming
{
/**
 * @brief Resultado de intentar usar una herramienta.
 *
 * `handled` indica que el item seleccionado es una herramienta reconocida y
 * que la acción no debe caer en el uso genérico de inventario.
 * `success` indica si la acción de mundo se pudo aplicar.
 */
struct ToolUseResult {
	bool handled{ false };
	bool success{ false };
};

/**
 * @brief Aviso de un cultivo que todavía necesita agua.
 */
struct WateringNotice {
	core::MapId map_id{};
	math::Coordinate coordinate{};
	std::string crop_id;
	std::int32_t waterings_needed{ 0 };
};

/**
 * @brief Gestiona las operaciones relacionadas con la agricultura.
 *
 * Coordina la interacción entre los jugadores, sus inventarios,
 * los objetos disponibles, los mapas y el registro de cultivos.
 *
 * También se encarga de avanzar el crecimiento de los cultivos
 * al comenzar un nuevo día.
 */
class FarmService final {
    public:
	FarmService(player::PlayerManager &players,
		    const item::ItemRegistry &items,
		    domain::world::World &world, const CropRegistry *crops,
		    const domain::config::GameConfig &config);

	/**
	 * @brief Marca como labrado un tile de una partida guardada.
	 */
	void restore_tilled(core::MapId map_id, math::Coordinate position);

	/**
	 * @brief Planta un cultivo persistido en disco con su estado.
	 *
	 * Busca la definición del cultivo por su id. Si el mapa o el cultivo
	 * ya no existen, no hace nada.
	 */
	void restore_crop(core::MapId map_id, math::Coordinate position,
			  const std::string &crop_id,
			  const domain::farming::CropState &state);

	/**
	 * @brief Intenta labrar la casilla cliqueada por el jugador.
	 *
	 * La casilla debe pertenecer al mapa actual del jugador y estar dentro
	 * del radio de acción permitido.
	 *
	 * @param player_id Identificador del jugador que realiza la acción.
	 * @param target Coordenada del tile cliqueado.
	 * @return true si la casilla pudo ser labrada, false en caso contrario.
	 */
	[[nodiscard]] bool till(core::PlayerId player_id,
				const math::Coordinate &target) const;

	/**
	 * @brief Ejecuta la acción correspondiente al objeto seleccionado.
	 *
	 * Reconoce herramientas y semillas para determinar qué operación debe
	 * realizarse sobre la casilla cliqueada:
	 * - Pala: intenta labrar.
	 * - Regadera: intenta regar el cultivo.
	 * - Semilla: intenta plantar el cultivo correspondiente.
	 * No consume semillas si la plantación falla.
	 *
	 * @param player_id Identificador del jugador que realiza la acción.
	 * @param target Coordenada del tile cliqueado.
	 * @return Resultado que indica si el objeto fue reconocido y si
	 * la acción pudo ejecutarse correctamente.
	 */
	[[nodiscard]] ToolUseResult
	use_selected_tool(core::PlayerId player_id,
			  const math::Coordinate &target) const;

	/**
	 * @brief Intenta regar el cultivo de la casilla cliqueada.
	 *
	 * Comprueba que el jugador exista y tenga una regadera seleccionada
	 * antes de intentar realizar el riego.
	 *
	 * @param player_id Identificador del jugador que realiza la acción.
	 * @param target Coordenada del tile cliqueado.
	 * @return true si el cultivo recibió el riego, false en caso contrario.
	 */
	[[nodiscard]] bool water(core::PlayerId player_id,
				 const math::Coordinate &target) const;

	/**
	 * @brief Intenta cosechar el cultivo de la casilla cliqueada.
	 *
	 * Calcula el resultado de la cosecha utilizando el valor de suerte
	 * proporcionado y comprueba que el inventario tenga espacio suficiente
	 * para almacenar el producto antes de realizarla. El valor de suerte
	 * debe ser determinista para que la validación de inventario coincida
	 * con el producto finalmente obtenido.
	 *
	 * @param player_id Identificador del jugador que realiza la cosecha.
	 * @param target Coordenada del tile cliqueado.
	 * @param luck Valor de suerte entre 0 y 1 utilizado para determinar
	 * la calidad del producto.
	 * @return El resultado de la cosecha si se realizó correctamente, o
	 * std::nullopt si no fue posible cosechar.
	 */
	[[nodiscard]] std::optional<domain::farming::HarvestResult>
	harvest(core::PlayerId player_id, const math::Coordinate &target,
		double luck) const;

	/**
	 * @brief Intenta cosechar generando un valor de suerte aleatorio.
	 *
	 * Delega en harvest(player_id, target, luck) tras obtener un valor
	 * uniforme en [0, 1) desde el generador interno. Es el punto de
	 * entrada de gameplay: encapsula la fuente de aleatoriedad para que
	 * los llamadores no gestionen su propio RNG.
	 *
	 * @param player_id Identificador del jugador que realiza la cosecha.
	 * @param target Coordenada del tile cliqueado.
	 * @return El resultado de la cosecha si se realizó correctamente, o
	 * std::nullopt si no fue posible cosechar.
	 */
	[[nodiscard]] std::optional<domain::farming::HarvestResult>
	harvest_with_random_luck(core::PlayerId player_id,
				 const math::Coordinate &target) const;

	/**
	 * @brief Avanza un día el crecimiento de todos los cultivos.
	 *
	 * Actualiza el estado de los cultivos de todos los mapas y recopila
	 * información sobre aquellos que necesitan riego durante el nuevo día.
	 *
	 * @return Lista de avisos con la ubicación y la cantidad de riegos que
	 * necesita cada cultivo.
	 */
	[[nodiscard]] std::vector<WateringNotice> advance_day() const;

	FarmService(const FarmService &) = delete;
	FarmService &operator=(const FarmService &) = delete;

    private:
	/**
	 * @brief Tile de granja ya validado (mapa + coordenada).
	 */
	struct FarmTile {
		domain::world::Map &map;
		math::Coordinate coordinate;
	};

	struct HarvestContext {
		domain::player::Player &player;
		domain::world::Map &map;
		math::Coordinate coordinate;
		const domain::farming::Crop &crop;
	};

	player::PlayerManager &players_;
	const item::ItemRegistry &items_;
	domain::world::World &world_;
	const CropRegistry *crops_{ nullptr };
	domain::config::GameConfig::PriceTable crop_prices_;
	std::unordered_map<std::string, double> quality_multipliers_;
	int action_energy_cost_{ 5 };
	double interaction_radius_{ 2.5 };
	mutable std::mt19937 rng_;

	/**
	 * @brief Resuelve target y valida que sea un tile de granja.
	 *
	 * Centraliza el patrón resolve_target + find_map + is_farm.
	 *
	 * @return nullopt si el target no es alcanzable o el mapa no es de
	 * granja.
	 */
	[[nodiscard]] std::optional<FarmTile>
	resolve_farm_tile(const domain::player::Player &player,
			  const math::Coordinate &target) const;

	/**
	 * @brief Resuelve jugador, mapa, coordenada y cultivo para cosechar.
	 *
	 * @param player_id Identificador del jugador que realiza la cosecha.
	 * @param target Coordenada del tile cliqueado.
	 * @return Contexto con las entidades resueltas, o std::nullopt si no
	 * se puede cosechar en esa casilla.
	 */
	[[nodiscard]] std::optional<HarvestContext>
	resolve_harvest_context(core::PlayerId player_id,
				const math::Coordinate &target) const;

	/**
	 * @brief Completa el precio de una cosecha según la configuración.
	 *
	 * Busca el precio de venta del producto y aplica el multiplicador de
	 * la calidad obtenida. Si no hay precio configurado, deja los campos
	 * de precio en cero.
	 *
	 * @param result Resultado de la cosecha que se desea completar.
	 */
	void
	apply_pricing(domain::farming::HarvestResult &result) const noexcept;

	/**
	 * @brief Obtiene el objeto seleccionado actualmente por el jugador.
	 *
	 * Consulta el espacio seleccionado del inventario y busca el objeto
	 * correspondiente en el registro de objetos.
	 *
	 * @param player Jugador cuyo objeto seleccionado se desea obtener.
	 * @return Puntero constante al objeto seleccionado, o nullptr si no
	 * hay ningún objeto seleccionado o no se encuentra.
	 */
	[[nodiscard]] const domain::item::Item *
	selected_item(const domain::player::Player &player) const noexcept;

	/**
	 * @brief Ejecuta el uso de pala o azada sobre el tile cliqueado.
	 *
	 * @param player Jugador que realiza la acción.
	 * @param target Coordenada del tile cliqueado.
	 * @return Resultado con `handled` siempre true (la herramienta aplica)
	 * y `success` indicando si se labró la casilla.
	 */
	[[nodiscard]] ToolUseResult
	use_shovel_or_hoe(domain::player::Player &player,
			  const math::Coordinate &target) const;

	/**
	 * @brief Ejecuta el uso de la regadera sobre el tile cliqueado.
	 *
	 * @param player Jugador que realiza la acción.
	 * @param target Coordenada del tile cliqueado.
	 * @return Resultado con `handled` siempre true (la herramienta aplica)
	 * y `success` indicando si se regó el cultivo.
	 */
	[[nodiscard]] ToolUseResult
	use_watering_can(domain::player::Player &player,
			 const math::Coordinate &target) const;

	/**
	 * @brief Ejecuta la plantación de la semilla seleccionada.
	 *
	 * @param player Jugador que realiza la acción.
	 * @param target Coordenada del tile cliqueado.
	 * @return Resultado con `handled` siempre true (la semilla aplica)
	 * y `success` indicando si se plantó el cultivo.
	 */
	[[nodiscard]] ToolUseResult
	use_seed(domain::player::Player &player,
		 const math::Coordinate &target) const;

	/**
	 * @brief Comprueba si un objeto es una herramienta de un tipo
	 * específico.
	 *
	 * @param item Objeto que se desea comprobar.
	 * @param tool_kind Identificador del tipo de herramienta esperado.
	 * @return true si el objeto es una herramienta del tipo indicado,
	 * false en caso contrario.
	 */
	[[nodiscard]] static bool is_tool(const domain::item::Item *item,
					  std::string_view tool_kind) noexcept;

	/**
	 * @brief Ejecuta el plantado sobre un tile ya validado.
	 *
	 * Asume que `tile` es de granja y que `definition` corresponde a la
	 * semilla seleccionada. Solo planta y consume la semilla,
	 * no revalida ni cobra energía.
	 *
	 * @param player Jugador que realiza la plantación
	 * @param tile Tile de granja se plantará.
	 * @param definition Definición de cultivo asociada a la semilla
	 * seleccionada, ya validada contra el catálogo.
	 * @return true si el cultivo pudo plantarse, false en caso contrario.
	 */
	[[nodiscard]] bool
	plant_at(domain::player::Player &player, const FarmTile &tile,
		 const domain::farming::CropDefinition &definition) const;

	/**
	 * @brief Valida que la casilla cliqueada sea alcanzable por el jugador.
	 *
	 * Comprueba que el mapa exista, que la coordenada esté dentro de sus
	 * límites y que la distancia al jugador no supere el radio de acción.
	 *
	 * @param player Jugador que realiza la acción.
	 * @param clicked Coordenada cliqueada por el cliente.
	 * @return La posición del mapa y la coordenada validada, o std::nullopt
	 * si no es alcanzable.
	 */
	[[nodiscard]] std::optional<domain::world::MapPosition>
	resolve_target(const domain::player::Player &player,
		       const math::Coordinate &clicked) const;
};
} // namespace application::farming

#endif // STARDEW_VALLEY_FARM_SERVICE_H
