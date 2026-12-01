#include "map_handlers.h"

#include <memory>
#include <utility>
#include <vector>

#include "common/map/map_type.h"
#include "common/map/point_of_interest_kind.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/server/message/dto/map_info_dto.h"
#include "common/protocol/server/message/msg_map_preview.h"
#include "server/domain/player/player.h"

namespace infrastructure::game
{

void MapHandlers::register_handlers(
	CommandHandler &handler, application::player::PlayerManager &players,
	const domain::world::World &world, net::ClientsMonitor &monitor,
	const application::dungeon::DungeonChestService &dungeon_chests)
{
	handler.register_handler(
		Protocol::Client::Message::Opcode::MAP_OPEN,
		[&players, &world, &monitor,
		 layouts = MapLayoutBuilder(dungeon_chests)](
			const application::ClientRequest &request) {
			handle_map_open(request, players, world, monitor,
					layouts);
		});
	handler.register_handler(
		Protocol::Client::Message::Opcode::MAP_CLOSE,
		[&players](const application::ClientRequest &request) {
			handle_map_close(request, players);
		});
}

void MapHandlers::handle_map_open(const application::ClientRequest &request,
				  application::player::PlayerManager &players,
				  const domain::world::World &world,
				  net::ClientsMonitor &monitor,
				  const MapLayoutBuilder &layouts)
{
	domain::player::Player *player = players.find(request.player_id);
	if (!player) {
		return;
	}
	player->set_map_open(true);
	monitor.send_to(request.player_id, overview_message(world));
	send_previews(request.player_id, world, monitor, layouts);
}

void MapHandlers::handle_map_close(const application::ClientRequest &request,
				   application::player::PlayerManager &players)
{
	domain::player::Player *player = players.find(request.player_id);
	if (!player) {
		return;
	}
	player->set_map_open(false);
}

std::shared_ptr<Protocol::Server::Message::WorldOverview>
MapHandlers::overview_message(const domain::world::World &world)
{
	using Protocol::Server::Message::DTO::MapInfo;

	std::vector<MapInfo> maps;
	std::vector<PointOfInterest> points;
	for (const domain::world::Map *map : world.all_maps()) {
		maps.push_back(
			MapInfo{ map->get_id().value(), map->get_type(),
				 static_cast<uint8_t>(map->get_cavern_level()),
				 static_cast<uint16_t>(map->get_width()),
				 static_cast<uint16_t>(map->get_height()) });
		std::vector<PointOfInterest> map_points =
			points_of(world, *map);
		points.insert(points.end(), map_points.begin(),
			      map_points.end());
	}
	return std::make_shared<Protocol::Server::Message::WorldOverview>(
		std::move(maps), std::move(points));
}

bool MapHandlers::is_previewed(const domain::world::Map &map)
{
	return map.get_type() == MapType::Farm ||
	       map.get_type() == MapType::Town;
}

void MapHandlers::send_previews(core::PlayerId player_id,
				const domain::world::World &world,
				net::ClientsMonitor &monitor,
				const MapLayoutBuilder &layouts)
{
	for (const domain::world::Map *map : world.all_maps()) {
		if (!is_previewed(*map)) {
			continue;
		}
		std::shared_ptr<MapLayoutBuilder::MapLayout> layout =
			layouts.layout_of(*map);
		monitor.send_to(
			player_id,
			std::make_shared<Protocol::Server::Message::MapPreview>(
				map->get_id().value(), layout->get_width(),
				layout->get_height(), layout->get_tiles(),
				layout->get_overlays(),
				layout->get_elements()));
	}
}

std::vector<MapHandlers::PointOfInterest>
MapHandlers::points_of(const domain::world::World &world,
		       const domain::world::Map &map)
{
	using domain::world::MapElement;
	using domain::world::MapElementType;

	std::vector<PointOfInterest> points;
	const uint16_t map_id = map.get_id().value();
	for (const MapElement &element : map.get_elements()) {
		if (element.type == MapElementType::Cabin) {
			points.push_back(PointOfInterest{
				PointOfInterestKind::Cabin, map_id,
				element.center(), "" });
		} else if (element.type == MapElementType::CommunityCenter) {
			points.push_back(PointOfInterest{
				PointOfInterestKind::CommunityCenter, map_id,
				element.center(), "" });
		} else if (element.type == MapElementType::Npc) {
			points.push_back(
				PointOfInterest{ PointOfInterestKind::Merchant,
						 map_id, element.center(),
						 element.npc_id.value_or("") });
		} else if (is_dungeon_entrance(world, map, element)) {
			points.push_back(PointOfInterest{
				PointOfInterestKind::DungeonEntrance, map_id,
				element.center(), "" });
		}
	}
	return points;
}

bool MapHandlers::is_dungeon_entrance(const domain::world::World &world,
				      const domain::world::Map &map,
				      const domain::world::MapElement &element)
{
	if (element.type != domain::world::MapElementType::Portal) {
		return false;
	}
	// Es un portal sin destino.
	if (!element.target.has_value()) {
		return false;
	}
	// Si el mapa actual es de tipo caverna, no es la entrada a ella.
	if (map.get_type() == MapType::Cavern) {
		return false;
	}
	const domain::world::Map *target =
		world.find_map(element.target->map_id);
	if (!target) {
		return false;
	}
	return target->get_type() == MapType::Cavern;
}

} // namespace infrastructure::game
