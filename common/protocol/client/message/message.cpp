#include <cstdint>
#include <vector>

#include "message.h"
#include "common/protocol/client/opcode.h"

namespace Protocol::Client::Message
{

IMessage::IMessage(Opcode opcode)
	: opcode(opcode)
{
}

Opcode IMessage::get_opcode() const
{
	return opcode;
}

std::vector<uint8_t> IMessage::serialize() const
{
	std::vector<uint8_t> buffer;
	buffer.push_back(static_cast<uint8_t>(opcode));
	return buffer;
}

}
