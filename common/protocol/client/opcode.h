#ifndef COMMON_CLIENT_OPCODE_H
#define COMMON_CLIENT_OPCODE_H

#include <cstdint>

namespace Protocol::Client::Message
{

enum class Opcode : uint8_t {
	// Lobby
	CREATE_MATCH = 0x00,
	JOIN_MATCH = 0x01,
	LIST_MATCHES = 0x02,
	// Game
	DAY_OK = 0x03,
	MOVE = 0x04,
	STOP_MOVE = 0x05,
	CHAT_PRIVATE = 0x06,
	CHAT_PUBLIC = 0x07,
	INTERACT = 0x08,
	SELECT_SLOT = 0x09,
	MOVE_ITEM = 0x0A,
	USE_ITEM = 0x0B,
	MULTIPLAYER_CODE = 0x0C,
	// ...
};

} // namespace Protocol::Client::Message

#endif // COMMON_CLIENT_OPCODE_H
