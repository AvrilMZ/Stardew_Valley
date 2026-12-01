#ifndef __VIEW_CONSTANTS_STYLE_H__
#define __VIEW_CONSTANTS_STYLE_H__

#include <array>
#include <cstdint>
#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/view/constants/sprite_sizes.h"
#include "client/src/view/constants/tiles.h"

// Font, colors and frame of the HUD, and colors of the world.

namespace HudStyle
{
// Pixel font: crisp only at multiples of 16 px. At 48, each pixel of the font
// is as big as a pixel of the HUD sprites (Tiles::SCALE).
inline const std::string FONT = "fonts/m5x7/m5x7.ttf";
inline const std::string CHAT_FONT = "fonts/pixel_operator/pixeloperator.ttf";
inline constexpr int FONT_PX = 48;
inline constexpr int CHAT_FONT_PX = 28;
inline constexpr int QUALITY_STAR_PX = 8;

// Day 1 of every season is a Monday, like in the original game.
inline const std::array<std::string, 7> WEEKDAYS = { "Mon.", "Tue.", "Wed.",
						     "Thu.", "Fri.", "Sat.",
						     "Sun." };
// Every month lasts 4 weeks, so it always starts on a Monday.
inline constexpr uint32_t DAYS_PER_MONTH = 28;

inline const SDL2pp::Color TEXT(86, 22, 12);
inline const SDL2pp::Color CHAT_TEXT(230, 230, 210);
// Messages that confirm something went well, like a copied code.
inline const SDL2pp::Color SUCCESS_TEXT(40, 130, 40);
inline const SDL2pp::Color HEALTH(200, 40, 40);
inline const SDL2pp::Color ENERGY(90, 180, 60);

inline const SDL2pp::Color QUANTITY_TEXT(255, 250, 235);
inline const SDL2pp::Color QUANTITY_OUTLINE(40, 16, 6);
inline constexpr int QUANTITY_OUTLINE_PX = 2;
inline constexpr int QUANTITY_FONT_PX = 32;

inline const SDL2pp::Color GOLD_GAIN(255, 214, 70);
// Items of the community center that were not donated yet.
inline const SDL2pp::Color MISSING_ITEM(90, 90, 90);

inline constexpr int BORDER_PX =
	SpriteSizes::Hud::PANEL_BORDER_PX * Tiles::SCALE;
} // namespace HudStyle

namespace SleepStyle
{
inline const SDL2pp::Color BACKGROUND(0, 0, 0);
// Over the world while waiting; the new day goes all black.
inline constexpr uint8_t WAITING_ALPHA = 200;
inline constexpr uint8_t BLACK_ALPHA = 255;
// Parts of the new day fade, from 0 to 1: it gets black until FADE_IN_END,
// stays black until FADE_OUT_START, and then the world shows again.
inline constexpr double FADE_IN_END = 0.4;
inline constexpr double FADE_OUT_START = 0.6;
} // namespace SleepStyle

namespace WorldStyle
{
inline const SDL2pp::Color BACKGROUND(0, 0, 0);
// Night: a dark blue over the world, from dusk to full night.
inline const SDL2pp::Color NIGHT_COLOR(10, 10, 50);
inline constexpr int NIGHT_MAX_ALPHA = 140;
inline constexpr int DUSK_START_HOUR = 18;
inline constexpr int NIGHT_FULL_HOUR = 22;
inline constexpr int DAY_START_HOUR = 6;
} // namespace WorldStyle

#endif // __VIEW_CONSTANTS_STYLE_H__
