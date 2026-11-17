#ifndef COMMON_CLIENT_OPCODE_H
#define COMMON_CLIENT_OPCODE_H

#include <cstdint>

namespace Protocol::Client::Message
{

enum class Opcode : uint8_t {
	// Lobby
	LOGIN = 0x00,
	CREATE_MATCH = 0x01,
	JOIN_MATCH = 0x02,
	LIST_MATCHES = 0x03,
	RESUME_MATCH = 0x04,
	// Game
	DAY_OK = 0x05,
	MOVE = 0x06,
	STOP_MOVE = 0x07,
	CHAT_PRIVATE = 0x08,
	CHAT_PUBLIC = 0x09,
	INTERACT = 0x0A,
	SELECT_SLOT = 0x0B,
	MOVE_ITEM = 0x0C,
	USE_ITEM = 0x0D,
	MULTIPLAYER_CODE = 0x0E,
	BUY = 0x0F,
	SELL = 0x10,
	STOCK = 0x11,
	// ...
};

} // namespace Protocol::Client::Message

#endif // COMMON_CLIENT_OPCODE_H
