#ifndef COMMON_MOVE_MSG_H
#define COMMON_MOVE_MSG_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/direction.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

class Move : public IMessage {
    private:
	Direction direction;

    public:
	explicit Move(Direction direction);

	[[nodiscard]] Direction get_direction() const noexcept;

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<Move> deserialize(Socket &skt);

	Direction get_direction() const;
};

} // namespace Protocol::Client::Message

#endif // COMMON_MOVE_MSG_H
