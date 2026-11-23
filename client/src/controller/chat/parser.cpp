#include "parser.h"

#include <cstdint>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <optional>

#include "common/quality.h"
#include "common/protocol/client/message/msg_chat_private.h"
#include "common/protocol/client/message/msg_chat_public.h"
#include "common/protocol/client/message/msg_market_buy.h"
#include "common/protocol/client/message/msg_market_sell.h"
#include "common/protocol/client/message/msg_market_stock.h"
#include "common/protocol/client/message/cheats/msg_cheat.h"
#include "common/protocol/client/message/cheats/msg_cheat_amount.h"
#include "common/protocol/client/message/cheats/msg_cheat_complete_bundle.h"
#include "common/protocol/client/message/community/msg_claim_set.h"
#include "common/protocol/client/message/community/msg_donate_gold.h"
#include "common/protocol/client/message/community/msg_donate_item.h"

using ClientMsg = ClientProtocol::ClientMsg;
using Protocol::Client::Message::Opcode;

using Protocol::Client::Message::ChatPrivate;
using Protocol::Client::Message::ChatPublic;
using Protocol::Client::Message::Buy;
using Protocol::Client::Message::Sell;
using Protocol::Client::Message::Stock;
using Protocol::Client::Message::ClaimSet;
using Protocol::Client::Message::DonateGold;
using Protocol::Client::Message::DonateItem;
using Protocol::Client::Message::Cheats::Cheat;
using Protocol::Client::Message::Cheats::CheatAmount;
using Protocol::Client::Message::Cheats::CompleteBundle;

namespace ChatCommands
{
inline const std::string PREFIX = "/";
inline const std::string PRIVATE_PREFIX = "@";
inline const std::string CATALOG = "/catalog";
inline const std::string BUY = "/buy";
inline const std::string SELL = "/sell";

// Community Center
inline const std::string CLAIM_SET = "/claim";
inline const std::string DONATE_GOLD = "/donate_gold";
inline const std::string DONATE_ITEM = "/donate";

// Cheats
inline const std::string CHEAT_HEALTH = "/health";
inline const std::string CHEAT_ENERGY = "/energy";
inline const std::string CHEAT_GOLD = "/gold";
inline const std::string CHEAT_COMPLETE_BUNDLE = "/bundle";
inline const std::string CHEAT_COMPLETE_ALL_BUNDLES = "/bundles";
inline const std::string CHEAT_NEXT_DUNGEON_LEVEL = "/dungeon";
inline const std::string CHEAT_CARE_ALL_CROPS = "/crops";
inline const std::string CHEAT_CARE_ALL_ANIMALS = "/animals";
inline const std::string CHEAT_ADVANCE_DAY = "/day";

inline constexpr std::size_t CATALOG_ARITY = 1;
inline constexpr std::size_t TRADE_ARITY = 3;
inline constexpr std::size_t CLAIM_SET_ARITY = 2;
inline constexpr std::size_t DONATE_GOLD_ARITY = 2;
inline constexpr std::size_t DONATE_ITEM_ARITY = 3;
inline constexpr std::size_t CHEAT_ARITY = 1;
inline constexpr std::size_t CHEAT_WITH_ARG_ARITY = 2;

inline constexpr std::size_t QUALITY_OPTIONAL_ARG = 1;
inline constexpr std::size_t QUALITY_TOKEN = 3;

inline constexpr std::size_t COMMAND_TOKEN = 0;
inline constexpr std::size_t ITEM_TOKEN = 1;
inline constexpr std::size_t QUANTITY_TOKEN = 2;
inline constexpr std::size_t UNIQUE_ARG_TOKEN = 1;

inline constexpr Quality DEFAULT_QUALITY = Quality::BASE;
} // namespace ChatCommands

using ChatCommands::COMMAND_TOKEN;
using ChatCommands::ITEM_TOKEN;
using ChatCommands::QUANTITY_TOKEN;
using ChatCommands::UNIQUE_ARG_TOKEN;

