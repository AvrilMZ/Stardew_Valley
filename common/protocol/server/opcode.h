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
	WORLD_SNAPSHOT = 0x03,
	PLAYER_INVENTORY = 0x04,
	PLAYER_STATS = 0x05,
	SOUND_EVENT = 0x06,
	CHAT = 0x07,
	MULTIPLAYER_CODE = 0x08,
	// ...
};

} // namespace Protocol::Server::Message

#endif // COMMON_SERVER_OPCODE_H
