#ifndef __HUD_STYLE_H__
#define __HUD_STYLE_H__

#include <string>

#include <SDL2pp/SDL2pp.hh>

// Colors and font for the HUD.

inline const SDL2pp::Color HUD_FRAME(121, 72, 38);
inline const SDL2pp::Color HUD_FRAME_EDGE(82, 46, 22);
inline const SDL2pp::Color HUD_FILL(240, 206, 150);
inline const SDL2pp::Color HUD_FILL_SHADOW(206, 162, 104);
inline const SDL2pp::Color HUD_SELECTED(220, 40, 40);
inline const SDL2pp::Color HUD_TEXT(86, 22, 12);
inline const SDL2pp::Color HUD_BAR_EMPTY(60, 35, 20);
inline const SDL2pp::Color HUD_HEALTH(200, 40, 40);
inline const SDL2pp::Color HUD_ENERGY(90, 180, 60);

inline const std::string HUD_FONT = "fonts/PressStart2P-Regular.ttf";

inline constexpr int HUD_FONT_PX = 16;

#endif // __HUD_STYLE_H__
