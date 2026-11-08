#ifndef COMMON_SELECT_SLOT_MSG_H
#define COMMON_SELECT_SLOT_MSG_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

class SelectSlot : public MessageBase {
    private:
	uint8_t slot_id;

    public:
	explicit SelectSlot(uint8_t slot_id);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<SelectSlot> deserialize(Socket &skt);

	uint8_t get_slot() const;
};

} // namespace Protocol::Client::Message

#endif // COMMON_SELECT_SLOT_MSG_H
