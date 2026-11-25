#include "cursor_view.h"

#include <iostream>

#include "client/src/asset_paths.h"
#include "client/src/view/sprite_layout.h"

namespace Cursor = SpriteSizes::Cursor;

CursorView::CursorView()
	: current(CursorType::DEFAULT)
{
	try {
		load_cursors();
		apply(CursorType::DEFAULT);
	} catch (const std::exception &e) {
		cursors.clear();
	}
}

void CursorView::load_cursors()
{
	SDL2pp::Surface sheet(AssetPaths::getAssetsPath(Sheets::CURSORS));
	sheet.SetBlendMode(SDL_BLENDMODE_NONE);

	cursors.emplace(CursorType::DEFAULT,
			make_cursor(sheet, Cursor::DEFAULT));
	cursors.emplace(CursorType::HARVEST,
			make_cursor(sheet, Cursor::HARVEST));
	cursors.emplace(CursorType::HAND, make_cursor(sheet, Cursor::HAND));
	cursors.emplace(CursorType::GIFT, make_cursor(sheet, Cursor::GIFT));
}

void CursorView::set(CursorType type)
{
	if (type == current || cursors.empty())
		return;
	apply(type);
}

SystemCursor CursorView::make_cursor(SDL2pp::Surface &sheet,
				     SpriteSizes::SheetCell cell) const
{
	int size = Cursor::CELL_PX * Tiles::SCALE;
	SDL2pp::Rect src(cell.col * Cursor::CELL_PX, cell.row * Cursor::CELL_PX,
			 Cursor::CELL_PX, Cursor::CELL_PX);
	SDL2pp::Surface scaled(0, size, size, 32, 0x00ff0000, 0x0000ff00,
			       0x000000ff, 0xff000000);
	sheet.BlitScaled(src, scaled, SDL2pp::Rect(0, 0, size, size));

	int hotspot = Cursor::HOTSPOT_PX * Tiles::SCALE;
	return SystemCursor(scaled, hotspot, hotspot);
}

void CursorView::apply(CursorType type)
{
	cursors.at(type).activate();
	current = type;
}
