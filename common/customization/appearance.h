#ifndef CUSTOMIZATION_APPEARANCE_H
#define CUSTOMIZATION_APPEARANCE_H

#include "accessory.h"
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
};

} // Customization

#endif // CUSTOMIZATION_APPEARANCE_H
