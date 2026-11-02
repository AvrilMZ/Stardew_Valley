//
// Created by avril on 2/11/26.
//

#ifndef STARDEW_VALLEY_FARM_SERVICE_H
#define STARDEW_VALLEY_FARM_SERVICE_H

#include "server/application/item/item_registry.h"
#include "server/application/ports/i_player_manager.h"
#include "server/core/types.h"
#include "server/domain/world/world.h"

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

class FarmService final {
    public:
	FarmService(ports::IPlayerManager &players,
		    const item::ItemRegistry &items,
		    domain::world::World &world);

	/**
	 * @brief Labra el tile que el jugador tiene delante con la pala.
	 *
	 * Sólo se puede labrar en un mapa de tipo granja y sobre tiles
	 * labrables que todavía no hayan sido labradas.
	 *
	 * @return true si el tile quedó labrado.
	 */
	[[nodiscard]] bool till(core::PlayerId player_id) const;

	/**
	 * @brief Ejecuta la herramienta seleccionada, si es una acción de granja.
	 */
	[[nodiscard]] ToolUseResult use_selected_tool(core::PlayerId player_id) const;

	FarmService(const FarmService &) = delete;
	FarmService &operator=(const FarmService &) = delete;

    private:
	ports::IPlayerManager &players_;
	const item::ItemRegistry &items_;
	domain::world::World &world_;

	/**
	 * @brief Obtiene el objeto seleccionado actualmente por el jugador.
	 *
	 * @param player El jugador cuyo objeto seleccionado se desea obtener.
	 * @return Un puntero al objeto seleccionado, o nullptr si el jugador
	 * no tiene ninguno o si no se encuentra el objeto correspondiente.
	 */
	[[nodiscard]] const domain::item::Item *
	selected_item(const domain::player::Player &player) const noexcept;

	/**
	 * @brief Comprueba si un objeto es una pala.
	 *
	 * @param item Puntero al objeto que se desea comprobar.
	 * @return true si el objeto es una pala, false en caso contrario.
	 */
	[[nodiscard]] static bool
	is_shovel(const domain::item::Item *item) noexcept;

	/**
	 * @brief Intenta labrar la casilla ubicada delante del jugador.
	 *
	 * @param player El jugador que realiza la acción.
	 * @return true si la casilla pudo ser labrada, false si el jugador
	 * no se encuentra en un mapa de granja o si la operación falla.
	 */
	[[nodiscard]] bool till_in_front(const domain::player::Player &player) const;
};
} // namespace application::farming

#endif //STARDEW_VALLEY_FARM_SERVICE_H
