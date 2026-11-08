#ifndef COMMON_SERVER_MSG_BASE_H
#define COMMON_SERVER_MSG_BASE_H

#include <cstdint>
#include <vector>

#include "common/protocol/server/opcode.h"
#include "common/socket.h"

namespace Protocol::Server::Message
{

class MessageBase {
    private:
	const Opcode opcode;

    public:
	explicit MessageBase(Opcode opcode);

	Opcode get_opcode() const;

	virtual std::vector<uint8_t> serialize() const;

	virtual ~MessageBase() = default;
};

} // namespace Protocol::Server::Message

#endif // COMMON_SERVER_MSG_BASE_H
