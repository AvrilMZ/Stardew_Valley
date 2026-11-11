#ifndef __FARMER_CATALOG_H__
#define __FARMER_CATALOG_H__

#include <map>

#include "common/direction.h"
#include "client/src/view/SDL/sprite_factory.h"

// Sprite catalog for the farmer.
class FarmerCatalog {
    private:
	SpriteFactory &factory;
	const std::map<Direction, int> DIRECTION_TO_ROW;

	FarmerCatalog(const FarmerCatalog &) = delete;
	FarmerCatalog &operator=(const FarmerCatalog &) = delete;

    public:
	explicit FarmerCatalog(SpriteFactory &sprites);

	Sprite body(int column, Direction dir) const;
	Sprite arms(int column, Direction dir) const;

	~FarmerCatalog() = default;
};

#endif // __FARMER_CATALOG_H__
