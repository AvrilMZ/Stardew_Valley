#ifndef __DIALOG_CONTROLLER_H__
#define __DIALOG_CONTROLLER_H__

#include <functional>
#include <map>
#include <memory>

#include <SDL2/SDL.h>

#include "common/queue.h"
#include "client/src/model/dialog_state.h"
#include "client/src/model/sleep_state.h"
#include "client/src/net/client_protocol.h"
#include "client/src/sound/sound_manager.h"
#include "client/src/view/world_view.h"

// Answers the active dialog with its buttons (or Enter / Esc). While a dialog
// is shown it takes every key and click, so nothing happens behind it.
class DialogController {
    private:
	using ClientMsg = ClientProtocol::ClientMsg;
	using EventHandler = std::function<void(const SDL_Event &)>;
	using AnswerHandler = std::function<void(DialogAnswer)>;

	Queue<std::shared_ptr<ClientMsg> > &command_queue;
	const WorldView &world_view;
	DialogState &dialogs;
	SleepState &sleep;
	SoundManager &sounds;
	// Every input the dialog takes: keys, clicks and the mouse wheel.
	const std::map<Uint32, EventHandler> EVENT_HANDLERS;
	const std::map<SDL_Scancode, DialogAnswer> KEY_ANSWERS;
	// What each kind of dialog does with the answer of the player.
	const std::map<DialogKind, AnswerHandler> ANSWER_HANDLERS;

	void answer_gift(DialogAnswer answer);
	// Any answer closes it: there is only an OK button.
	void answer_game_completed(DialogAnswer answer);
	void answer_sleep(DialogAnswer answer);
	void answer_multiplayer_code(DialogAnswer answer);
	void answer(DialogAnswer answer);

	void handle_click(const SDL_Event &event);
	void handle_key(const SDL_Event &event);

	DialogController(const DialogController &) = delete;
	DialogController &operator=(const DialogController &) = delete;

    public:
	DialogController(Queue<std::shared_ptr<ClientMsg> > &command_queue,
			 const WorldView &world_view, DialogState &dialogs,
			 SleepState &sleep, SoundManager &sounds);

	// True if the event was taken by the dialog.
	bool handle_event(const SDL_Event &event);

	~DialogController() = default;
};

#endif // __DIALOG_CONTROLLER_H__