Parser::Parser()
	: COMMANDS({
		  // Market
		  { ChatCommands::CATALOG,
		    [this](const std::vector<std::string> &tokens) {
			    return parse_catalog(tokens);
		    } },
		  { ChatCommands::BUY,
		    [this](const std::vector<std::string> &tokens) {
			    return parse_buy(tokens);
		    } },
		  { ChatCommands::SELL,
		    [this](const std::vector<std::string> &tokens) {
			    return parse_sell(tokens);
		    } },
		  // Community center
		  { ChatCommands::CLAIM_SET,
		    [this](const std::vector<std::string> &tokens) {
			    return parse_claim_set(tokens);
		    } },
		  { ChatCommands::DONATE_GOLD,
		    [this](const std::vector<std::string> &tokens) {
			    return parse_donate_gold(tokens);
		    } },
		  { ChatCommands::DONATE_ITEM,
		    [this](const std::vector<std::string> &tokens) {
			    return parse_donate_item(tokens);
		    } },
		  // Cheats with args
		  { ChatCommands::CHEAT_GOLD,
		    [this](const std::vector<std::string> &tokens) {
			    return parse_gold(tokens);
		    } },
		  { ChatCommands::CHEAT_COMPLETE_BUNDLE,
		    [this](const std::vector<std::string> &tokens) {
			    return parse_bundle(tokens);
		    } },
		  // Cheats without args
		  { ChatCommands::CHEAT_HEALTH,
		    [](const std::vector<std::string> &) {
			    return std::make_shared<Cheat>(
				    Opcode::CHEAT_HEALTH);
		    } },
		  { ChatCommands::CHEAT_ENERGY,
		    [](const std::vector<std::string> &) {
			    return std::make_shared<Cheat>(
				    Opcode::CHEAT_ENERGY);
		    } },
		  { ChatCommands::CHEAT_COMPLETE_ALL_BUNDLES,
		    [](const std::vector<std::string> &) {
			    return std::make_shared<Cheat>(
				    Opcode::CHEAT_COMPLETE_ALL_BUNDLES);
		    } },
		  { ChatCommands::CHEAT_NEXT_DUNGEON_LEVEL,
		    [](const std::vector<std::string> &) {
			    return std::make_shared<Cheat>(
				    Opcode::CHEAT_NEXT_DUNGEON_LEVEL);
		    } },
		  { ChatCommands::CHEAT_CARE_ALL_CROPS,
		    [](const std::vector<std::string> &) {
			    return std::make_shared<Cheat>(
				    Opcode::CHEAT_CARE_ALL_CROPS);
		    } },
		  { ChatCommands::CHEAT_CARE_ALL_ANIMALS,
		    [](const std::vector<std::string> &) {
			    return std::make_shared<Cheat>(
				    Opcode::CHEAT_CARE_ALL_ANIMALS);
		    } },
		  { ChatCommands::CHEAT_ADVANCE_DAY,
		    [](const std::vector<std::string> &) {
			    return std::make_shared<Cheat>(
				    Opcode::CHEAT_ADVANCE_DAY);
		    } },
	  })
	, ARITY({
		  // Market
		  { ChatCommands::CATALOG, ChatCommands::CATALOG_ARITY },
		  { ChatCommands::BUY, ChatCommands::TRADE_ARITY },
		  { ChatCommands::SELL, ChatCommands::TRADE_ARITY },
		  // Community Center
		  { ChatCommands::CLAIM_SET, ChatCommands::CLAIM_SET_ARITY },
		  { ChatCommands::DONATE_GOLD,
		    ChatCommands::DONATE_GOLD_ARITY },
		  { ChatCommands::DONATE_ITEM,
		    ChatCommands::DONATE_ITEM_ARITY },
		  // Cheats
		  { ChatCommands::CHEAT_HEALTH, ChatCommands::CHEAT_ARITY },
		  { ChatCommands::CHEAT_ENERGY, ChatCommands::CHEAT_ARITY },
		  { ChatCommands::CHEAT_GOLD,
		    ChatCommands::CHEAT_WITH_ARG_ARITY },
		  { ChatCommands::CHEAT_COMPLETE_BUNDLE,
		    ChatCommands::CHEAT_WITH_ARG_ARITY },
		  { ChatCommands::CHEAT_COMPLETE_ALL_BUNDLES,
		    ChatCommands::CHEAT_ARITY },
		  { ChatCommands::CHEAT_NEXT_DUNGEON_LEVEL,
		    ChatCommands::CHEAT_ARITY },
		  { ChatCommands::CHEAT_CARE_ALL_CROPS,
		    ChatCommands::CHEAT_ARITY },
		  { ChatCommands::CHEAT_CARE_ALL_ANIMALS,
		    ChatCommands::CHEAT_ARITY },
		  { ChatCommands::CHEAT_ADVANCE_DAY,
		    ChatCommands::CHEAT_ARITY },
	  })
	, OPTIONAL_ARGS({
		  { ChatCommands::SELL, ChatCommands::QUALITY_OPTIONAL_ARG },
		  { ChatCommands::DONATE_ITEM,
		    ChatCommands::QUALITY_OPTIONAL_ARG },
	  })
{
}

std::vector<std::string> Parser::tokenize(const std::string &command) const
{
	std::stringstream ss(command);
	std::string token;
	std::vector<std::string> tokens;

	while (ss >> token) {
		tokens.push_back(token);
	}

	return tokens;
}

void Parser::validate_arity(const std::vector<std::string> &tokens) const
{
	auto it = ARITY.find(tokens[COMMAND_TOKEN]);
	if (it == ARITY.end()) {
		throw std::invalid_argument("Unknown command: " +
					    tokens[COMMAND_TOKEN]);
	}
	if (tokens.size() != it->second) {
		std::size_t max_tokens = it->second;
		auto optional = OPTIONAL_ARGS.find(tokens[COMMAND_TOKEN]);
		if (optional != OPTIONAL_ARGS.end()) {
			max_tokens += optional->second;
		}
		if (tokens.size() < it->second || tokens.size() > max_tokens) {
			throw std::invalid_argument(
				"Invalid number of arguments");
		}
	}
}

