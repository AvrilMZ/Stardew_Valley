#include "community_center_handlers.h"

#include <cstdint>
#include <sstream>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "common/quality.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/community/msg_claim_set.h"
#include "common/protocol/client/message/community/msg_donate_gold.h"
#include "common/protocol/client/message/community/msg_donate_item.h"
#include "common/protocol/server/message/msg_chat_update.h"
#include "common/protocol/server/message/msg_game_completed.h"
#include "common/protocol/server/message/dto/community_set_dto.h"
#include "common/protocol/server/message/dto/community_requirement_dto.h"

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

/**
 * @brief Devuelve qué pide el requisito: el ítem si es de tipo ítem, el
 * enemigo si es de pelea, o vacío si es de oro.
 */
std::string target_id_of(const domain::community::Requirement &requirement)
{
	switch (requirement.kind) {
	case CommunityRequirementKind::Item:
		return requirement.item_id.value();
	case CommunityRequirementKind::KillEnemy:
	case CommunityRequirementKind::SurviveEnemy:
		return requirement.enemy_id;
	case CommunityRequirementKind::DonateGold:
		return "";
	}
	return "";
}

} // namespace

namespace infrastructure::game
{

std::shared_ptr<Protocol::Server::Message::CommunityStatusUpdate>
CommunityCenterHandlers::status_message(
	const application::community::CommunityCenterService &community)
{
	using Protocol::Server::Message::DTO::CommunitySet;
	using Protocol::Server::Message::DTO::CommunityRequirement;

	std::vector<CommunitySet> sets;
	for (const auto &status : community.statuses()) {
		if (status.definition == nullptr) {
			continue;
		}

		CommunitySet set{};
		set.id = status.definition->id;
		set.name = status.definition->name;
		set.completed = status.complete;
		set.claimed = status.claimed;

		std::vector<CommunityRequirement> requirements;
		for (const auto &sv_req : status.requirements) {
			if (sv_req.definition == nullptr) {
				continue;
			}
			CommunityRequirement dto_req{};
			dto_req.kind = sv_req.definition->kind;
			dto_req.target_id = target_id_of(*sv_req.definition);
			dto_req.min_quality = sv_req.definition->min_quality;
			dto_req.current = static_cast<uint32_t>(sv_req.current);
			dto_req.target = static_cast<uint32_t>(sv_req.target);
			dto_req.condition = sv_req.definition->condition;
			dto_req.completed = sv_req.complete;
			requirements.push_back(dto_req);
		}
		set.requirements = requirements;
		sets.push_back(set);
	}
	return std::make_shared<Protocol::Server::Message::CommunityStatusUpdate>(
		sets);
}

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

	monitor.send_to(request.player_id, status_message(community));

	std::ostringstream text;
	if (result.status == CommunityActionStatus::Ok) {
		text << "You donated " << result.amount << " gold.";
	} else {
		text << action_status_text(result.status);
	}
	monitor.send_to(request.player_id,
			std::make_shared<ChatUpdate>("Community Center",
						     text.str()));

	if (result.set_completed) {
		monitor.broadcast(std::make_shared<ChatUpdate>(
			"Community Center",
			result.set_name +
				" is complete! Claim the reward at the community center."));
	}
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

	monitor.send_to(request.player_id, status_message(community));

	std::ostringstream text;
	if (result.status == CommunityActionStatus::Ok) {
		text << "You donated " << result.amount << " "
		     << donate->get_item_id() << " with "
		     << QualityUtils::quality_name(donate->get_quality())
		     << " quality.";
	} else {
		text << action_status_text(result.status);
	}
	monitor.send_to(request.player_id,
			std::make_shared<ChatUpdate>("Community Center",
						     text.str()));

	if (result.set_completed) {
		monitor.broadcast(std::make_shared<ChatUpdate>(
			"Community Center",
			result.set_name +
				" is complete! Claim the reward at the community center."));
	}
}

void CommunityCenterHandlers::handle_claim_set(
	const application::ClientRequest &request,
	infrastructure::net::ClientsMonitor &monitor,
	application::player::PlayerManager &players,
	application::community::CommunityCenterService &community)
{
	using Protocol::Client::Message::ClaimSet;
	using Protocol::Server::Message::GameCompleted;

	const auto *claim = dynamic_cast<const ClaimSet *>(request.msg.get());
	if (claim == nullptr) {
		return;
	}
	CommunityActionResult result =
		community.verify(request.player_id, claim->get_set_id());

	monitor.send_to(request.player_id, status_message(community));

	std::ostringstream text;
	if (result.status == CommunityActionStatus::Ok) {
		text << "You claimed the " << result.set_name << " reward!";
		monitor.send_to(request.player_id,
				std::make_shared<ChatUpdate>("Community Center",
							     text.str()));
		text.str("");
		const auto *player = players.find(request.player_id);
		if (player) {
			text << player->get_name() << " claimed the "
			     << result.set_name << " reward!";
		} else {
			text << "The " << result.set_name
			     << " reward was claimed!";
		}
		monitor.broadcast_except(
			request.player_id,
			std::make_shared<ChatUpdate>("Community Center",
						     text.str()));

		if (result.game_completed) {
			monitor.broadcast(std::make_shared<ChatUpdate>(
				"Community Center",
				"You completed all the Community Center bundles!"));
			monitor.broadcast(std::make_shared<GameCompleted>());
		}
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
