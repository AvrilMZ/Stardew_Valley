#ifndef __CURSOR_VIEW_H__
#define __CURSOR_VIEW_H__

#include <map>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/view/SDL/system_cursor.h"
#include "client/src/view/constants/sprite_sizes.h"

enum class CursorType { DEFAULT, HARVEST, HAND, GIFT };

// Mouse cursors cut from a sheet.
class CursorView {
    private:
	std::map<CursorType, SystemCursor> cursors;
	CursorType current;

	void load_cursors();
	SystemCursor make_cursor(SDL2pp::Surface &sheet,
				 SpriteSizes::SheetCell cell) const;
	void apply(CursorType type);

	CursorView(const CursorView &) = delete;
	CursorView &operator=(const CursorView &) = delete;

    public:
	CursorView();

	void set(CursorType type);

	~CursorView() = default;
};

#endif // __CURSOR_VIEW_H__
