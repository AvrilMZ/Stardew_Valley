#ifndef __RENDER_ITEM_H__
#define __RENDER_ITEM_H__

#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

struct DrawCommand {
	std::string texture;
	SDL2pp::Rect src;
	SDL2pp::Rect dst;
	bool flip = false;
};

struct RenderItem {
	int sort_y;
	std::vector<DrawCommand> commands;
};

#endif // __RENDER_ITEM_H__
