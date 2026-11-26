#ifndef COMMON_SERVER_OPCODE_H
#define COMMON_SERVER_OPCODE_H

#include <cstdint>

namespace Protocol::Server::Message
{

enum class Opcode : uint8_t {
	// Lobby
	LOGIN_RESULT = 0x00,
	LIST_WORLDS = 0x01,
	JOIN_MATCH_RESULT = 0x02,
	LIST_MATCHES = 0x03,
	// Game
	WELCOME = 0x10,
	GAME_COMPLETED = 0x11,
	MAP = 0x12,
	WORLD_SNAPSHOT = 0x13,
	PLAYER_INVENTORY = 0x14,
	PLAYER_STATS = 0x15,
	MULTIPLAYER_CODE = 0x16,
	CHAT = 0x17,
	CHARACTERS = 0x18,
	COMMUNITY_STATUS_UPDATE = 0x19,
	DUNGEON_CHESTS = 0x1A,
	GIFT_OFFER = 0x1B,
	GIFT_CANCELLED = 0X1C,
	// ...
};

} // namespace Protocol::Server::Message

#endif // COMMON_SERVER_OPCODE_H
