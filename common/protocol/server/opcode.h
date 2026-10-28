#ifndef COMMON_SERVER_OPCODE_H
#define COMMON_SERVER_OPCODE_H

#include <cstdint>

namespace Protocol::Server::Message
{

enum class Opcode : uint8_t {
	WORLD_SNAPSHOT = 0x01,
	SOUND_EVENT = 0x02,
	CHAT = 0x03,
	// ...
};

}

#endif // COMMON_SERVER_OPCODE_H
