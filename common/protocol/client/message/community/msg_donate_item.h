#ifndef COMMON_COMMUNITY_DONATE_ITEM_MSG_H
#define COMMON_COMMUNITY_DONATE_ITEM_MSG_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/quality.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

/**
 * @brief El jugador dona unidades de un ítem al centro comunitario.
 *
 * No indica el set ni el requisito: el servidor busca el requisito
 * que pide ese ítem.
 */
class DonateItem : public MessageBase {
    private:
	const std::string item_id;
	const uint16_t quantity;
	const Quality quality;

    public:
	DonateItem(const std::string &item_id, uint16_t quantity,
		   Quality quality);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<DonateItem> deserialize(Socket &skt);

	const std::string &get_item_id() const;

	uint16_t get_quantity() const;

	Quality get_quality() const;
};

} // namespace Protocol::Client::Message

#endif // COMMON_COMMUNITY_DONATE_ITEM_MSG_H
