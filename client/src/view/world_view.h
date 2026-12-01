#ifndef __WORLD_VIEW_H__
#define __WORLD_VIEW_H__

#include <cstdint>
#include <optional>
#include <string>

#include "common/math/coordinate.h"
#include "client/src/model/world_state.h"
#include "SDL/game_window.h"
#include "SDL/window_config.h"
#include "SDL/sprite_factory.h"
#include "catalogs/clothes_catalog.h"
#include "catalogs/farmer_catalog.h"
#include "catalogs/hud_catalog.h"
#include "catalogs/crop_catalog.h"
#include "catalogs/dungeon_catalog.h"
#include "catalogs/mineral_catalog.h"
#include "catalogs/enemy_catalog.h"
#include "catalogs/animal_catalog.h"
#include "catalogs/map_catalog.h"

#include "HUD/overlay/cursor_view.h"
#include "HUD/hud_layer.h"
#include "entities/world_layer.h"
#include "render/night_filter.h"

// The whole game screen: the world, and the HUD over it.
class WorldView {
    private:
	CursorView cursor;
	Canvas &canvas;

	SpriteFactory sprite_factory;
	ClothesCatalog clothes_catalog;
	FarmerCatalog farmer_catalog;
	ItemCatalog item_catalog;
	HudCatalog hud_catalog;
	CropCatalog crop_catalog;
	MineralCatalog mineral_catalog;
	EnemyCatalog enemy_catalog;
	AnimalCatalog animal_catalog;
	MapCatalog map_catalog;
	DecorationCatalog decoration_catalog;
	DungeonCatalog dungeon_catalog;

	WorldLayer world;
	NightFilter night;
	HudLayer hud;

	void place_hotbar(const WorldState &state);
	void place_gold_popup(const WorldState &state);
	bool is_harvestable(const MapState &map,
			    const math::Coordinate &tile) const;
	void update_cursor(const WorldState &state);
	// The name of the other player the mouse is over, if any.
	void update_name_tag(const WorldState &state);
	// The name of the world map marker under the mouse.
	void hover_world_map();

	WorldView(const WorldView &) = delete;
	WorldView &operator=(const WorldView &) = delete;

    public:
	WorldView(GameWindow &window, const WindowConfig &config);

	void set_map(const MapState &map);
	// Draws the miniatures of the previews that changed.
	void set_world_map(const WorldMapState &world_map);
	void update(const WorldState &state, uint64_t it);
	void render();

	math::Coordinate tile_at(int screen_x, int screen_y) const;
	// The button of the dialog at a point of the screen, if any.
	std::optional<DialogAnswer> answer_at(int screen_x, int screen_y) const;
	// Set whose claim button is at a point of the screen, if any.
	std::optional<std::string> claim_at(int screen_x, int screen_y) const;
	// The button of the menu at a point of the screen, if any.
	std::optional<MenuOption> option_at(int screen_x, int screen_y) const;
	// The button of the settings at a point of the screen, if any.
	std::optional<SettingsButton> settings_button_at(int screen_x,
							 int screen_y) const;
	// The slot of the open chest at a point of the screen, if any.
	std::optional<ChestSlot> chest_slot_at(int screen_x,
					       int screen_y) const;
	// Whether the OK of the open chest is at a point of the screen.
	bool chest_ok_at(int screen_x, int screen_y) const;

	~WorldView() = default;
};

#endif //__WORLD_VIEW_H__
