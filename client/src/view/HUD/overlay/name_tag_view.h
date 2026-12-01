#ifndef __NAME_TAG_VIEW_H__
#define __NAME_TAG_VIEW_H__

#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/view/HUD/widgets/text_label.h"
#include "client/src/view/SDL/canvas.h"

// The name of a player over their head, while the mouse is over them.
class NameTagView {
    private:
	TextLabel name;
	bool shown;
	// Top of the head of the player, on screen.
	SDL2pp::Point head;

	NameTagView(const NameTagView &) = delete;
	NameTagView &operator=(const NameTagView &) = delete;

    public:
	NameTagView(Canvas &canvas, SDL2pp::Font &font);

	void show(const std::string &player_name,
		  const SDL2pp::Point &head_on_screen);
	void hide();
	void draw();

	~NameTagView() = default;
};

#endif // __NAME_TAG_VIEW_H__
