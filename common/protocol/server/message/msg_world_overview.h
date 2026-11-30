#ifndef MSG_WORLD_OVERVIEW_H
#define MSG_WORLD_OVERVIEW_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/socket.h"
#include "common/protocol/server/message/message.h"
#include "common/protocol/server/message/dto/map_info_dto.h"
#include "common/protocol/server/message/dto/map_point_dto.h"

namespace Protocol::Server::Message
{

/**
 * @brief Lo que no cambia del mapa general: todos los mapas del mundo y los
 * lugares a marcar en ellos. Se envía una vez cada vez que el jugador abre
 * el mapa.
 */
class WorldOverview : public MessageBase {
    private:
	const std::vector<DTO::MapInfo> maps;
	const std::vector<DTO::PointOfInterest> points;

    public:
	WorldOverview(std::vector<DTO::MapInfo> maps,
		      std::vector<DTO::PointOfInterest> points);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<WorldOverview> deserialize(Socket &skt);

	const std::vector<DTO::MapInfo> &get_maps() const;

	const std::vector<DTO::PointOfInterest> &get_points() const;
};

} // namespace Protocol::Server::Message

#endif // MSG_WORLD_OVERVIEW_H
