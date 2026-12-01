#ifndef __DIALOG_STATE_H__
#define __DIALOG_STATE_H__

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>

#include "common/math/coordinate.h"

// Declared by priority: if several dialogs are open, the first one is shown.
enum class DialogKind {
	NONE,
	GAME_COMPLETED,
	GIFT_OFFER,
	SLEEP_CONFIRM,
	MULTIPLAYER_CODE
};

// COPY: the copy button of the multiplayer code, which doesn't close it.
enum class DialogAnswer { ACCEPT, CANCEL, COPY };

// Gift offer that the local player has to accept or reject.
struct PendingGift {
	uint32_t offer_id;
	std::string sender;
	std::string item;
};

// Message boxes waiting for an answer from the local player.
class DialogState {
    private:
	using OpenCheck = std::function<bool()>;

	std::optional<PendingGift> gift;
	std::optional<math::Coordinate> bed;
	std::optional<std::string> multiplayer_code;
	// Whether the shown code was copied, to tell the player.
	bool code_copied;
	bool game_completed;
	// Whether each kind of dialog is open. A std::map goes through its
	// keys in order, so the kinds are checked by priority.
	const std::map<DialogKind, OpenCheck> OPEN_CHECKS;

	DialogState(const DialogState &) = delete;
	DialogState &operator=(const DialogState &) = delete;

    public:
	DialogState();

	DialogKind active() const;

	void complete_game();
	void close_game_completed();

	const std::optional<PendingGift> &get_gift() const;
	void offer_gift(const PendingGift &offer);
	void close_gift();

	const std::optional<math::Coordinate> &get_bed() const;
	void ask_sleep(const math::Coordinate &bed_tile);
	void close_sleep();

	const std::optional<std::string> &get_multiplayer_code() const;
	void show_multiplayer_code(const std::string &code);
	void close_multiplayer_code();
	bool is_code_copied() const;
	void mark_code_copied();

	~DialogState() = default;
};

#endif // __DIALOG_STATE_H__
