#ifndef __MENU_STATE_H__
#define __MENU_STATE_H__

// Buttons of the pause menu, in the order they are drawn.
enum class MenuOption { SETTINGS, MULTIPLAYER_CODE, EXIT };

// Pause menu opened with Esc.
class MenuState {
    private:
	bool opened;

	MenuState(const MenuState &) = delete;
	MenuState &operator=(const MenuState &) = delete;

    public:
	MenuState();

	bool is_open() const;
	void open();
	void close();

	~MenuState() = default;
};

#endif // __MENU_STATE_H__
