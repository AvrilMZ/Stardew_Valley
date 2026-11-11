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
	// Game
	DAY_OK = 0x04,
	MOVE = 0x05,
	STOP_MOVE = 0x06,
	CHAT_PRIVATE = 0x07,
	CHAT_PUBLIC = 0x08,
	INTERACT = 0x09,
	SELECT_SLOT = 0x0A,
	MOVE_ITEM = 0x0B,
	USE_ITEM = 0x0C,
	MULTIPLAYER_CODE = 0x0D,
	BUY = 0x0E,
	SELL = 0x0F,
	STOCK = 0x10,
	// ...
};

} // namespace Protocol::Client::Message

#endif // COMMON_CLIENT_OPCODE_H
