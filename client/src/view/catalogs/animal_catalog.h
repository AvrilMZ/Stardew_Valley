#ifndef __ANIMAL_CATALOG_H__
#define __ANIMAL_CATALOG_H__

#include <string>
#include "client/src/view/SDL/sprite.h"
#include "client/src/view/SDL/sprite_factory.h"
#include "common/direction.h"

class AnimalCatalog {
    private:
	SpriteFactory &factory;

	AnimalCatalog(const AnimalCatalog &) = delete;
	AnimalCatalog &operator=(const AnimalCatalog &) = delete;

    public:
	explicit AnimalCatalog(SpriteFactory &factory);

	// The empty speech bubble over the animals ready to be picked up.
	Sprite bubble() const;
	bool has_species(const std::string &species) const;
	bool is_flipped(const std::string &species,
			common::Direction dir) const;
	Sprite frame(const std::string &species, common::Direction dir,
		     int column) const;

	~AnimalCatalog() = default;
};

#endif // __ANIMAL_CATALOG_H__
