#ifndef COMMON_SNAPSHOT_H
#define COMMON_SNAPSHOT_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/protocol/server/message/message.h"

namespace Protocol::Server::Message
{

class Snapshot : public IMessage {
    private:
    public:
	Snapshot(const std::string &sender_name, const std::string &text);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<Snapshot> deserialize(Socket &skt);
};

} // namespace Protocol::Server::Message

#endif // COMMON_SNAPSHOT_H
