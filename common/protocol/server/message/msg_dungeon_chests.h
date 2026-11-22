#ifndef MSG_DUNGEON_CHESTS_H
#define MSG_DUNGEON_CHESTS_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/socket.h"
#include "common/protocol/server/message/message.h"
#include "common/protocol/server/message/dto/dungeon_chest_state_dto.h"

namespace Protocol::Server::Message
{

/**
 * @brief Cofres de la caverna en la que está el jugador. Se envía al entrar
 * a un mapa y cuando los cofres cambian (se abre uno o empieza un día nuevo).
 */
class DungeonChests : public MessageBase {
    private:
	std::vector<DTO::DungeonChestState> chests;

    public:
	explicit DungeonChests(
		const std::vector<DTO::DungeonChestState> &chests);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<DungeonChests> deserialize(Socket &skt);

	const std::vector<DTO::DungeonChestState> &get_chests() const;
};

} // namespace Protocol::Server::Message

#endif // MSG_DUNGEON_CHESTS_H
