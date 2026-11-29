#ifndef COMMON_MAP_LAYOUT_H
#define COMMON_MAP_LAYOUT_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/socket.h"
#include "common/protocol/server/opcode.h"
#include "common/protocol/server/message/message.h"
#include "common/protocol/server/message/dto/map_tile_dto.h"
#include "common/protocol/server/message/dto/map_element_tile.h"

namespace Protocol::Server::Message
{

class MapLayout : public MessageBase {
    private:
	const uint32_t width;
	const uint32_t height;
	const std::vector<DTO::MapTile> tiles;
	const std::vector<DTO::MapTile> overlays;
	const std::vector<DTO::MapElementTile> elements;

    public:
	// Por valor para poder mover los vectores al construir el layout.
	MapLayout(uint32_t width, uint32_t height,
		  std::vector<DTO::MapTile> tiles,
		  std::vector<DTO::MapTile> overlays,
		  std::vector<DTO::MapElementTile> elements);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<MapLayout> deserialize(Socket &skt);

	uint32_t get_width() const;

	uint32_t get_height() const;

	const std::vector<DTO::MapTile> &get_tiles() const;

	const std::vector<DTO::MapTile> &get_overlays() const;

	const std::vector<DTO::MapElementTile> &get_elements() const;
};

} // namespace Protocol::Server::Message

#endif // COMMON_MAP_LAYOUT_H
