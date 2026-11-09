#ifndef COMMON_MOVE_ITEM_MSG_H
#define COMMON_MOVE_ITEM_MSG_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

class MoveItem : public MessageBase {
    private:
	uint8_t from;
	uint8_t to;

    public:
	MoveItem(uint8_t from, uint8_t to);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<MoveItem> deserialize(Socket &skt);

	uint8_t get_from() const;

	uint8_t get_to() const;
};

} // namespace Protocol::Client::Message

#endif // COMMON_MOVE_ITEM_MSG_H
