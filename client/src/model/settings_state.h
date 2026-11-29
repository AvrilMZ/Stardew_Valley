#ifndef __SETTINGS_STATE_H__
#define __SETTINGS_STATE_H__

// Settings screen, opened from the menu: music and sound volumes.
class SettingsState {
    private:
	bool opened;
	int music_percent;
	int effects_percent;

	SettingsState(const SettingsState &) = delete;
	SettingsState &operator=(const SettingsState &) = delete;

    public:
	SettingsState();

	bool is_open() const;
	void open();
	void close();

	int music() const;
	int effects() const;
	void change_music(int delta);
	void change_effects(int delta);

	~SettingsState() = default;
};

#endif // __SETTINGS_STATE_H__
