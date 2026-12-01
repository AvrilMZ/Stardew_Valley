#ifndef MSG_CONTAINER_OPEN_H
#define MSG_CONTAINER_OPEN_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/socket.h"
#include "common/math/coordinate.h"
#include "common/protocol/server/message/message.h"
#include "common/protocol/server/message/dto/item_slot_dto.h"

namespace Protocol::Server::Message
{

class ContainerOpen : public MessageBase {
    private:
	math::Coordinate tile;
	std::vector<DTO::ItemSlot> inventory;

    public:
	ContainerOpen(const math::Coordinate &tile,
		      const std::vector<DTO::ItemSlot> &inventory);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<ContainerOpen> deserialize(Socket &skt);

	const math::Coordinate &get_tile() const;
	const std::vector<DTO::ItemSlot> &get_inventory() const;
};

} // namespace Protocol::Server::Message

#endif // MSG_CONTAINER_OPEN_H
