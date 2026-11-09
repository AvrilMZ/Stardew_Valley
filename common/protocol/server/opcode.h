#ifndef COMMON_SERVER_OPCODE_H
#define COMMON_SERVER_OPCODE_H

#include <cstdint>

namespace Protocol::Server::Message
{

enum class Opcode : uint8_t {
	// Lobby
	LOGIN_RESULT = 0x00,
	JOIN_MATCH_RESULT = 0x01,
	LIST_MATCHES = 0x02,
	// Game
	WELCOME = 0x03,
	WORLD_SNAPSHOT = 0x04,
	PLAYER_INVENTORY = 0x05,
	PLAYER_STATS = 0x06,
	SOUND_EVENT = 0x07,
	CHAT = 0x08,
	MULTIPLAYER_CODE = 0x09,
	// ...
};

} // namespace Protocol::Server::Message

#endif // COMMON_SERVER_OPCODE_H
