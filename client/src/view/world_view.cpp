#include "world_view.h"

#include "sprite_layout.h"
#include "SDL/texture_manager.h"

static Uint32 window_flags(const WindowConfig &config)
{
	Uint32 flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN;
	if (config.fullscreen)
		flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
	return flags;
}

WorldView::WorldView(const WindowConfig &config)
	: sdl(SDL_INIT_VIDEO | SDL_INIT_AUDIO)
	, window(config.title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		 config.width, config.height, window_flags(config))
	, renderer(window, -1, SDL_RENDERER_ACCELERATED)
	, texture_manager(renderer)
{
	texture_manager.get(FARMER_SHEET);
	render();
	window.Show();
}

void WorldView::set_fullscreen(bool on)
{
	window.SetFullscreen(on ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
}

static const SpriteLayout farmer_layout;

void WorldView::render()
{
	renderer.SetDrawColor(52, 92, 36, 255);
	renderer.Clear();

	const SpriteLayout &l = farmer_layout;
	SDL2pp::Texture &farmer = texture_manager.get(FARMER_SHEET);

	SDL2pp::Rect dst(100, 100, l.frame_w * l.scale, l.frame_h * l.scale);

	SDL2pp::Rect body(l.x_offset, l.y_offset, l.frame_w, l.frame_h);
	renderer.Copy(farmer, body, dst);

	SDL2pp::Rect arms(l.x_offset + l.arms_offset, l.y_offset, l.frame_w,
			  l.frame_h);
	renderer.Copy(farmer, arms, dst);

	renderer.Present();
}
