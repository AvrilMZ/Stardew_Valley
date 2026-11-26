#ifndef __DIALOG_STATE_H__
#define __DIALOG_STATE_H__

#include <cstdint>
#include <optional>
#include <string>

enum class DialogKind { NONE, GAME_COMPLETED, GIFT_OFFER };

enum class DialogAnswer { ACCEPT, CANCEL };

// Gift offer that the local player has to accept or reject.
struct PendingGift {
	uint32_t offer_id;
	std::string sender;
	std::string item;
};

// Message boxes waiting for an answer from the local player.
class DialogState {
    private:
	std::optional<PendingGift> gift;
	bool game_completed;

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

	~DialogState() = default;
};

#endif // __DIALOG_STATE_H__
