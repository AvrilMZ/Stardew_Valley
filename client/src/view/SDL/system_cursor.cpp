#include "system_cursor.h"

#include <stdexcept>

void SystemCursor::Deleter::operator()(SDL_Cursor *cursor) const
{
	SDL_FreeCursor(cursor);
}

SystemCursor::SystemCursor(SDL2pp::Surface &image, int hotspot_x, int hotspot_y)
	: cursor(SDL_CreateColorCursor(image.Get(), hotspot_x, hotspot_y))
{
	if (!cursor)
		throw std::runtime_error(SDL_GetError());
}

void SystemCursor::activate() const
{
	SDL_SetCursor(cursor.get());
}
