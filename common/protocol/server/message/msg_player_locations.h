#ifndef MSG_PLAYER_LOCATIONS_H
#define MSG_PLAYER_LOCATIONS_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/socket.h"
#include "common/protocol/server/message/message.h"
#include "common/protocol/server/message/dto/map_player_location_dto.h"

namespace Protocol::Server::Message
{

/**
 * @brief Dónde está cada jugador de la partida, sin importar el mapa. Se
 * envía en cada tick a los jugadores que tienen abierto el mapa general.
 *
 * A diferencia del snapshot, que sólo lleva a los jugadores del mapa en el
 * que se está, este mensaje lleva a todos.
 */
class PlayerLocations : public MessageBase {
    private:
	const std::vector<DTO::PlayerLocation> locations;

    public:
	explicit PlayerLocations(std::vector<DTO::PlayerLocation> locations);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<PlayerLocations> deserialize(Socket &skt);

	const std::vector<DTO::PlayerLocation> &get_locations() const;
};

} // namespace Protocol::Server::Message

#endif // MSG_PLAYER_LOCATIONS_H
