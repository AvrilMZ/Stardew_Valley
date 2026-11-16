#ifndef __LOBBY_CHARACTER_UTILS_H__
#define __LOBBY_CHARACTER_UTILS_H__

#include <QRect>
#include <QColor>
#include <QString>
#include <QPixmap>
#include <QPoint>

enum CustomType { NONE, FARMER_BASE, HAIR, SHIRTS, PANTS, HATS, ACCESSORIES };

enum class FarmerBaseType { NONE, BODY, ARMS };

struct CharacterAppearance {
	QRect base = QRect(0, 0, 16, 32);
	QRect arms = QRect(96, 0, 16, 32);
	QRect hair = QRect(0, 0, 16, 12);
	QRect shirt = QRect(0, 0, 8, 8);
	QRect pants = QRect(0, 0, 16, 32);
	QRect hats;
	QRect accessories;
	QColor hairColor = QColor(80, 45, 25);
};

struct SpriteAsset {
	CustomType type;
	QString path;
	QPixmap pixmap;
};

struct CroppedSprite {
	CustomType type;
	FarmerBaseType base_type = FarmerBaseType::NONE;
	QRect sourceRect;
	QPoint destination;
};

struct SpriteOption {
	CroppedSprite down;
	CroppedSprite up;
	CroppedSprite left;
	CroppedSprite right;
};

#endif // __LOBBY_CHARACTER_UTILS_H__
