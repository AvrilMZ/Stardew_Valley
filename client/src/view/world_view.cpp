#include "world_view.h"

#include <vector>

#include <SDL2/SDL_image.h>

#include "sprite_layout.h"

static Uint32 window_flags(const WindowConfig &config)
{
	Uint32 flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN;
	if (config.fullscreen)
		flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
	return flags;
}

WorldView::WorldView(const WindowConfig &config)
	: sdl(SDL_INIT_VIDEO | SDL_INIT_AUDIO)
	, image(IMG_INIT_PNG)
	, window(config.title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		 config.width, config.height, window_flags(config))
	, renderer(window, -1, SDL_RENDERER_ACCELERATED)
	, texture_manager(renderer)
	, z_renderer(renderer, texture_manager)
	, camera(config.width, config.height)
	, map_view(renderer, texture_manager)
	, hotbar_view(renderer, texture_manager, config.width, config.height)
{
	texture_manager.get(FARMER_SHEET);
	texture_manager.get(GROUND_TILESET);
	texture_manager.get(TOOLS_SHEET);

	camera.set_map_size(map_view.width_px(), map_view.height_px());
	window.Show();
}

void WorldView::set_fullscreen(bool on)
{
	window.SetFullscreen(on ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
}

void WorldView::follow_local_player(const WorldState &state)
{
	// TODO: corregir para evitar este checkeo
	if (!state.players().has_local())
		return;

	const Player &me = state.players().get_local();
	camera.follow(tiles_to_px(me.get_x()), tiles_to_px(me.get_y()));
}

void WorldView::render(const WorldState &state, uint64_t it)
{
	renderer.SetDrawColor(52, 92, 36, 255);
	renderer.Clear(); // clear_display

	player_view.update(state.players(), it);
	follow_local_player(state);
	map_view.draw(camera);

	std::vector<RenderItem> items;
	player_view.collect(state.players(), camera, items);
	z_renderer.render_in_z_order(items, camera);

	hotbar_view.draw(state.inventory()); // HUD last

	renderer.Present();
}
