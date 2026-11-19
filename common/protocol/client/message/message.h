#ifndef COMMON_CLIENT_MSG_BASE_H
#define COMMON_CLIENT_MSG_BASE_H

#include <cstdint>
#include <vector>

#include "common/protocol/client/opcode.h"
#include "common/socket.h"

namespace Protocol::Client::Message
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

} // namespace Protocol::Client::Message

#endif // COMMON_CLIENT_MSG_BASE_H
