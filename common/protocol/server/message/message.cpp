#include <cstdint>
#include <vector>

#include "message.h"
#include "common/protocol/server/opcode.h"

namespace Protocol::Server::Message
{

MessageBase::MessageBase(Opcode opcode)
	: opcode(opcode)
{
}

Opcode MessageBase::get_opcode() const
{
	return opcode;
}

std::vector<uint8_t> MessageBase::serialize() const
{
	std::vector<uint8_t> buffer;
	buffer.push_back(static_cast<uint8_t>(opcode));
	return buffer;
}

}
