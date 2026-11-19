#ifndef COMMON_TILE_ACTION_MSG_H
#define COMMON_TILE_ACTION_MSG_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/math/coordinate.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

class TileAction : public MessageBase {
    private:
	math::Coordinate selected_coord;

    public:
	TileAction(Opcode opcode, const math::Coordinate &selected_coord);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<TileAction> deserialize(Socket &skt,
						       Opcode opcode);

	const math::Coordinate &get_coordinate() const;
};

} // namespace Protocol::Client::Message

#endif // COMMON_TILE_ACTION_MSG_H
