#ifndef __WINDOW_CONFIG_H__
#define __WINDOW_CONFIG_H__

#include <string>

struct WindowConfig {
	int width = 960;
	int height = 640;
	bool fullscreen = false;
	std::string title = "Stardew Valley";
};

#endif // __WINDOW_CONFIG_H__
