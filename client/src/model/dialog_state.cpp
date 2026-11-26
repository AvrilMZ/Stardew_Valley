#include "dialog_state.h"

DialogState::DialogState()
	: gift(std::nullopt)
	, game_completed(false)
{
}

DialogKind DialogState::active() const
{
	if (game_completed) {
		return DialogKind::GAME_COMPLETED;
	}
	if (gift.has_value()) {
		return DialogKind::GIFT_OFFER;
	}
	return DialogKind::NONE;
}

void DialogState::complete_game()
{
	game_completed = true;
}

void DialogState::close_game_completed()
{
	game_completed = false;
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
