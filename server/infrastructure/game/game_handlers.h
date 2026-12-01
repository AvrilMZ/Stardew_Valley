#ifndef STARDEW_VALLEY_GAME_HANDLERS_H
#define STARDEW_VALLEY_GAME_HANDLERS_H

#include "server/application/client_request.h"
#include "server/application/player/player_manager.h"
#include "server/core/types.h"
#include "server/domain/world/world.h"
#include "server/infrastructure/game/command_handler.h"
#include "server/infrastructure/game/command_handlers/container_handlers.h"
#include "server/infrastructure/game/command_handlers/interaction_handlers.h"
#include "server/infrastructure/game/game_services.h"
#include "server/infrastructure/network/clients_monitor.h"

namespace infrastructure::game
{

/**
 * @brief Registra los handlers de todos los mensajes de juego y despacha
 * cada solicitud al que corresponde.
 *
 * Al crearse, registra todos los handlers de la partida. Cada mensaje que
 * recibe el GameLoop se le pasa a esta clase para que lo resuelva.
 */
class GameHandlers {
    private:
	CommandHandler command_handler_;
	InteractionHandlers interaction_handlers_;
	ContainerHandlers container_handlers_;

    public:
	GameHandlers(GameServices &services, net::ClientsMonitor &monitor,
		     application::player::PlayerManager &players,
		     domain::world::World &world, const core::MatchId &match_id,
		     const domain::config::GameConfig &config);

	/**
	 * @brief Despacha una solicitud de un cliente a su handler.
	 */
	void handle(const application::ClientRequest &request);

	/**
	 * @brief Cancela las ofertas de comercio pendientes de un jugador.
	 */
	void cancel_offers_by(core::PlayerId player_id,
			      net::ClientsMonitor &monitor);

	GameHandlers(const GameHandlers &) = delete;
	GameHandlers &operator=(const GameHandlers &) = delete;
};

} // namespace infrastructure::game

#endif //STARDEW_VALLEY_GAME_HANDLERS_H
