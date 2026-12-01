#include "name_tag_view.h"

#include <string>

#include "client/src/view/constants/layout.h"
#include "client/src/view/constants/style.h"

using Layout::NameTag::HEAD_GAP_PX;

NameTagView::NameTagView(Canvas &canvas, SDL2pp::Font &font)
	: name(canvas, font, HudStyle::QUANTITY_TEXT,
	       TextOutline{ HudStyle::QUANTITY_OUTLINE,
			    HudStyle::QUANTITY_OUTLINE_PX })
	, shown(false)
	, head(0, 0)
{
}

// set_text does nothing if it is the same player as before.
void NameTagView::show(const std::string &player_name,
		       const SDL2pp::Point &head_on_screen)
{
	name.set_text(player_name);
	head = head_on_screen;
	shown = true;
}

void NameTagView::hide()
{
	shown = false;
}

void NameTagView::draw()
{
	if (!shown) {
		return;
	}
	name.draw(head.x - name.width() / 2,
		  head.y - name.height() - HEAD_GAP_PX);
}
