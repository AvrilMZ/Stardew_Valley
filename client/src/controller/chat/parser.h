#ifndef __PARSER_H__
#define __PARSER_H__

#include <functional>
#include <vector>
#include <map>
#include <memory>
#include <string>

#include "common/quality.h"
#include "client/src/net/client_protocol.h"

// Parser for chat messages. Returns a ClientMsg with the client's
// request data.
class Parser {
    private:
	using ClientMsg = ClientProtocol::ClientMsg;

	using ParseFunc = std::function<std::shared_ptr<ClientMsg>(
		const std::vector<std::string> &)>;
	const std::map<std::string, ParseFunc> COMMANDS;
	const std::map<std::string, std::size_t> ARITY;
	const std::map<std::string, std::size_t> OPTIONAL_ARGS;
	Quality quality_of(const std::string &text) const;

	std::vector<std::string> tokenize(const std::string &command) const;
	void validate_arity(const std::vector<std::string> &tokens) const;

	std::shared_ptr<ClientMsg>
	parse_catalog(const std::vector<std::string> &tokens) const;

	std::shared_ptr<ClientMsg>
	parse_buy(const std::vector<std::string> &tokens) const;

	std::shared_ptr<ClientMsg>
	parse_sell(const std::vector<std::string> &tokens) const;

	std::shared_ptr<ClientMsg>
	parse_gold(const std::vector<std::string> &tokens) const;

	std::shared_ptr<ClientMsg>
	parse_donate_gold(const std::vector<std::string> &tokens) const;

	std::shared_ptr<ClientMsg>
	parse_donate_item(const std::vector<std::string> &tokens) const;

	std::shared_ptr<ClientMsg>
	parse_claim_set(const std::vector<std::string> &tokens) const;

	std::shared_ptr<ClientMsg>
	parse_bundle(const std::vector<std::string> &tokens) const;

	std::shared_ptr<ClientMsg> parse_private(const std::string &line) const;
	std::shared_ptr<ClientMsg> parse_public(const std::string &line) const;

	uint16_t quantity_of(const std::string &text) const;
	bool starts_with(const std::string &line,
			 const std::string &prefix) const;

	Parser(const Parser &) = delete;
	Parser &operator=(const Parser &) = delete;

    public:
	Parser();
	std::shared_ptr<ClientMsg> parse(const std::string &line) const;
	~Parser() = default;
};

#endif // __PARSER_H__
