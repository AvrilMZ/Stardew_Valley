#ifndef ITEM_SLOT_DTO_H
#define ITEM_SLOT_DTO_H

#include <cstdint>
#include <string>
#include <vector>

#include "common/socket.h"
#include "common/quality.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::DTO
{

struct ItemSlot {
	std::string name;
	uint16_t quantity;
	Quality quality;

	void serialize(std::vector<uint8_t> &buffer) const
	{
		Protocol::Helpers::add_string_with_sz_to_buffer(buffer, name);
		Protocol::Helpers::add_uint16_to_buffer(buffer, quantity);
		buffer.push_back(static_cast<uint8_t>(quality));
	}

	static ItemSlot deserialize(Socket &skt)
	{
		std::string name = Protocol::Helpers::recv_str_with_len(skt);
		uint16_t quantity = Protocol::Helpers::recv_uint16(skt);
		Quality quality = static_cast<Quality>(
			Protocol::Helpers::recv_uint8(skt));
		return ItemSlot{ name, quantity, quality };
	}

	bool operator==(const ItemSlot &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // ITEM_SLOT_DTO_H
