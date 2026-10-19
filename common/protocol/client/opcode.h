#ifndef COMMON_CLIENT_OPCODE_H
#define COMMON_CLIENT_OPCODE_H

#include <cstdint>

namespace Protocol::Client::Message
{

enum class Opcode : uint8_t {
	DAY_OK = 0x01,
	MOVE = 0x02,
	STOP_MOVE = 0x03,
	CHAT_PRIVATE = 0x04,
	CHAT_PUBLIC = 0x05,
	INTERACT = 0x06,
	// ...
};

} // namespace Protocol::Client::Message

#endif // COMMON_CLIENT_OPCODE_H
