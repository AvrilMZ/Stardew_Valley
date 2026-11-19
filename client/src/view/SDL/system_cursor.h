#ifndef __SYSTEM_CURSOR_H__
#define __SYSTEM_CURSOR_H__

#include <memory>

#include <SDL2pp/SDL2pp.hh>

// RAII SDL2pp-like wrapper of an SDL cursor.
class SystemCursor {
    private:
	struct Deleter {
		void operator()(SDL_Cursor *cursor) const;
	};

	std::unique_ptr<SDL_Cursor, Deleter> cursor;

    public:
	SystemCursor(SDL2pp::Surface &image, int hotspot_x, int hotspot_y);

	void activate() const;
};

#endif // __SYSTEM_CURSOR_H__
