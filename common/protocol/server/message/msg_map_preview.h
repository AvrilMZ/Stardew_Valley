#ifndef MSG_MAP_PREVIEW_H
#define MSG_MAP_PREVIEW_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/socket.h"
#include "common/protocol/server/message/message.h"
#include "common/protocol/server/message/dto/map_tile_dto.h"
#include "common/protocol/server/message/dto/map_element_tile.h"

namespace Protocol::Server::Message
{

/**
 * @brief El layout de un mapa para dibujarlo en miniatura en el mapa
 * general.
 */
class MapPreview : public MessageBase {
    private:
	const uint16_t map_id;
	const uint32_t width;
	const uint32_t height;
	const std::vector<DTO::MapTile> tiles;
	const std::vector<DTO::MapTile> overlays;
	const std::vector<DTO::MapElementTile> elements;

    public:
	// Por valor para poder mover los vectores al construir la vista previa.
	MapPreview(uint16_t map_id, uint32_t width, uint32_t height,
		   std::vector<DTO::MapTile> tiles,
		   std::vector<DTO::MapTile> overlays,
		   std::vector<DTO::MapElementTile> elements);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<MapPreview> deserialize(Socket &skt);

	uint16_t get_map_id() const;

	uint32_t get_width() const;

	uint32_t get_height() const;

	const std::vector<DTO::MapTile> &get_tiles() const;

	const std::vector<DTO::MapTile> &get_overlays() const;

	const std::vector<DTO::MapElementTile> &get_elements() const;
};

} // namespace Protocol::Server::Message

#endif // MSG_MAP_PREVIEW_H
