#ifndef COMMON_MOVE_MSG_H
#define COMMON_MOVE_MSG_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/direction.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

class Move : public MessageBase {
    private:
	common::Direction direction;

    public:
	explicit Move(common::Direction direction);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<Move> deserialize(Socket &skt);

	common::Direction get_direction() const;
};

} // namespace Protocol::Client::Message

#endif // COMMON_MOVE_MSG_H
