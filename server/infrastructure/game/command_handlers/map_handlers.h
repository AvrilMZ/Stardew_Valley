#ifndef STARDEW_VALLEY_MAP_HANDLERS_H
#define STARDEW_VALLEY_MAP_HANDLERS_H

#include <memory>
#include <vector>

#include "common/protocol/server/message/msg_world_overview.h"
#include "common/protocol/server/message/dto/map_point_dto.h"
#include "server/application/client_request.h"
#include "server/application/player/player_manager.h"
#include "server/domain/world/map/map.h"
#include "server/domain/world/map/map_element.h"
#include "server/domain/world/world.h"
#include "server/infrastructure/game/command_handler.h"
#include "server/infrastructure/network/clients_monitor.h"

namespace infrastructure::game
{

/**
 * @brief Atiende la apertura y el cierre del mapa general.
 *
 * Al abrirlo, se le manda al jugador el mapa general (todos los mapas y los
 * lugares a marcar) y se marca que lo tiene abierto, para que en cada tick
 * reciba dónde está cada jugador. Al cerrarlo, se desmarca.
 */
class MapHandlers final {
    public:
	static void
	register_handlers(CommandHandler &handler,
			  application::player::PlayerManager &players,
			  const domain::world::World &world,
			  net::ClientsMonitor &monitor);

    private:
	using PointOfInterest = Protocol::Server::Message::DTO::PointOfInterest;

	static void handle_map_open(const application::ClientRequest &request,
				    application::player::PlayerManager &players,
				    const domain::world::World &world,
				    net::ClientsMonitor &monitor);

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
