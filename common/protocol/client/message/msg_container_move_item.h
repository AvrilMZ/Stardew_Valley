#ifndef COMMON_CONTAINER_MOVE_ITEM_H
#define COMMON_CONTAINER_MOVE_ITEM_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/socket.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

/**
 * @brief Se envía al servidor para indicar un movimiento de ítem
 * realizado por el jugador, ya sea moviéndolo de su inventario al
 * cofre o viceversa. 
 */
class ContainerMoveItem : public MessageBase {
    public:
	enum class Side : uint8_t { INVENTORY, CONTAINER };

    private:
	Side from_side_;
	uint8_t from_slot_;
	Side to_side_;
	uint8_t to_slot_;
	uint8_t quantity_; // quantity = 0 si se mueve el slot completo

    public:
	ContainerMoveItem(Side from_side, uint8_t from_slot, Side to_side,
			  uint8_t to_slot, uint8_t quantity);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<ContainerMoveItem> deserialize(Socket &skt);

	Side from_side() const;

	Side to_side() const;

	uint8_t from_slot() const;

	uint8_t to_slot() const;

	uint8_t quantity() const;
};

} // namespace Protocol::Client::Message

#endif // COMMON_CONTAINER_MOVE_ITEM_H
