#ifndef COMMON_SERVER_OPCODE_H
#define COMMON_SERVER_OPCODE_H

#include <cstdint>

namespace Protocol::Server::Message
{

enum class Opcode : uint8_t {
	// Lobby
	JOIN_MATCH_RESULT = 0x00,
	LIST_MATCHES = 0x01,
	// Game
	WELCOME = 0x02,
	MAP = 0x03,
	WORLD_SNAPSHOT = 0x04,
	PLAYER_INVENTORY = 0x05,
	PLAYER_STATS = 0x06,
	MULTIPLAYER_CODE = 0x07,
	CHAT = 0x08,
	// ...
};

} // namespace Protocol::Server::Message

#endif // COMMON_SERVER_OPCODE_H
