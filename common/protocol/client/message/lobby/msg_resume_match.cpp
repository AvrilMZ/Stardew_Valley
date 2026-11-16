#include "msg_resume_match.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/protocol/client/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Client::Message::Lobby
{

ResumeMatch::ResumeMatch(const std::string &match_id)
	: MessageBase(Opcode::RESUME_MATCH)
	, match_id(match_id)
{
}

std::vector<uint8_t> ResumeMatch::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, match_id);
	return buffer;
}

std::unique_ptr<ResumeMatch> ResumeMatch::deserialize(Socket &skt)
{
	const std::string match_id = Protocol::Helpers::recv_str_with_len(skt);
	return std::make_unique<ResumeMatch>(match_id);
}

const std::string &ResumeMatch::get_match_id() const
{
	return match_id;
}

} // namespace Protocol::Client::Message::Lobby
