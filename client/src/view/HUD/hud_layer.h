#ifndef __HUD_LAYER_H__
#define __HUD_LAYER_H__

#include <cstdint>
#include <optional>
#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/view/HUD/overlay/chat_view.h"
#include "client/src/view/HUD/overlay/clock_view.h"
#include "client/src/view/HUD/panels/community_view.h"
#include "client/src/view/HUD/panels/menu_view.h"
#include "client/src/view/HUD/overlay/gold_popup_view.h"
#include "client/src/view/HUD/overlay/name_tag_view.h"
#include "client/src/view/HUD/overlay/gold_view.h"
#include "client/src/view/HUD/overlay/hotbar_view.h"
#include "client/src/view/HUD/panels/modal_view.h"
#include "client/src/view/HUD/panels/chest_view.h"
#include "client/src/view/HUD/panels/settings_view.h"
#include "client/src/view/HUD/overlay/vitals_view.h"
#include "client/src/model/world_state.h"
#include "client/src/view/SDL/canvas.h"
#include "client/src/view/SDL/font_manager.h"
#include "client/src/view/catalogs/enemy_catalog.h"
#include "client/src/view/catalogs/hud_catalog.h"
#include "client/src/view/catalogs/item_catalog.h"

// Everything drawn over the world, in screen coordinates. Each widget is
// updated with the state and then drawn, in the order they are listed.
class HudLayer {
    private:
	HotbarView hotbar;
	ClockView clock;
	GoldView gold;
	VitalsView vitals;
	ChatView chat;
	GoldPopupView gold_popup;
	NameTagView name_tag;
	CommunityView community;
	MenuView menu;
	// Opened from the menu, in its place.
	SettingsView settings;
	ChestView chest;
	// Last: drawn over every other widget, the menu included.
	ModalView modal;

	HudLayer(const HudLayer &) = delete;
	HudLayer &operator=(const HudLayer &) = delete;

    public:
	HudLayer(Canvas &canvas, FontManager &fonts, const ItemCatalog &items,
		 const HudCatalog &hud, const EnemyCatalog &enemies);

	void update(const WorldState &state, const SDL2pp::Point &screen,
		    uint64_t it);
	// Moves the hotbar to the top while the player is behind it. Goes after
	// update, which sets the size of the screen.
	void place_hotbar(int player_feet_on_screen);
	// Puts the gold popup over the head of the local player.
	void place_gold_popup(const SDL2pp::Point &player_head_on_screen);
	// Shows the name of the player the mouse is over, above their head.
	void show_name_tag(const std::string &name,
			   const SDL2pp::Point &head_on_screen);
	void hide_name_tag();
	// The button of the dialog at a point of the screen, if any.
	std::optional<DialogAnswer> answer_at(int x, int y) const;
	// Set whose claim button is at a point of the screen, if any.
	std::optional<std::string> claim_at(int x, int y) const;
	// The button of the menu at a point of the screen, if any.
	std::optional<MenuOption> option_at(int x, int y) const;
	// The button of the settings at a point of the screen, if any.
	std::optional<SettingsButton> settings_button_at(int x, int y) const;
	// The slot of the open chest at a point of the screen, if any.
	std::optional<ChestSlot> chest_slot_at(int x, int y) const;
	// Whether the OK of the open chest is at a point of the screen.
	bool chest_ok_at(int x, int y) const;
	void draw();

	~HudLayer() = default;
};

#endif // __HUD_LAYER_H__
