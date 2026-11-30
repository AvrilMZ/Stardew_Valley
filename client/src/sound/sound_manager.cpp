#include "sound_manager.h"

#include <stdexcept>

#include "common/asset_paths.h"

SoundManager::SoundManager(SDL2pp::Mixer &mixer)
	: mixer(mixer)
{
}

void SoundManager::load(const std::string &sound)
{
	if (sounds.find(sound) != sounds.end()) {
		return;
	}
	sounds.try_emplace(sound, AssetPaths::getAssetsPath(sound));
}

void SoundManager::set_volume(const std::string &sound, int volume)
{
	get(sound).SetVolume(volume);
}

void SoundManager::set_effects_volume(int percent)
{
	mixer.SetVolume(-1, percent * MIX_MAX_VOLUME / 100);
}

void SoundManager::set_music_volume(int percent)
{
	mixer.SetMusicVolume(percent * MIX_MAX_VOLUME / 100);
}

void SoundManager::load_music(const std::string &track)
{
	if (music.find(track) == music.end()) {
		music.try_emplace(track, AssetPaths::getAssetsPath(track));
	}
}

SDL2pp::Chunk &SoundManager::get(const std::string &sound)
{
	auto it = sounds.find(sound);
	if (it == sounds.end()) {
		throw std::runtime_error("Sound not loaded: " + sound);
	}
	return it->second;
}

void SoundManager::play(const std::string &sound, int loops)
{
	try {
		mixer.PlayChannel(-1, get(sound), loops);
	} catch (const SDL2pp::Exception &) {
		// Every channel is busy: skip this sound instead of crashing.
	}
}

void SoundManager::play_next(const std::string &event,
			     const std::vector<std::string> &sounds)
{
	if (sounds.empty()) {
		return;
	}
	std::size_t &index = next_sound[event];
	play(sounds.at(index));
	index = (index + 1) % sounds.size();
}

void SoundManager::play_music(const std::string &track, int loops)
{
	if (track == current_music) {
		return;
	}
	auto it = music.find(track);
	if (it == music.end()) {
		it = music.try_emplace(track, AssetPaths::getAssetsPath(track))
			     .first;
	}
	mixer.PlayMusic(it->second, loops);
	current_music = track;
}
