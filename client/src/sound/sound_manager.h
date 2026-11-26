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
	// Preloads a background track, so it isn't read during the game loop.
	void load_music(const std::string &track);
	// 0 is silent and 128 is full volume (MIX_MAX_VOLUME).
	void set_volume(const std::string &sound, int volume);

	// Plays a loaded sound on the first free channel.
	void play(const std::string &sound, int loops = 0);
	// Plays the next sound of a group, cycling through it per event.
	void play_next(const std::string &event,
		       const std::vector<std::string> &sounds);
	// Loops a background track until another one replaces it.
	void play_music(const std::string &track, int loops = -1);

	~SoundManager() = default;
};

#endif //STARDEW_VALLEY_SOUND_MANAGER_H
