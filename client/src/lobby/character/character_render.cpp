#include "character_render.h"
#include <QPainter>
CharacterRender::CharacterRender(const CharacterOptions &options)
	: options(options)
{
}

QPixmap CharacterRender::render(const CharacterAppearance &appearance) const
{
	QPixmap base = options.getSprite(FARMER_BASE, appearance.base.x(),
					 appearance.base.y(),
					 appearance.base.width(),
					 appearance.base.height());
	QPixmap result(base.size());
	result.fill(Qt::transparent);

	QPainter painter(&result);
	painter.drawPixmap(0, 0, base);

	QPixmap arms = options.getSprite(FARMER_BASE, appearance.arms.x(),
					 appearance.arms.y(),
					 appearance.arms.width(),
					 appearance.arms.height());
	painter.drawPixmap(0, 0, arms);

	QPixmap pants = options.getSprite(PANTS, appearance.pants.x(),
					  appearance.pants.y(),
					  appearance.pants.width(),
					  appearance.pants.height());
	painter.drawPixmap(0, 0, pants);

	QPixmap shirt = options.getSprite(SHIRTS, appearance.shirt.x(),
					  appearance.shirt.y(),
					  appearance.shirt.width(),
					  appearance.shirt.height());
	painter.drawPixmap(4, 15, shirt);

	QPixmap hair = options.getSprite(HAIR, appearance.hair.x(),
					 appearance.hair.y(),
					 appearance.hair.width(),
					 appearance.hair.height());
	hair = options.colorizeHair(hair, appearance.hairColor);
	if (appearance.hair.x() < 128) {
		painter.drawPixmap(0, 1, hair);
	} else {
		painter.drawPixmap(0, 0, hair);
	}

	if (appearance.hats.isValid()) {
		QPixmap hats = options.getSprite(HATS, appearance.hats.x(),
						 appearance.hats.y(),
						 appearance.hats.width(),
						 appearance.hats.height());
		QRect hatRect(0, 0, 16, 12);
		painter.drawPixmap(hatRect, hats);
	}
	if (appearance.accessories.isValid()) {
		QPixmap accessories = options.getSprite(
			ACCESSORIES, appearance.accessories.x(),
			appearance.accessories.y(),
			appearance.accessories.width(),
			appearance.accessories.height());
		painter.drawPixmap(0, 2, accessories);
	}
	return result;
}
