#ifndef STARDEW_VALLEY_SOUND_MANAGER_H
#define STARDEW_VALLEY_SOUND_MANAGER_H

#include <SDL2pp/SDL2pp.hh>

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

class SoundManager {
    private:
	SDL2pp::Mixer &mixer;
	std::unordered_map<std::string, SDL2pp::Chunk> sounds;
	std::unordered_map<std::string, SDL2pp::Music> music;
	std::string current_music;
	// Index of the next sound to play for each rotating event.
	std::unordered_map<std::string, std::size_t> next_sound;

	SoundManager(const SoundManager &) = delete;
	SoundManager &operator=(const SoundManager &) = delete;

    public:
	explicit SoundManager(SDL2pp::Mixer &mixer);

	// Reads the sound from disk, if it wasn't loaded yet.
	void load(const std::string &sound);
	// Only for sounds already loaded.
	SDL2pp::Chunk &get(const std::string &sound);
	void load_music(const std::string &track);
	void set_volume(const std::string &sound, int volume);

	void set_effects_volume(int percent);
	void set_music_volume(int percent);

	void play(const std::string &sound, int loops = 0);
	void play_next(const std::string &event,
		       const std::vector<std::string> &sounds);
	void play_music(const std::string &track, int loops = -1);

	~SoundManager() = default;
};

#endif //STARDEW_VALLEY_SOUND_MANAGER_H
