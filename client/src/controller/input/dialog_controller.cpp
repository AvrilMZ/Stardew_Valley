#include "dialog_controller.h"

#include <optional>
#include <string>

#include "client/src/sound/sound_constants.h"
#include "client/src/sound/sound_manager.h"
#include "common/protocol/client/message/msg_day_ok.h"
#include "common/protocol/client/message/msg_gift_response.h"

using Protocol::Client::Message::DayOK;
using Protocol::Client::Message::GiftResponse;

DialogController::DialogController(
	Queue<std::shared_ptr<ClientMsg> > &command_queue,
	const WorldView &world_view, DialogState &dialogs, SleepState &sleep,
	SoundManager &sounds)
	: command_queue(command_queue)
	, world_view(world_view)
	, dialogs(dialogs)
	, sleep(sleep)
	, sounds(sounds)
	, EVENT_HANDLERS({
		  { SDL_KEYDOWN,
		    [this](const SDL_Event &e) { handle_key(e); } },
		  { SDL_MOUSEBUTTONDOWN,
		    [this](const SDL_Event &e) { handle_click(e); } },
		  { SDL_KEYUP, [](const SDL_Event &) {} },
		  { SDL_TEXTINPUT, [](const SDL_Event &) {} },
		  { SDL_MOUSEBUTTONUP, [](const SDL_Event &) {} },
		  { SDL_MOUSEWHEEL, [](const SDL_Event &) {} },
	  })
	, KEY_ANSWERS({
		  { SDL_SCANCODE_RETURN, DialogAnswer::ACCEPT },
		  { SDL_SCANCODE_KP_ENTER, DialogAnswer::ACCEPT },
		  { SDL_SCANCODE_ESCAPE, DialogAnswer::CANCEL },
	  })
	, ANSWER_HANDLERS({
		  { DialogKind::GIFT_OFFER,
		    [this](DialogAnswer answer) { answer_gift(answer); } },
		  { DialogKind::SLEEP_CONFIRM,
		    [this](DialogAnswer answer) { answer_sleep(answer); } },
		  { DialogKind::GAME_COMPLETED,
		    [this](DialogAnswer answer) {
			    answer_game_completed(answer);
		    } },
		  { DialogKind::MULTIPLAYER_CODE,
		    [this](DialogAnswer answer) {
			    answer_multiplayer_code(answer);
		    } },
	  })
{
}

void DialogController::answer_gift(DialogAnswer answer)
{
	bool accepted = answer == DialogAnswer::ACCEPT;
	uint32_t offer_id = dialogs.get_gift().value().offer_id;
	command_queue.push(std::make_shared<GiftResponse>(offer_id, accepted));
	if (accepted) {
		sounds.play_next("gift", SoundEvents::GIFT);
	}
	dialogs.close_gift();
}

void DialogController::answer_sleep(DialogAnswer answer)
{
	if (answer == DialogAnswer::ACCEPT) {
		command_queue.push(std::make_shared<DayOK>());
		sleep.wait_for_others();
	}
	dialogs.close_sleep();
}

void DialogController::answer_game_completed(DialogAnswer)
{
	dialogs.close_game_completed();
}

void DialogController::answer_multiplayer_code(DialogAnswer answer)
{
	if (answer == DialogAnswer::COPY) {
		const std::string &code =
			dialogs.get_multiplayer_code().value();
		SDL_SetClipboardText(code.c_str());
		dialogs.mark_code_copied();
		return;
	}
	dialogs.close_multiplayer_code();
}

void DialogController::answer(DialogAnswer answer)
{
	auto it = ANSWER_HANDLERS.find(dialogs.active());
	if (it != ANSWER_HANDLERS.end()) {
		it->second(answer);
	}
}

void DialogController::handle_click(const SDL_Event &event)
{
	if (event.button.button != SDL_BUTTON_LEFT) {
		return;
	}
	std::optional<DialogAnswer> clicked =
		world_view.answer_at(event.button.x, event.button.y);
	if (clicked.has_value()) {
		answer(clicked.value());
	}
}

void DialogController::handle_key(const SDL_Event &event)
{
	if (event.key.repeat) {
		return;
	}
	auto it = KEY_ANSWERS.find(event.key.keysym.scancode);
	if (it != KEY_ANSWERS.end()) {
		answer(it->second);
	}
}

bool DialogController::handle_event(const SDL_Event &event)
{
	if (dialogs.active() == DialogKind::NONE) {
		return false;
	}
	auto it = EVENT_HANDLERS.find(event.type);
	if (it == EVENT_HANDLERS.end()) {
		return false;
	}
	it->second(event);
	return true;
}
