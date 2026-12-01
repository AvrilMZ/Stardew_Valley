#ifndef STARDEW_VALLEY_MAP_HANDLERS_H
#define STARDEW_VALLEY_MAP_HANDLERS_H

#include <memory>
#include <vector>

#include "common/protocol/server/message/msg_world_overview.h"
#include "server/application/dungeon/dungeon_chest_service.h"
#include "common/protocol/server/message/dto/map_point_dto.h"
#include "server/application/client_request.h"
#include "server/application/player/player_manager.h"
#include "server/domain/world/map/map.h"
#include "server/domain/world/map/map_element.h"
#include "server/domain/world/world.h"
#include "server/infrastructure/game/command_handler.h"
#include "server/infrastructure/game/state/map_layout_builder.h"
#include "server/infrastructure/network/clients_monitor.h"

namespace infrastructure::game
{

/**
 * @brief Atiende la apertura y el cierre del mapa general.
 *
 * Al abrirlo, se le manda al jugador el mapa general (todos los mapas y los
 * lugares a marcar), la vista previa de los mapas que se dibujan y se marca
 * que lo tiene abierto, para que en cada tick
 * reciba dónde está cada jugador. Al cerrarlo, se desmarca.
 */
class MapHandlers final {
    public:
	static void register_handlers(
		CommandHandler &handler,
		application::player::PlayerManager &players,
		const domain::world::World &world, net::ClientsMonitor &monitor,
		const application::dungeon::DungeonChestService &dungeon_chests);

    private:
	using PointOfInterest = Protocol::Server::Message::DTO::PointOfInterest;

	static void handle_map_open(const application::ClientRequest &request,
				    application::player::PlayerManager &players,
				    const domain::world::World &world,
				    net::ClientsMonitor &monitor,
				    const MapLayoutBuilder &layouts);

	static void
	handle_map_close(const application::ClientRequest &request,
			 application::player::PlayerManager &players);

	/**
	 * @brief Arma el mapa general: todos los mapas del mundo y los lugares
	 * que se marcan en ellos.
	 */
	static std::shared_ptr<Protocol::Server::Message::WorldOverview>
	overview_message(const domain::world::World &world);

	/**
	 * @brief Indica si el mapa se dibuja en el mapa general: sólo la granja
	 * y el pueblo. Las cavernas y los interiores no.
	 */
	static bool is_previewed(const domain::world::Map &map);

	/**
	 * @brief Le manda al jugador el layout de cada mapa que se dibuja en el
	 * mapa general, para que lo dibuje en miniatura.
	 */
	static void send_previews(core::PlayerId player_id,
				  const domain::world::World &world,
				  net::ClientsMonitor &monitor,
				  const MapLayoutBuilder &layouts);

	/**
	 * @brief Lugares a marcar de un mapa (cabañas, comerciantes, centro
	 * comunitario y entrada a la mazmorra).
	 */
	static std::vector<PointOfInterest>
	points_of(const domain::world::World &world,
		  const domain::world::Map &map);

	/**
	 * @brief Indica si el elemento es un portal que lleva a la caverna
	 * desde afuera de ella. Los portales entre niveles no cuentan.
	 */
	static bool
	is_dungeon_entrance(const domain::world::World &world,
			    const domain::world::Map &map,
			    const domain::world::MapElement &element);
};

} // namespace infrastructure::game

#endif // STARDEW_VALLEY_MAP_HANDLERS_H
