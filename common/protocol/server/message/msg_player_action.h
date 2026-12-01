#ifndef MSG_PLAYER_ACTION_H
#define MSG_PLAYER_ACTION_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/socket.h"
#include "common/protocol/server/message/message.h"

namespace Protocol::Server::Message
{

/**
 * @brief Avisa que un jugador usó una herramienta, para que los demás
 * jugadores del mapa vean la animación.
 */
class PlayerAction : public MessageBase {
    private:
	const uint16_t player_id;
	const std::string item_id;

    public:
	PlayerAction(uint16_t player_id, const std::string &item_id);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<PlayerAction> deserialize(Socket &skt);

	uint16_t get_player_id() const;

	const std::string &get_item_id() const;
};

} // namespace Protocol::Server::Message

#endif // MSG_PLAYER_ACTION_H
