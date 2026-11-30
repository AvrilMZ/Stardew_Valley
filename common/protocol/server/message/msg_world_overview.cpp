#include "msg_world_overview.h"

#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "common/protocol/server/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message
{

WorldOverview::WorldOverview(std::vector<DTO::MapInfo> maps,
			     std::vector<DTO::PointOfInterest> points)
	: MessageBase(Opcode::WORLD_OVERVIEW)
	, maps(std::move(maps))
	, points(std::move(points))
{
}

std::vector<uint8_t> WorldOverview::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	uint32_t maps_sz = static_cast<uint32_t>(maps.size());
	Protocol::Helpers::add_uint32_to_buffer(buffer, maps_sz);
	for (const DTO::MapInfo &map : maps) {
		map.serialize(buffer);
	}
	uint32_t points_sz = static_cast<uint32_t>(points.size());
	Protocol::Helpers::add_uint32_to_buffer(buffer, points_sz);
	for (const DTO::PointOfInterest &point : points) {
		point.serialize(buffer);
	}
	return buffer;
}

std::unique_ptr<WorldOverview> WorldOverview::deserialize(Socket &skt)
{
	uint32_t maps_sz = Protocol::Helpers::recv_uint32(skt);
	std::vector<DTO::MapInfo> maps;
	for (uint32_t i = 0; i < maps_sz; i++) {
		maps.push_back(DTO::MapInfo::deserialize(skt));
	}
	uint32_t points_sz = Protocol::Helpers::recv_uint32(skt);
	std::vector<DTO::PointOfInterest> points;
	for (uint32_t i = 0; i < points_sz; i++) {
		points.push_back(DTO::PointOfInterest::deserialize(skt));
	}
	return std::make_unique<WorldOverview>(std::move(maps),
					       std::move(points));
}

const std::vector<DTO::MapInfo> &WorldOverview::get_maps() const
{
	return maps;
}

const std::vector<DTO::PointOfInterest> &WorldOverview::get_points() const
{
	return points;
}

} // namespace Protocol::Server::Message
