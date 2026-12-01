#include "menu_state.h"

MenuState::MenuState()
	: opened(false)
{
}

bool MenuState::is_open() const
{
	return opened;
}

void MenuState::open()
{
	opened = true;
}

void MenuState::close()
{
	opened = false;
}
