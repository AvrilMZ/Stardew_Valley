#ifndef LOBBY_HANDLER_H
#define LOBBY_HANDLER_H

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>

#include "common/customization/character.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/message.h"
#include "common/protocol/server/message/dto/match_summary_dto.h"
#include "common/protocol/server/message/dto/world_summary_dto.h"
#include "server/infrastructure/game/match_handle.h"
#include "server/infrastructure/game/matches_monitor.h"
#include "server/infrastructure/lobby/users_monitor.h"
#include "server/infrastructure/network/client_handler/player_handle.h"

namespace infrastructure::lobby
{

class LobbyHandler {
    private:
	using MatchHandle = infrastructure::game::MatchHandle;
	using MatchSummary = Protocol::Server::Message::DTO::MatchSummary;
	using WorldSummary = Protocol::Server::Message::DTO::WorldSummary;
	using ClientMsg = Protocol::Client::Message::MessageBase;
	using Opcode = Protocol::Client::Message::Opcode;

	infrastructure::game::MatchesMonitor &matches;
	UsersMonitor &users;
	std::optional<std::string> username_;
	const infrastructure::net::PlayerHandle player;

	using Handler = std::function<MatchHandle(const ClientMsg &)>;
	std::unordered_map<Opcode, Handler> handlers;

	MatchHandle handle_login(const ClientMsg &msg);
	MatchHandle handle_create(const ClientMsg &msg);
	MatchHandle handle_join(const ClientMsg &msg);
	MatchHandle handle_list_matches();
	MatchHandle handle_list_worlds();
	MatchHandle handle_resume(const ClientMsg &msg);

	/**
	 * @brief Registra al usuario con el username ingresado en el monitor
	 * de usuarios. Puseha a la queue del cliente un mensaje LoginResult
	 * indicando el resultado de la acción:
	 * - LoginStatus::OK si fue posible.
	 * - LoginStatus::ALREADY_CONNECTED si el usuario ya está conectado.
	 * - LoginStatus::INVALID_USERNAME si el string es vacío o excede el
	 *   largo permitido (10 caracteres).
	 */
	void login(const std::string &username);

	/**
	 * @brief Crea una partida con el nombre y mundo recibidos y une al
	 * cliente. Pushea a la queue del cliente un mensaje JoinMatchResult
	 * indicando el resultado de la acción:
	 * - JoinMatchStatus::OK si fue posible.
	 * - JoinMatchStatus::WORLD_NOT_FOUND si el mundo no existe.
	 * 
	 * @return Devuelve los recursos necesarios para comunicarse con la
     * partida creada. Si la acción no pudo efectuarse, los recursos se
	 * devuelven en nullptr.
	 */
	MatchHandle create(const std::string &match_name,
			   const std::string &world_name,
			   const Customization::Character &character);

	/**
	 * @brief Une al cliente a la partida con el código ingresado.
	 * Pushea a la queue del cliente un mensaje JoinMatchResult indicando
	 * el resultado de la acción:
	 * - JoinMatchStatus::OK si fue posible.
	 * - JoinMatchStatus::MATCH_NOT_FOUND si el código era inválido.
	 * - JoinMatchStatus::MATCH_FULL si la partida ya estaba completa.
	 * - JoinMatchStatus::PLAYER_NAME_TAKEN si ya existo otro jugador
	 *   dentro de la partida con el mismo nombre de personaje ingresado.
	 * - JoinMatchStatus::ALREADY_MEMBER si ya es miembro de la partida.
	 * 
	 * @return Devuelve los recursos necesarios para comunicarse con
     * la partida a la que se unió. Si la acción no pudo efectuarse, los
	 * recursos se devuelven en nullptr.
	 */
	MatchHandle join(core::MatchId match_id,
			 const Customization::Character &character);

	/**
	 * @brief Envía al cliente un mensaje ListMatches con un resumen de
	 * las partidas de las que el usuario es miembro.
	 * - ID / Código de invitación
	 * - Nombre
	 * - Modo: Single player / Multiplayer
	 * - Customización del personaje de quien realiza el pedido (nombre
	 * y apariencia del jugador).
	 * 
	 * El ID no se utiliza para mostrar en el listado, sino para obtener
	 * internamente el ID al elegir la partida y querer retomar.
	 */
	void list_matches();

	/**
	 * @brief Envía al cliente un mensaje ListWorlds con un resumen de
	 * los mundos disponibles para elegir al crear una partida.
	 * - Nombre del mundo
	 * - Cantidad máxima de jugadores admitidos, según el campo
	 *   `max_players` declarado en el archivo del mundo.
	 */
	void list_worlds();

	/**
	 * @brief  Une al cliente a la partida seleccionada para retomar.
	 * Pushea a la queue del cliente un mensaje JoinMatchResult indicando
	 * el resultado de la acción:
	 * - JoinMatchStatus::OK si fue posible.
	 * - JoinMatchStatus::MATCH_NOT_FOUND si no existe una partida con el
	 *   ID recibido.
	 * - JoinMatchStatus::NOT_MEMBER si no pertenece a la partida.
	 * 
	 * @return Devuelve los recursos necesarios para comunicarse con
     * la partida a la que se unió. Si la acción no pudo efectuarse, los
	 * recursos se devuelven en nullptr.
	 */
	MatchHandle resume(core::MatchId match_id);

    public:
	LobbyHandler(infrastructure::game::MatchesMonitor &matches_monitor,
		     UsersMonitor &users_monitor,
		     const infrastructure::net::PlayerHandle &player_handle);

	/**
	 * @brief Maneja la respuesta a un pedido del cliente dentro del lobby.
	 * Efectúa la acción requerida a partir del opcode recibido.
	 * 
	 * @return Devuelve los recursos necesarios para comunicarse con
     * la partida a la que se unió. Si la acción no pudo efectuarse, los
	 * recursos se devuelven en nullptr.
	 */
	MatchHandle handle_message(const ClientMsg &msg);

	/**
	 * @brief Registra la desconexión del jugador en el monitor de usuarios.
	 */
	void register_user_disconnection();
};

} // namespace infrastructure::lobby

#endif // LOBBY_HANDLER_H
