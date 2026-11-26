#ifndef STARDEW_VALLEY_SOUND_RESOURCES_H
#define STARDEW_VALLEY_SOUND_RESOURCES_H
#include "sound_manager.h"

#include <string>
#include <vector>

class SoundResources {
    private:
	std::vector<std::string> character_sheets() const;

	std::vector<std::string> action_sheets() const;

	std::vector<std::string> ambience_sheets() const;

    public:
	SoundResources() = default;

	void init(SoundManager &sounds) const;

	~SoundResources() = default;

	SoundResources(const SoundResources &) = delete;
	SoundResources &operator=(const SoundResources &) = delete;
};

#endif //STARDEW_VALLEY_SOUND_RESOURCES_H
