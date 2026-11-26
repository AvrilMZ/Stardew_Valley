#ifndef __CROP_CATALOG_H__
#define __CROP_CATALOG_H__

#include <cstdint>
#include <string>

#include "client/src/view/SDL/sprite.h"
#include "client/src/view/SDL/sprite_factory.h"

// Sprite catalog for tilled soil and for crops.
class CropCatalog {
    private:
	SpriteFactory &factory;

	CropCatalog(const CropCatalog &) = delete;
	CropCatalog &operator=(const CropCatalog &) = delete;

    public:
	explicit CropCatalog(SpriteFactory &factory);

	Sprite soil(bool watered) const;
	bool has_crop(const std::string &crop_id) const;
	Sprite crop(const std::string &crop_id, uint8_t stage) const;
	Sprite water_drop(int frame) const;

	~CropCatalog() = default;
};

#endif // __CROP_CATALOG_H__
