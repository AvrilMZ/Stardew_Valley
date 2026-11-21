#ifndef CLIENT_LOBBY_HANDLER_H
#define CLIENT_LOBBY_HANDLER_H

#include <memory>
#include <string>
#include <vector>

#include "client/src/net/client_protocol.h"
#include "common/customization/character.h"
#include "common/protocol/server/message/dto/match_summary_dto.h"
#include "common/protocol/server/message/dto/world_summary_dto.h"
#include "common/protocol/server/message/lobby/join_match_status.h"
#include "common/protocol/server/message/lobby/login_status.h"

/*
 * Pedidos del lobby al server. Cada método manda un mensaje, espera la
 * respuesta correspondiente y devuelve el resultado a la ventana.
 * La ventana no conoce el protocolo: solo llama a estos métodos.
 */
class LobbyHandler {
    public:
	using LoginStatus = Protocol::Server::Message::Lobby::LoginStatus;
	using JoinMatchStatus =
		Protocol::Server::Message::Lobby::JoinMatchStatus;
	using MatchSummary = Protocol::Server::Message::DTO::MatchSummary;
	using WorldSummary = Protocol::Server::Message::DTO::WorldSummary;

    private:
	using ServerMsg = ClientProtocol::ServerMsg;
	using Opcode = Protocol::Server::Message::Opcode;

	ClientProtocol &protocol;

	/**
    * Recibe la respuesta del server y verifica que sea la esperada.
    * Otro opcode es un error del protocolo; se lanza excepción.
    */
	std::unique_ptr<ServerMsg> recv_expected(const Opcode expected);

    public:
	explicit LobbyHandler(ClientProtocol &protocol);

	LoginStatus login(const std::string &username);

	JoinMatchStatus create(const std::string &match_name,
			       const std::string &world_name,
			       const Customization::Character &character);

	JoinMatchStatus join(const std::string &code,
			     const Customization::Character &character);

	std::vector<MatchSummary> list_matches();

	std::vector<WorldSummary> list_worlds();

	JoinMatchStatus resume(const std::string &match_id);

	LobbyHandler(const LobbyHandler &) = delete;
	LobbyHandler &operator=(const LobbyHandler &) = delete;
};

#endif // CLIENT_LOBBY_HANDLER_H
