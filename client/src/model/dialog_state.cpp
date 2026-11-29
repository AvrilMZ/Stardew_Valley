#include "dialog_state.h"

DialogState::DialogState()
	: gift(std::nullopt)
	, bed(std::nullopt)
	, multiplayer_code(std::nullopt)
	, code_copied(false)
	, game_completed(false)
	, OPEN_CHECKS({
		  { DialogKind::GAME_COMPLETED,
		    [this]() { return game_completed; } },
		  { DialogKind::GIFT_OFFER,
		    [this]() { return gift.has_value(); } },
		  { DialogKind::SLEEP_CONFIRM,
		    [this]() { return bed.has_value(); } },
		  { DialogKind::MULTIPLAYER_CODE,
		    [this]() { return multiplayer_code.has_value(); } },
	  })
{
}

DialogKind DialogState::active() const
{
	for (const auto &[kind, is_open] : OPEN_CHECKS) {
		// cppcheck-suppress useStlAlgorithm
		if (is_open()) {
			return kind;
		}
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

const std::optional<math::Coordinate> &DialogState::get_bed() const
{
	return bed;
}

void DialogState::ask_sleep(const math::Coordinate &bed_tile)
{
	bed = bed_tile;
}

void DialogState::close_sleep()
{
	bed.reset();
}

const std::optional<std::string> &DialogState::get_multiplayer_code() const
{
	return multiplayer_code;
}

void DialogState::show_multiplayer_code(const std::string &code)
{
	multiplayer_code = code;
	code_copied = false;
}

void DialogState::close_multiplayer_code()
{
	multiplayer_code.reset();
	code_copied = false;
}

bool DialogState::is_code_copied() const
{
	return code_copied;
}

void DialogState::mark_code_copied()
{
	code_copied = true;
}
