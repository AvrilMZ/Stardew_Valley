#include "community_center_handlers.h"

#include <sstream>
#include <memory>
#include <string>
#include <unordered_map>

#include "common/quality.h"
#include "common/protocol/server/message/msg_chat_update.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/community/msg_claim_set.h"
#include "common/protocol/client/message/community/msg_donate_gold.h"
#include "common/protocol/client/message/community/msg_donate_item.h"

using Protocol::Server::Message::ChatUpdate;
using application::community::CommunityActionResult;
using application::community::CommunityActionStatus;

namespace
{

/**
 * @brief Texto que el centro comunitario le responde al jugador cuando
 * rechaza una donación o un reclamo. El caso Ok no está: el mensaje de éxito
 * lo arma cada handler con el resultado.
 */
const std::unordered_map<CommunityActionStatus, std::string>
	COMMUNITY_STATUS_TEXT = {
		{ CommunityActionStatus::UnknownPlayer, "Unknown player." },
		{ CommunityActionStatus::UnknownSet,
		  "That set doesn't exist." },
		{ CommunityActionStatus::UnknownRequirement,
		  "The Community Center doesn't need that." },
		{ CommunityActionStatus::WrongRequirementKind,
		  "That can't be donated there." },
		{ CommunityActionStatus::InvalidAmount,
		  "The amount must be greater than 0." },
		{ CommunityActionStatus::AlreadyClaimed,
		  "That set was already claimed." },
		{ CommunityActionStatus::RequirementComplete,
		  "That requirement is already complete." },
		{ CommunityActionStatus::NotEnoughItems,
		  "You don't have that item with that quality." },
		{ CommunityActionStatus::NotEnoughGold,
		  "You don't have any gold." },
		{ CommunityActionStatus::QualityTooLow,
		  "That quality is too low for the Community Center." },
		{ CommunityActionStatus::SetNotComplete,
		  "That set is not complete yet." },
	};

const std::string &action_status_text(const CommunityActionStatus status)
{
	const auto it = COMMUNITY_STATUS_TEXT.find(status);
	if (it != COMMUNITY_STATUS_TEXT.end()) {
		return it->second;
	} else {
		return COMMUNITY_STATUS_TEXT.at(
			CommunityActionStatus::UnknownRequirement);
	}
}

} // namespace

namespace infrastructure::game
{

void CommunityCenterHandlers::handle_donate_gold(
	const application::ClientRequest &request,
	infrastructure::net::ClientsMonitor &monitor,
	application::community::CommunityCenterService &community)
{
	using Protocol::Client::Message::DonateGold;

	const auto *donate =
		dynamic_cast<const DonateGold *>(request.msg.get());
	if (donate == nullptr) {
		return;
	}
	CommunityActionResult result =
		community.donate_gold(request.player_id, donate->get_amount());

	std::ostringstream text;
	if (result.status == CommunityActionStatus::Ok) {
		text << "You donated " << result.amount << " gold.";
		if (result.set_completed) {
			text << "\nA set is complete! Use /claim to get the reward.";
		}
	} else {
		text << action_status_text(result.status);
	}
	monitor.send_to(request.player_id,
			std::make_shared<ChatUpdate>("Community Center",
						     text.str()));
}

void CommunityCenterHandlers::handle_donate_item(
	const application::ClientRequest &request,
	infrastructure::net::ClientsMonitor &monitor,
	application::community::CommunityCenterService &community)
{
	using Protocol::Client::Message::DonateItem;

	const auto *donate =
		dynamic_cast<const DonateItem *>(request.msg.get());
	if (donate == nullptr) {
		return;
	}
	CommunityActionResult result = community.donate_item(
		request.player_id, core::ItemId{ donate->get_item_id() },
		donate->get_quantity(), donate->get_quality());

	std::ostringstream text;
	if (result.status == CommunityActionStatus::Ok) {
		text << "You donated " << result.amount << " "
		     << donate->get_item_id() << " with "
		     << QualityUtils::quality_name(donate->get_quality())
		     << " quality.";
		if (result.set_completed) {
			text << "\nA set is complete! Use /claim to get the reward.";
		}
	} else {
		text << action_status_text(result.status);
	}
	monitor.send_to(request.player_id,
			std::make_shared<ChatUpdate>("Community Center",
						     text.str()));
}

void CommunityCenterHandlers::handle_claim_set(
	const application::ClientRequest &request,
	infrastructure::net::ClientsMonitor &monitor,
	application::player::PlayerManager &players,
	application::community::CommunityCenterService &community)
{
	using Protocol::Client::Message::ClaimSet;

	const auto *claim = dynamic_cast<const ClaimSet *>(request.msg.get());
	if (claim == nullptr) {
		return;
	}
	CommunityActionResult result =
		community.verify(request.player_id, claim->get_set_id());

	std::ostringstream text;
	if (result.status == CommunityActionStatus::Ok) {
		text << "You claimed the " << claim->get_set_id() << " reward!";
		monitor.send_to(request.player_id,
				std::make_shared<ChatUpdate>("Community Center",
							     text.str()));
		text.str("");
		const auto *player = players.find(request.player_id);
		if (player) {
			text << player->get_name() << "c laimed the "
			     << claim->get_set_id() << "reward!";
		} else {
			text << "The " << claim->get_set_id()
			     << " reward was claimed!";
		}
		monitor.broadcast_except(
			request.player_id,
			std::make_shared<ChatUpdate>("Community Center",
						     text.str()));
	} else {
		text << action_status_text(result.status);
		monitor.send_to(request.player_id,
				std::make_shared<ChatUpdate>("Community Center",
							     text.str()));
	}
}

void CommunityCenterHandlers::register_handlers(
	CommandHandler &handler, infrastructure::net::ClientsMonitor &monitor,
	application::player::PlayerManager &players,
	application::community::CommunityCenterService &community)
{
	handler.register_handler(
		Protocol::Client::Message::Opcode::DONATE_GOLD,
		[&monitor,
		 &community](const application::ClientRequest &request) {
			handle_donate_gold(request, monitor, community);
		});
	handler.register_handler(
		Protocol::Client::Message::Opcode::DONATE_ITEM,
		[&monitor,
		 &community](const application::ClientRequest &request) {
			handle_donate_item(request, monitor, community);
		});
	handler.register_handler(
		Protocol::Client::Message::Opcode::CLAIM_SET,
		[&monitor, &community,
		 &players](const application::ClientRequest &request) {
			handle_claim_set(request, monitor, players, community);
		});
}

} // namespace infrastructure::game
