#include "gift_service.h"

namespace application::gift
{

core::GiftId GiftService::create_offer(const core::PlayerId giver,
				       const core::PlayerId target,
				       const std::size_t slot,
				       const core::ItemId &item)
{
	const core::GiftId id = next_id_;
	++next_id_;
	offers_[id] = Offer{ .id = id,
			     .giver = giver,
			     .target = target,
			     .slot = slot,
			     .item = item };
	return id;
}

std::optional<GiftService::Offer>
GiftService::get_offer(const core::GiftId id) const
{
	const auto it = offers_.find(id);
	if (it == offers_.end()) {
		return std::nullopt;
	}
	return it->second;
}

std::optional<GiftService::Offer> GiftService::take_offer(const core::GiftId id)
{
	const auto it = offers_.find(id);
	if (it == offers_.end()) {
		return std::nullopt;
	}
	Offer offer = it->second;
	offers_.erase(it);
	return offer;
}

std::vector<core::PlayerId>
GiftService::cancel_by_player(const core::PlayerId player_id)
{
	std::vector<core::PlayerId> notified;
	std::vector<core::GiftId> to_erase;

	for (const auto &entry : offers_) {
		if (entry.second.giver == player_id) {
			to_erase.push_back(entry.first);
			notified.push_back(entry.second.target);
		}
	}
	for (core::GiftId id : to_erase) {
		offers_.erase(id);
	}

	std::vector<core::GiftId> target_gone;
	for (const auto &entry : offers_) {
		if (entry.second.target == player_id) {
			target_gone.push_back(entry.first);
		}
	}
	for (core::GiftId id : target_gone) {
		offers_.erase(id);
	}

	return notified;
}

} // namespace application::gift