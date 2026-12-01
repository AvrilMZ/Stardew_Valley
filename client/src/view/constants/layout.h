#ifndef __VIEW_CONSTANTS_LAYOUT_H__
#define __VIEW_CONSTANTS_LAYOUT_H__

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>

#include "client/src/view/constants/sprite_sizes.h"
#include "client/src/view/constants/style.h"
#include "client/src/view/constants/tiles.h"

// Where each part of the screen goes.

namespace Layout
{
// Space between the HUD and the edges of the window.
inline constexpr int SCREEN_MARGIN_PX = 10;

namespace World
{
// How far (in tiles) beyond the view the camera looks for things to draw.
inline constexpr int SEARCH_MARGIN_TILES = 2;
} // namespace World

namespace Mining
{
inline constexpr int ROCK_W_PX = Tiles::PX_PER_TILE;
inline constexpr int ROCK_H_PX = ROCK_W_PX * SpriteSizes::OreRocks::GOLD.h /
				 SpriteSizes::OreRocks::GOLD.w;
inline constexpr int ROCK_OFFSET_X_PX = (Tiles::PX_PER_TILE - ROCK_W_PX) / 2;
} // namespace Mining

namespace Hotbar
{
inline constexpr int SLOT_PX = SpriteSizes::Hud::SLOT_PX;
inline constexpr int GAP_PX = 0;
inline constexpr int ICON_PX = Tiles::PX_PER_TILE;
inline constexpr int QUANTITY_MARGIN_PX = 6;
inline constexpr int STAR_PX = HudStyle::QUALITY_STAR_PX * Tiles::SCALE;
inline constexpr int STAR_MARGIN_PX = 6;
} // namespace Hotbar

namespace Clock
{
inline constexpr int DAY_START_MINUTES = 6 * 60;
inline constexpr int DAY_LENGTH_MINUTES = 20 * 60;
inline constexpr double HAND_START_DEG = 180.0;
inline constexpr double HAND_SWEEP_DEG = 180.0;
} // namespace Clock

namespace Vitals
{
inline constexpr int BAR_GAP_PX = 6;
inline constexpr int BAR_W = SpriteSizes::Hud::HEALTH_BAR.w * Tiles::SCALE;
inline constexpr int BAR_H = SpriteSizes::Hud::HEALTH_BAR.h * Tiles::SCALE;
} // namespace Vitals

namespace Chat
{
inline constexpr int WIDTH_PX = 640;
inline constexpr int PADDING_PX = 12;
inline constexpr int LINE_GAP_PX = 0;
inline constexpr int LINE_HEIGHT_PX = HudStyle::CHAT_FONT_PX + LINE_GAP_PX;
inline const std::string EMPTY_INPUT = "|";
// How long a message stays on screen while the chat is closed.
inline constexpr std::chrono::milliseconds MESSAGE_VISIBLE{ 5000 };
} // namespace Chat

namespace Modal
{
// Space between the edge of the panel and the text: the border plus a gap.
inline constexpr int PADDING_PX = HudStyle::BORDER_PX + 16;
inline constexpr int LINE_GAP_PX = 8;
inline constexpr int BUTTON_PX = 16 * Tiles::SCALE;
inline constexpr int BUTTON_GAP_PX = 24;
} // namespace Modal

namespace Community
{
// Space between the edge of the panel and the text: the border plus a gap.
inline constexpr int PADDING_PX = HudStyle::BORDER_PX + 16;
// Between the title and the first set.
inline constexpr int TITLE_GAP_PX = 16;
// Between one set and the next one.
inline constexpr int ROW_GAP_PX = 12;
// Between the name of a set and its state.
inline constexpr int COLUMN_GAP_PX = 48;
// The panel doesn't get narrower than this (it fits in a 960 px window), so
// it keeps its size when a claim button shows up or goes away.
inline constexpr int MIN_CONTENT_WIDTH_PX = 876;
// Each item a set asks for: a slot with the icon, and the progress next to
// it. Smaller than the hotbar, so the five sets fit in the window.
inline constexpr int CELL_PX = 48;
inline constexpr int ICON_PX = 2 * Tiles::TILE_PX;
// Between the name of the set and its items.
inline constexpr int ITEMS_GAP_PX = 6;
// Between a slot and its progress.
inline constexpr int PROGRESS_GAP_PX = 6;
// Between one item and the next one.
inline constexpr int ITEM_GAP_PX = 24;
// Quality asked (bottom left) and tick when done (top right), in the corners
// of the slot. Twice the size of their sprites.
inline constexpr int STAR_PX = 2 * HudStyle::QUALITY_STAR_PX;
inline constexpr int CHECK_W_PX = 2 * SpriteSizes::Hud::CHECK.w;
inline constexpr int CHECK_H_PX = 2 * SpriteSizes::Hud::CHECK.h;
inline constexpr int MARK_MARGIN_PX = 2;
// Claim button: at the end of the line of items, as tall as the slots.
// Space between the button and the last item, and between its border and
// the text.
inline constexpr int CLAIM_GAP_PX = 24;
inline constexpr int BUTTON_PAD_X_PX = 20;
} // namespace Community

// "+N" with a coin that rises over the player when they get gold.
namespace GoldPopup
{
inline constexpr int COIN_PX = SpriteSizes::Coin::FRAME.w * Tiles::SCALE;
// Between the coin and the number.
inline constexpr int GAP_PX = 2;
inline constexpr int HEAD_GAP_PX = 4;
inline constexpr int RISE_PX = 48;
inline constexpr uint64_t DURATION_MS = 1200;
} // namespace GoldPopup

// Name of the player the mouse is over, above their head.
namespace NameTag
{
// Between the head of the player and the name.
inline constexpr int HEAD_GAP_PX = 4;
} // namespace NameTag

// Pause menu: a title over a column of buttons, centered on the screen.
namespace Menu
{
// Space between the edge of the panel and its content: the border plus a gap.
inline constexpr int PADDING_PX = HudStyle::BORDER_PX + 16;
// One button per MenuOption.
inline constexpr std::size_t BUTTON_COUNT = 3;
inline constexpr int BUTTON_W_PX = 420;
inline constexpr int BUTTON_H_PX = 72;
// Between the title and the first button, and between buttons.
inline constexpr int GAP_PX = 16;
} // namespace Menu

// Settings: a title over one row per volume, "Music  [-] 80% [+]",
// and the OK button below, centered on the screen.
namespace Settings
{
inline constexpr int PADDING_PX = HudStyle::BORDER_PX + 16;
// Music and Sound.
inline constexpr std::size_t ROW_COUNT = 2;
inline constexpr int ROW_H_PX = 72;
// Space for the name of the row and for "100%".
inline constexpr int LABEL_W_PX = 200;
inline constexpr int VALUE_W_PX = 120;
// The - and + buttons are as big as the OK one.
inline constexpr int BUTTON_PX = Modal::BUTTON_PX;
// Between the title, the rows and the OK button.
inline constexpr int GAP_PX = 16;
// How much each - and + press changes a volume.
inline constexpr int STEP_PERCENT = 10;
} // namespace Settings

// Open chest: its slots in a grid, and the player's inventory below.
namespace Chest
{
inline constexpr int PADDING_PX = HudStyle::BORDER_PX + 16;
inline constexpr int SLOT_PX = Hotbar::SLOT_PX;
inline constexpr int COLUMNS = 10;
// Between the chest and the inventory.
inline constexpr int GAP_PX = 16;
// Right of the inventory, as big as the OK of the dialogs.
inline constexpr int OK_PX = Modal::BUTTON_PX;
} // namespace Chest

} // namespace Layout

#endif // __VIEW_CONSTANTS_LAYOUT_H__
