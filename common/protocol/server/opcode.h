#ifndef COMMON_SERVER_OPCODE_H
#define COMMON_SERVER_OPCODE_H

#include <cstdint>

namespace Protocol::Server::Message
{

enum class Opcode : uint8_t {
	WELCOME = 0x00,
	WORLD_SNAPSHOT = 0x01,
	PLAYER_INVENTORY = 0x02,
	SOUND_EVENT = 0x03,
	CHAT = 0x04,
	// ...
};

}

#endif // COMMON_SERVER_OPCODE_H
