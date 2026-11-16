//
// Created by avril on 2/11/26.
//

#ifndef STARDEW_VALLEY_FARM_SERVICE_H
#define STARDEW_VALLEY_FARM_SERVICE_H

#include "server/application/farming/crop_registry.h"
#include "server/application/item/item_registry.h"
#include "server/application/ports/i_player_manager.h"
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
	FarmService(ports::IPlayerManager &players,
		    const item::ItemRegistry &items,
		    domain::world::World &world,
		    const CropRegistry *crops = nullptr,
		    const domain::config::GameConfig *config = nullptr);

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
	 * para almacenar el producto antes de realizarla.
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
	 * @brief Intenta cosechar el cultivo de la casilla cliqueada.
	 *
	 * Genera un valor de suerte aleatorio entre 0 y 1 y lo utiliza
	 * para determinar la calidad del producto obtenido.
	 *
	 * @param player_id Identificador del jugador que realiza la cosecha.
	 * @param target Coordenada del tile cliqueado.
	 * @return El resultado de la cosecha si se realizó correctamente, o
	 * std::nullopt si no fue posible cosechar.
	 */
	[[nodiscard]] std::optional<domain::farming::HarvestResult>
	harvest(core::PlayerId player_id,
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
	ports::IPlayerManager &players_;
	const item::ItemRegistry &items_;
	domain::world::World &world_;
	const CropRegistry *crops_{ nullptr };
	domain::config::PriceTable crop_prices_;
	std::unordered_map<std::string, double> quality_multipliers_;
	int action_energy_cost_{ 5 };
	mutable std::mt19937 rng_;

	/**
	 * @brief Completa el precio de una cosecha según la configuración.
	 *
	 * Busca el precio de venta del producto y aplica el multiplicador de
	 * la calidad obtenida. Si no hay precio configurado, deja los campos
	 * de precio en cero.
	 *
	 * @param result Resultado de la cosecha que se desea completar.
	 */
	void apply_pricing(
		domain::farming::HarvestResult &result) const noexcept;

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
	 * @brief Comprueba si un objeto es una herramienta de un tipo
	 * específico.
	 *
	 * @param item Objeto que se desea comprobar.
	 * @param tool_kind Identificador del tipo de herramienta esperado.
	 * @return true si el objeto es una herramienta del tipo indicado,
	 * false en caso contrario.
	 */
	[[nodiscard]] static bool
	is_tool(const domain::item::Item *item,
		std::string_view tool_kind) noexcept;

	/**
	 * @brief Intenta labrar una casilla concreta.
	 *
	 * @param player Jugador que realiza la acción.
	 * @param target Coordenada del tile cliqueado.
	 * @return true si la casilla pudo ser labrada, false en caso contrario.
	 */
	[[nodiscard]] bool
	till_at(const domain::player::Player &player,
		const math::Coordinate &target) const;

	/**
	 * @brief Intenta regar el cultivo de una casilla concreta.
	 *
	 * @param player Jugador que realiza la acción.
	 * @param target Coordenada del tile cliqueado.
	 * @return true si el cultivo recibió el riego, false en caso contrario.
	 */
	[[nodiscard]] bool
	water_at(const domain::player::Player &player,
		 const math::Coordinate &target) const;

	/**
	 * @brief Intenta plantar la semilla seleccionada en una casilla concreta.
	 *
	 * Busca la definición del cultivo asociada a la semilla seleccionada,
	 * crea una instancia del cultivo e intenta plantarla en el mapa.
	 * Si la operación tiene éxito, consume una unidad de la semilla.
	 *
	 * @param player Jugador que realiza la plantación.
	 * @param target Coordenada del tile cliqueado.
	 * @return true si el cultivo pudo plantarse, false en caso contrario.
	 */
	[[nodiscard]] bool
	plant_at(domain::player::Player &player,
		 const math::Coordinate &target) const;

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
