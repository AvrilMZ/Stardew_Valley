#ifndef COMMON_RESUME_MATCH_H
#define COMMON_RESUME_MATCH_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/socket.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message::Lobby
{

class ResumeMatch : public MessageBase {
    private:
	const std::string match_id;

    public:
	explicit ResumeMatch(const std::string &match_id);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<ResumeMatch> deserialize(Socket &skt);

	const std::string &get_match_id() const;
};

} // namespace Protocol::Client::Message::Lobby

#endif // COMMON_RESUME_MATCH_H
