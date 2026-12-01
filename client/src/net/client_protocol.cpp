#include <cstdint>
#include <memory>
#include <stdexcept>
#include <unordered_map>
#include <vector>

#include "client_protocol.h"
#include "common/socket.h"
#include "common/protocol/protocol_helpers.h"
#include "common/protocol/client/message/message.h"
#include "common/protocol/server/opcode.h"
#include "common/protocol/server/message/message.h"
#include "common/protocol/server/message/msg_characters.h"
#include "common/protocol/server/message/msg_chat_update.h"
#include "common/protocol/server/message/msg_community_status_update.h"
#include "common/protocol/server/message/msg_community_status_open.h"
#include "common/protocol/server/message/msg_container_open.h"
#include "common/protocol/server/message/msg_container_close.h"
#include "common/protocol/server/message/msg_dungeon_chests.h"
#include "common/protocol/server/message/msg_game_completed.h"
#include "common/protocol/server/message/msg_gift_cancelled.h"
#include "common/protocol/server/message/msg_gift_offer.h"
#include "common/protocol/server/message/msg_map_layout.h"
#include "common/protocol/server/message/msg_map_preview.h"
#include "common/protocol/server/message/msg_multiplayer_code.h"
#include "common/protocol/server/message/msg_player_action.h"
#include "common/protocol/server/message/msg_player_inventory.h"
#include "common/protocol/server/message/msg_player_locations.h"
#include "common/protocol/server/message/msg_player_stats.h"
#include "common/protocol/server/message/msg_sleep_confirm.h"
#include "common/protocol/server/message/msg_welcome.h"
#include "common/protocol/server/message/msg_world_snapshot.h"
#include "common/protocol/server/message/msg_world_overview.h"
#include "common/protocol/server/message/lobby/msg_join_match_result.h"
#include "common/protocol/server/message/lobby/msg_list_matches.h"
#include "common/protocol/server/message/lobby/msg_list_worlds.h"
#include "common/protocol/server/message/lobby/msg_login_result.h"

using Protocol::Server::Message::Welcome;
using Protocol::Server::Message::GameCompleted;
using Protocol::Server::Message::WorldSnapshot;
using Protocol::Server::Message::GiftOffer;
using Protocol::Server::Message::GiftCancelled;
using Protocol::Server::Message::MapLayout;
using Protocol::Server::Message::MultiplayerCode;
using Protocol::Server::Message::PlayerAction;
using Protocol::Server::Message::PlayerInventory;
using Protocol::Server::Message::PlayerStats;
using Protocol::Server::Message::WorldOverview;
using Protocol::Server::Message::MapPreview;
using Protocol::Server::Message::PlayerLocations;
using Protocol::Server::Message::ChatUpdate;
using Protocol::Server::Message::Characters;
using Protocol::Server::Message::CommunityStatusUpdate;
using Protocol::Server::Message::CommunityStatusOpen;
using Protocol::Server::Message::ContainerClose;
using Protocol::Server::Message::ContainerOpen;
using Protocol::Server::Message::DungeonChests;
using Protocol::Server::Message::SleepConfirm;
using Protocol::Server::Message::Lobby::JoinMatchResult;
using Protocol::Server::Message::Lobby::ListMatches;
using Protocol::Server::Message::Lobby::ListWorlds;
using Protocol::Server::Message::Lobby::LoginResult;

ClientProtocol::ClientProtocol(Socket &skt)
	: socket(skt)
	, deserializers({
		  // Lobby
		  { ServOpcode::LOGIN_RESULT, LoginResult::deserialize },
		  { ServOpcode::LIST_WORLDS, ListWorlds::deserialize },
		  { ServOpcode::JOIN_MATCH_RESULT,
		    JoinMatchResult::deserialize },
		  { ServOpcode::LIST_MATCHES, ListMatches::deserialize },
		  // Game
		  { ServOpcode::WELCOME, Welcome::deserialize },
		  { ServOpcode::GAME_COMPLETED, GameCompleted::deserialize },
		  { ServOpcode::MAP, MapLayout::deserialize },
		  { ServOpcode::WORLD_SNAPSHOT, WorldSnapshot::deserialize },
		  { ServOpcode::PLAYER_ACTION, PlayerAction::deserialize },
		  { ServOpcode::PLAYER_INVENTORY,
		    PlayerInventory::deserialize },
		  { ServOpcode::PLAYER_STATS, PlayerStats::deserialize },
		  { ServOpcode::CHAT, ChatUpdate::deserialize },
		  { ServOpcode::MULTIPLAYER_CODE,
		    MultiplayerCode::deserialize },
		  { ServOpcode::CHARACTERS, Characters::deserialize },
		  { ServOpcode::COMMUNITY_STATUS_UPDATE,
		    CommunityStatusUpdate::deserialize },
		  { ServOpcode::COMMUNITY_STATUS_OPEN,
		    CommunityStatusOpen::deserialize },
		  { ServOpcode::DUNGEON_CHESTS, DungeonChests::deserialize },
		  { ServOpcode::GIFT_OFFER, GiftOffer::deserialize },
		  { ServOpcode::GIFT_CANCELLED, GiftCancelled::deserialize },
		  { ServOpcode::CONTAINER_OPEN, ContainerOpen::deserialize },
		  { ServOpcode::CONTAINER_CLOSE, ContainerClose::deserialize },
		  { ServOpcode::WORLD_OVERVIEW, WorldOverview::deserialize },
		  { ServOpcode::MAP_PREVIEW, MapPreview::deserialize },
		  { ServOpcode::PLAYER_LOCATIONS,
		    PlayerLocations::deserialize },
		  { ServOpcode::SLEEP_CONFIRM, SleepConfirm::deserialize },
		  // ...
	  })
{
}

void ClientProtocol::send_message(const ClientMsg &msg)
{
	std::vector<uint8_t> serialized_msg = msg.serialize();
	Protocol::Helpers::send_buffer(socket, serialized_msg);
}

std::unique_ptr<ClientProtocol::ServerMsg> ClientProtocol::recv_message()
{
	ServOpcode opcode =
		static_cast<ServOpcode>(Protocol::Helpers::recv_uint8(socket));
	auto it = deserializers.find(opcode);
	if (it == deserializers.end()) {
		throw std::runtime_error(
			"Client does not identify Server message opcode");
	}
	auto message = it->second(socket);
	return message;
}
