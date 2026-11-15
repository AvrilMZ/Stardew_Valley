#ifndef CUSTOMIZATION_APPEARANCE_H
#define CUSTOMIZATION_APPEARANCE_H

#include "accessory.h"
#include "color.h"
#include "hair.h"
#include "hat.h"
#include "pants.h"
#include "shirt.h"

namespace Customization
{

struct Appearance {
	Hair hair;
	Shirt shirt;
	Pants pants;
	Accessory accessory;
	Hat hat;
	Color hair_color;
};

} // Customization

#endif // CUSTOMIZATION_APPEARANCE_H
