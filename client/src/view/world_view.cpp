#include "world_view.h"

#include "sprite_layout.h"
#include "SDL/texture_manager.h"

static const SpriteLayout farmer_layout;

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
	, farmer_walk(farmer_layout.walk_sequence, farmer_layout.step_ms, FPS)
{
	texture_manager.get(FARMER_SHEET);
	render(0, false, {});
	window.Show();
}

void WorldView::set_fullscreen(bool on)
{
	window.SetFullscreen(on ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
}

void WorldView::draw_farmer(int x, int y, int col, int row)
{
	const SpriteLayout &l = farmer_layout;

	int src_x = l.x_offset + col * l.frame_w;
	int src_y = l.y_offset + row * l.frame_h;

	SDL2pp::Texture &farmer = texture_manager.get(FARMER_SHEET);
	SDL2pp::Rect dst(x, y, l.frame_w * l.scale, l.frame_h * l.scale);

	SDL2pp::Rect body(src_x, src_y, l.frame_w, l.frame_h);
	renderer.Copy(farmer, body, dst);

	SDL2pp::Rect arms(src_x + l.arms_offset, src_y, l.frame_w, l.frame_h);
	renderer.Copy(farmer, arms, dst);
}

void WorldView::render(uint64_t it, bool moving,
		       const std::vector<PlayerState> &players)
{
	renderer.SetDrawColor(52, 92, 36, 255);
	renderer.Clear();

	if (moving)
		farmer_walk.update(it);
	else
		farmer_walk.reset();

	int col = moving ? farmer_walk.current_frame() : 0;
	for (const auto &player : players) {
		draw_farmer(player.x * TILE_PX, player.y * TILE_PX, col, 0);
	}
	renderer.Present();
}
