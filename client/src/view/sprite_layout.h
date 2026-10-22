#ifndef __SPRITE_LAYOUT_H__
#define __SPRITE_LAYOUT_H__

#define FARMER_SHEET "farmer/farmer_base.png"

struct SpriteLayout {
	int frame_w = 16;
	int frame_h = 32;
	int x_offset = 0;
	int y_offset = 0;
	int arms_offset = 96;
	int scale = 3;
};

#endif //__SPRITE_LAYOUT_H__
