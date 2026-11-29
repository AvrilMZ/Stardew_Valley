#include "msg_map_layout.h"

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message
{

MapLayout::MapLayout(uint32_t width, uint32_t height,
		     std::vector<DTO::MapTile> tiles,
		     std::vector<DTO::MapTile> overlays,
		     std::vector<DTO::MapElementTile> elements)
	: MessageBase(Opcode::MAP)
	, width(width)
	, height(height)
	, tiles(std::move(tiles))
	, overlays(std::move(overlays))
	, elements(std::move(elements))
{
}

std::vector<uint8_t> MapLayout::serialize() const
{
	uint32_t tiles_sz = static_cast<uint32_t>(tiles.size());
	uint32_t overlays_sz = static_cast<uint32_t>(overlays.size());
	uint32_t elements_sz = static_cast<uint32_t>(elements.size());

	std::vector<uint8_t> buffer = MessageBase::serialize();
	// Map size
	Protocol::Helpers::add_uint32_to_buffer(buffer, width);
	Protocol::Helpers::add_uint32_to_buffer(buffer, height);
	// Tiles
	Protocol::Helpers::add_uint32_to_buffer(buffer, tiles_sz);
	for (const auto &tile : tiles) {
		tile.serialize(buffer);
	}
	// Overlays
	Protocol::Helpers::add_uint32_to_buffer(buffer, overlays_sz);
	for (const auto &overlay : overlays) {
		overlay.serialize(buffer);
	}
	// Elements
	Protocol::Helpers::add_uint32_to_buffer(buffer, elements_sz);
	for (const auto &element : elements) {
		element.serialize(buffer);
	}
	return buffer;
}

std::unique_ptr<MapLayout> MapLayout::deserialize(Socket &skt)
{
	// Map size
	uint32_t width = Protocol::Helpers::recv_uint32(skt);
	uint32_t height = Protocol::Helpers::recv_uint32(skt);
	// Tiles
	uint32_t tiles_sz = Protocol::Helpers::recv_uint32(skt);
	std::vector<DTO::MapTile> tiles;
	for (uint32_t i = 0; i < tiles_sz; i++) {
		tiles.push_back(DTO::MapTile::deserialize(skt));
	}
	// Overlays
	uint32_t overlays_sz = Protocol::Helpers::recv_uint32(skt);
	std::vector<DTO::MapTile> overlays;
	for (uint32_t i = 0; i < overlays_sz; i++) {
		overlays.push_back(DTO::MapTile::deserialize(skt));
	}
	// Elements
	uint32_t elements_sz = Protocol::Helpers::recv_uint32(skt);
	std::vector<DTO::MapElementTile> elements;
	for (uint32_t i = 0; i < elements_sz; i++) {
		elements.push_back(DTO::MapElementTile::deserialize(skt));
	}
	return std::make_unique<MapLayout>(width, height, tiles, overlays,
					   elements);
}

uint32_t MapLayout::get_width() const
{
	return width;
}

uint32_t MapLayout::get_height() const
{
	return height;
}

const std::vector<DTO::MapTile> &MapLayout::get_tiles() const
{
	return tiles;
}

const std::vector<DTO::MapTile> &MapLayout::get_overlays() const
{
	return overlays;
}

const std::vector<DTO::MapElementTile> &MapLayout::get_elements() const
{
	return elements;
}

} // namespace Protocol::Server::Message
