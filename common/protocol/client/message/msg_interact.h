#ifndef COMMON_INTERACT_MSG_H
#define COMMON_INTERACT_MSG_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/math/coordinate.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

class Interact : public MessageBase {
    private:
	math::Coordinate selected_coord;

    public:
	explicit Interact(const math::Coordinate &selected_coord);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<Interact> deserialize(Socket &skt);

	const math::Coordinate &get_coordinate() const;
};

} // namespace Protocol::Client::Message

#endif // COMMON_INTERACT_MSG_H
