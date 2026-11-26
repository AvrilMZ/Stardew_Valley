#ifndef STARDEW_VALLEY_COMMUNITY_CENTER_HANDLERS_H
#define STARDEW_VALLEY_COMMUNITY_CENTER_HANDLERS_H

#include <memory>

#include "common/protocol/server/message/msg_community_status_update.h"
#include "server/application/player/player_manager.h"
#include "server/application/community/community_center_service.h"
#include "server/infrastructure/game/command_handler.h"
#include "server/infrastructure/network/clients_monitor.h"

namespace infrastructure::game
{
/**
 * @brief Handlers de las acciones del jugador sobre el centro comunitario:
 * donar ítems u oro y reclamar sets. Responden por chat.
 */
class CommunityCenterHandlers final {
    public:
	CommunityCenterHandlers() = default;

	static void register_handlers(
		CommandHandler &handler,
		infrastructure::net::ClientsMonitor &monitor,
		application::player::PlayerManager &players,
		application::community::CommunityCenterService &community);

	/**
	 * @brief Arma el mensaje con el estado de todos los sets del centro
	 * comunitario, para el pop-up del cliente.
	 */
	static std::shared_ptr<Protocol::Server::Message::CommunityStatusUpdate>
	status_message(const application::community::CommunityCenterService
			       &community);

	CommunityCenterHandlers(const CommunityCenterHandlers &) = delete;
	CommunityCenterHandlers &
	operator=(const CommunityCenterHandlers &) = delete;

    private:
	static void handle_donate_gold(
		const application::ClientRequest &request,
		infrastructure::net::ClientsMonitor &monitor,
		application::community::CommunityCenterService &community);

	static void handle_donate_item(
		const application::ClientRequest &request,
		infrastructure::net::ClientsMonitor &monitor,
		application::community::CommunityCenterService &community);

	static void handle_claim_set(
		const application::ClientRequest &request,
		infrastructure::net::ClientsMonitor &monitor,
		application::player::PlayerManager &players,
		application::community::CommunityCenterService &community);
};
} // namespace infrastructure::game

#endif // STARDEW_VALLEY_COMMUNITY_CENTER_HANDLERS_H
