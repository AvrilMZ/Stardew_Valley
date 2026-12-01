#include "world_view.h"

#include <optional>
#include <string>

#include "client/src/view/constants/sprite_sizes.h"
#include "client/src/view/constants/style.h"

using SpriteSizes::Crops::READY_STAGE;

WorldView::WorldView(GameWindow &window, const WindowConfig &config)
	: canvas(window.get_canvas())
	, sprite_factory(window.get_textures())
	, clothes_catalog(sprite_factory)
	, farmer_catalog(sprite_factory, clothes_catalog)
	, item_catalog(sprite_factory)
	, hud_catalog(sprite_factory)
	, crop_catalog(sprite_factory)
	, mineral_catalog(sprite_factory)
	, enemy_catalog(sprite_factory)
	, animal_catalog(sprite_factory)
	, map_catalog(sprite_factory)
	, decoration_catalog(sprite_factory)
	, dungeon_catalog(sprite_factory)
	, world(canvas, config, farmer_catalog, crop_catalog, mineral_catalog,
		enemy_catalog, animal_catalog, map_catalog, decoration_catalog,
		dungeon_catalog, item_catalog)
	, night(canvas)
	, hud(canvas, window.get_fonts(), item_catalog, hud_catalog,
	      enemy_catalog, map_catalog, decoration_catalog)
{
}

void WorldView::set_map(const MapState &map)
{
	world.set_map(map);
}

void WorldView::set_world_map(const WorldMapState &world_map)
{
	hud.set_world_map(world_map);
}

math::Coordinate WorldView::tile_at(int screen_x, int screen_y) const
{
	return world.tile_at(screen_x, screen_y);
}

std::optional<DialogAnswer> WorldView::answer_at(int screen_x,
						 int screen_y) const
{
	return hud.answer_at(screen_x, screen_y);
}

std::optional<std::string> WorldView::claim_at(int screen_x, int screen_y) const
{
	return hud.claim_at(screen_x, screen_y);
}

std::optional<MenuOption> WorldView::option_at(int screen_x, int screen_y) const
{
	return hud.option_at(screen_x, screen_y);
}

std::optional<SettingsButton> WorldView::settings_button_at(int screen_x,
							    int screen_y) const
{
	return hud.settings_button_at(screen_x, screen_y);
}

std::optional<ChestSlot> WorldView::chest_slot_at(int screen_x,
						  int screen_y) const
{
	return hud.chest_slot_at(screen_x, screen_y);
}

bool WorldView::chest_ok_at(int screen_x, int screen_y) const
{
	return hud.chest_ok_at(screen_x, screen_y);
}

// The hotbar moves to the top while the player is behind it.
void WorldView::place_hotbar(const WorldState &state)
{
	std::optional<int> feet = world.player_feet_on_screen(state);
	if (feet.has_value())
		hud.place_hotbar(feet.value());
}

void WorldView::place_gold_popup(const WorldState &state)
{
	if (state.players().has_local()) {
		hud.place_gold_popup(world.player_head_on_screen(
			state.players().get_local()));
	}
}

bool WorldView::is_harvestable(const MapState &map,
			       const math::Coordinate &tile) const
{
	auto tilled = map.tilled_at(tile);
	return tilled && !tilled->crop_id.empty() &&
	       tilled->stage == READY_STAGE;
}

void WorldView::update_cursor(const WorldState &state)
{
	int x = 0;
	int y = 0;
	SDL_GetMouseState(&x, &y);

	if (world.is_other_player_at(x, y) &&
	    state.inventory().selected_is_giftable()) {
		cursor.set(CursorType::GIFT);
		return;
	}
	if (world.is_ready_animal_at(x, y) || world.is_decoration_at(x, y)) {
		cursor.set(CursorType::HAND);
		return;
	}
	bool ready = is_harvestable(state.map(), tile_at(x, y));
	cursor.set(ready ? CursorType::HARVEST : CursorType::DEFAULT);
}

void WorldView::update_name_tag(const WorldState &state)
{
	int x = 0;
	int y = 0;
	SDL_GetMouseState(&x, &y);

	const PlayersState &players = state.players();
	std::optional<uint16_t> id = world.other_player_at(x, y);
	if (!id.has_value() || !players.has_character(id.value())) {
		hud.hide_name_tag();
		return;
	}
	const Player &player = players.get_all().at(id.value());
	hud.show_name_tag(players.character_of(id.value()).name,
			  world.player_head_on_screen(player));
}

void WorldView::hover_world_map()
{
	int x = 0;
	int y = 0;
	SDL_GetMouseState(&x, &y);
	hud.hover_world_map(SDL2pp::Point(x, y));
}

void WorldView::update(const WorldState &state, uint64_t it)
{
	SDL2pp::Point screen = canvas.screen_size();
	world.update(state, it, screen);
	night.update(state);
	hud.update(state, screen, it);
	place_hotbar(state);
	place_gold_popup(state);
	update_cursor(state);
	update_name_tag(state);
	hover_world_map();
}

void WorldView::render()
{
	canvas.clear(WorldStyle::BACKGROUND);
	world.draw();
	night.draw();
	hud.draw();
	canvas.present();
}
