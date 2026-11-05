#include "world_view.h"

#include <vector>

#include <SDL2/SDL_image.h>

#include "sprite_layout.h"

// How far (in tiles) beyond the view the camera looks for things to draw.
// !!! Must be at least as big as the largest map entity (in tiles). !!!
constexpr int SEARCH_MARGIN_TILES = 2;

WorldView::WorldView(const WindowConfig &config)
	: sdl(SDL_INIT_VIDEO | SDL_INIT_AUDIO)
	, image(IMG_INIT_PNG)
	, window(config.title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		 config.width, config.height, window_flags(config))
	, renderer(window, -1, SDL_RENDERER_ACCELERATED)
	, texture_manager(renderer)
	, z_renderer(renderer, texture_manager)
	, map_view(renderer, texture_manager)
	, camera(config.width, config.height, map_view.width_px(),
		 map_view.height_px(), tile_to_px(SEARCH_MARGIN_TILES))
	, hotbar_view(renderer, texture_manager, config.width, config.height)
	, status_view(renderer, config.width)
	, vitals_view(renderer, config.width, config.height)
{
	texture_manager.get(FARMER_SHEET);
	texture_manager.get(GROUND_TILESET);
	texture_manager.get(TOOLS_SHEET);
	texture_manager.get(WEAPONS_SHEET);

	window.Show();
}

void WorldView::set_fullscreen(bool on)
{
	window.SetFullscreen(on ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
}

// Called while building the window, before the other members exist: it must
// only use its parameter.
Uint32 WorldView::window_flags(const WindowConfig &config) const
{
	Uint32 flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN;
	if (config.fullscreen)
		flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
	return flags;
}

// The window is resizable, so the size is read every frame.
void WorldView::update_screen_size()
{
	SDL2pp::Point size = renderer.GetOutputSize();
	camera.set_screen_size(size.x, size.y);
	hotbar_view.set_screen_size(size.x, size.y);
	status_view.set_screen_width(size.x);
	vitals_view.set_screen_size(size.x, size.y);
}

void WorldView::follow_local_player(const WorldState &state)
{
	// TODO: corregir para evitar este checkeo
	if (!state.players().has_local())
		return;

	const Player &me = state.players().get_local();
	camera.follow(feet_x_px(me.get_x()), feet_y_px(me.get_y()));
}

void WorldView::render(const WorldState &state, uint64_t it)
{
	renderer.Clear();

	player_view.update(state.players(), it);
	update_screen_size();
	follow_local_player(state);
	map_view.draw(camera);

	std::vector<RenderItem> items;
	player_view.collect(state.players(), camera, items);
	z_renderer.render_in_z_order(items, camera);

	hotbar_view.draw(state.inventory());
	status_view.draw(state.get_game_time(), state.get_stats());
	vitals_view.draw(state.get_stats());

	renderer.Present();
}