Quality Parser::quality_of(const std::string &text) const
{
	std::optional<Quality> quality = QualityUtils::quality_from_name(text);
	if (!quality.has_value()) {
		throw std::invalid_argument("Invalid quality: " + text);
	}
	return quality.value();
}

uint16_t Parser::quantity_of(const std::string &text) const
{
	std::istringstream ss(text);
	// Se lee en un tipo más grande que uint16 para poder detectar si el
	// número se pasa del máximo antes de convertirlo.
	int32_t quantity = 0;

	// Es inválido si:
	// - no se pudo leer un número (por no ser número o ser muy grande),
	// - quedó texto después del número (ej: 12texto),
	// - es cero o negativo,
	// - es más grande que lo que entra en el mensaje (que usa uint16_t).
	if (!(ss >> quantity) || !ss.eof() || quantity <= 0 ||
	    quantity > UINT16_MAX) {
		throw std::invalid_argument("Invalid amount: " + text);
	}
	return static_cast<uint16_t>(quantity);
}

bool Parser::starts_with(const std::string &line,
			 const std::string &prefix) const
{
	return line.compare(0, prefix.size(), prefix) == 0;
}

std::shared_ptr<ClientMsg>
Parser::parse_catalog(const std::vector<std::string> &) const
{
	return std::make_shared<Stock>();
}

std::shared_ptr<ClientMsg>
Parser::parse_buy(const std::vector<std::string> &tokens) const
{
	return std::make_shared<Buy>(tokens[ITEM_TOKEN],
				     quantity_of(tokens[QUANTITY_TOKEN]));
}

std::shared_ptr<ClientMsg>
Parser::parse_sell(const std::vector<std::string> &tokens) const
{
	using ChatCommands::QUALITY_TOKEN;

	Quality quality = ChatCommands::DEFAULT_QUALITY;
	if (tokens.size() > QUALITY_TOKEN) {
		quality = quality_of(tokens[QUALITY_TOKEN]);
	}

	return std::make_shared<Sell>(tokens[ITEM_TOKEN],
				      quantity_of(tokens[QUANTITY_TOKEN]),
				      quality);
}

std::shared_ptr<ClientMsg>
Parser::parse_gold(const std::vector<std::string> &tokens) const
{
	const std::string &text = tokens[UNIQUE_ARG_TOKEN];
	std::istringstream ss(text);
	int32_t amount = 0;
	if (!(ss >> amount) || !ss.eof() || amount == 0) {
		throw std::invalid_argument("Invalid amount: " + text);
	}
	return std::make_shared<CheatAmount>(Opcode::CHEAT_GOLD, amount);
}

std::shared_ptr<ClientMsg>
Parser::parse_bundle(const std::vector<std::string> &tokens) const
{
	return std::make_shared<CompleteBundle>(tokens[UNIQUE_ARG_TOKEN]);
}

std::shared_ptr<ClientMsg>
Parser::parse_claim_set(const std::vector<std::string> &tokens) const
{
	return std::make_shared<ClaimSet>(tokens[UNIQUE_ARG_TOKEN]);
}

std::shared_ptr<ClientMsg>
Parser::parse_donate_gold(const std::vector<std::string> &tokens) const
{
	const std::string &text = tokens[UNIQUE_ARG_TOKEN];
	std::istringstream ss(text);
	int32_t amount = 0;
	if (!(ss >> amount) || !ss.eof() || amount <= 0) {
		throw std::invalid_argument("Invalid amount: " + text);
	}
	return std::make_shared<DonateGold>(amount);
}

std::shared_ptr<ClientMsg>
Parser::parse_donate_item(const std::vector<std::string> &tokens) const
{
	using ChatCommands::QUALITY_TOKEN;

	Quality quality = ChatCommands::DEFAULT_QUALITY;
	if (tokens.size() > QUALITY_TOKEN) {
		quality = quality_of(tokens[QUALITY_TOKEN]);
	}

	return std::make_shared<DonateItem>(tokens[ITEM_TOKEN],
					    quantity_of(tokens[QUANTITY_TOKEN]),
					    quality);
}

std::shared_ptr<ClientMsg> Parser::parse_private(const std::string &line) const
{
	std::stringstream ss(line);
	std::string mention;
	ss >> mention;
	std::string target =
		mention.substr(ChatCommands::PRIVATE_PREFIX.size());

	std::string text;
	std::getline(ss >> std::ws, text);
	if (target.empty() || text.empty())
		throw std::invalid_argument("Invalid syntax");
	return std::make_shared<ChatPrivate>(target, text);
}

std::shared_ptr<ClientMsg> Parser::parse_public(const std::string &line) const
{
	return std::make_shared<ChatPublic>(line);
}

std::shared_ptr<ClientMsg> Parser::parse(const std::string &line) const
{
	if (starts_with(line, ChatCommands::PRIVATE_PREFIX))
		return parse_private(line);
	if (!starts_with(line, ChatCommands::PREFIX))
		return parse_public(line);

	std::vector<std::string> tokens = tokenize(line);
	validate_arity(tokens);
	return COMMANDS.at(tokens[COMMAND_TOKEN])(tokens);
}
