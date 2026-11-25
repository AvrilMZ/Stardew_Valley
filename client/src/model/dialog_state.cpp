#include "dialog_state.h"

DialogKind DialogState::active() const
{
	if (gift.has_value()) {
		return DialogKind::GIFT_OFFER;
	}
	return DialogKind::NONE;
}

const std::optional<PendingGift> &DialogState::get_gift() const
{
	return gift;
}

void DialogState::offer_gift(const PendingGift &offer)
{
	gift = offer;
}

void DialogState::close_gift()
{
	gift.reset();
}
