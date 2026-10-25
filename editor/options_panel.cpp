#include "options_panel.h"
#include "asset_path.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QLayoutItem>
#include <QIcon>
#include <QSize>

#define SPRITE_WIDTH 16
#define SPRITE_HEIGHT 16
#define BUTTON_ICON 48
#define BUTTON_HEIGHT 60

OptionsPanel::OptionsPanel(AssetsManager &assetsManager, QWidget *parent)
	: QWidget(parent)
	, assetsManager(assetsManager)
{
	optionsLayout = new QVBoxLayout(this);
	optionsLayout->setSizeConstraint(QLayout::SetMinimumSize);
}

void OptionsPanel::createTile(const QString &type, const QPixmap &tileset,
			      TilesetType tilesetType, GroundType groundType,
			      TileLayer layer, int x, int y, int width,
			      int height)
{
	Tile tile;
	tile.tileset = tilesetType;
	tile.ground = groundType;
	tile.layer = layer;
	tile.spriteX = x;
	tile.spriteY = y;
	QPixmap sprite = tileset.copy(x, y, width, height);
	spriteAdded(tile, sprite);
	addTileOption(type, sprite, tile);
}

void OptionsPanel::addTileOption(const QString &name, const QPixmap &sprite,
				 const Tile &tile)
{
	auto *button = new QPushButton(name, this);
	button->setIcon(QIcon(sprite.scaled(48, 48, Qt::KeepAspectRatio,
					    Qt::FastTransformation)));
	button->setIconSize(QSize(BUTTON_ICON, BUTTON_ICON));
	button->setMinimumHeight(BUTTON_HEIGHT);
	optionsLayout->addWidget(button);
	connect(button, &QPushButton::clicked, this,
		[this, tile]() { emit tileSelected(tile); });
}

void OptionsPanel::showFarmGroundOptions()
{
	const QPixmap &tileset_ground = assetsManager.getPixMap(
		AssetPaths::Farm::Environment::Enviroment);
	const QPixmap &ground =
		assetsManager.getPixMap(AssetPaths::Farm::Environment::Ground);
	createTile("Hierba", ground, TilesetType::FarmGround, GroundType::Grass,
		   TileLayer::Ground, 32, 32, SPRITE_WIDTH, SPRITE_HEIGHT);
	createTile("Tierra", ground, TilesetType::FarmGround,
		   GroundType::Ground, TileLayer::Ground, 32, 16, SPRITE_WIDTH,
		   SPRITE_HEIGHT);
	createTile("Borde horizontal superior", ground, TilesetType::FarmGround,
		   GroundType::Ground, TileLayer::Overlay, 144, 32,
		   SPRITE_WIDTH, SPRITE_HEIGHT);
	createTile("Borde horizontal inferior", ground, TilesetType::FarmGround,
		   GroundType::Ground, TileLayer::Overlay, 144, 64,
		   SPRITE_WIDTH, SPRITE_HEIGHT);
	createTile("Borde vertical izquierdo", ground, TilesetType::FarmGround,
		   GroundType::Ground, TileLayer::Overlay, 128, 48,
		   SPRITE_WIDTH, SPRITE_HEIGHT);
	createTile("Borde vertical derecho", ground, TilesetType::FarmGround,
		   GroundType::Ground, TileLayer::Overlay, 160, 48,
		   SPRITE_WIDTH, SPRITE_HEIGHT);
	createTile("Borde esquina superior izquierda", ground,
		   TilesetType::FarmGround, GroundType::Ground,
		   TileLayer::Overlay, 128, 32, SPRITE_WIDTH, SPRITE_HEIGHT);
	createTile("Borde esquina superior derecha", ground,
		   TilesetType::FarmGround, GroundType::Ground,
		   TileLayer::Overlay, 160, 32, SPRITE_WIDTH, SPRITE_HEIGHT);
	createTile("Borde esquina inferior izquierda", ground,
		   TilesetType::FarmGround, GroundType::Ground,
		   TileLayer::Overlay, 128, 64, SPRITE_WIDTH, SPRITE_HEIGHT);
	createTile("Borde esquina inferior derecha", ground,
		   TilesetType::FarmGround, GroundType::Ground,
		   TileLayer::Overlay, 160, 64, SPRITE_WIDTH, SPRITE_HEIGHT);
	createTile("Camino horizontal", ground, TilesetType::FarmGround,
		   GroundType::Road, TileLayer::Ground, 16, 176, SPRITE_WIDTH,
		   SPRITE_HEIGHT);
	createTile("Camino vertical", ground, TilesetType::FarmGround,
		   GroundType::Road, TileLayer::Ground, 64, 192, SPRITE_WIDTH,
		   SPRITE_HEIGHT);
	createTile("Agua", tileset_ground, TilesetType::FarmEnvironment,
		   GroundType::Water, TileLayer::Ground, 0, 160, SPRITE_WIDTH,
		   SPRITE_HEIGHT);
}

void OptionsPanel::showFarmObjectOptions()
{
}

void OptionsPanel::showCategoryOptions(MapType type, const QString &category)
{
	clear();
	optionsLayout->addWidget(new QLabel(category, this));
	switch (type) {
	case MapType::Farm:
		if (category == "Terreno") {
			showFarmGroundOptions();
		} else if (category == "Objetos") {
			// cultivos, arbustos, arboles

		} else if (category == "Estructuras") {
			// cabañas, casas, etc

		} else {
			// decoracion
		}
		break;
	case MapType::HomeInterior:
		// pisos y paredes, objetos, decoracion
		break;
	case MapType::Town:
		// terreno, estructuras, objetos, decoracion
		break;
	case MapType::Cavern:
		// pisos y paredes, trampas, minerales, objetos, entradas y salidas
		break;
	default:
		break;
	}
	optionsLayout->addStretch();
}

void OptionsPanel::showCategories(const QStringList &categories)
{
	clear();
	optionsLayout->addWidget(new QLabel("Categorías", this));
	for (const QString &category : categories) {
		auto *button = new QPushButton(category, this);
		optionsLayout->addWidget(button);
		connect(button, &QPushButton::clicked, this,
			[this, category]() {
				emit categorySelected(category);
			});
	}
	optionsLayout->addStretch();
}

void OptionsPanel::clear()
{
	while (QLayoutItem *item = optionsLayout->takeAt(0)) {
		if (QWidget *widget = item->widget()) {
			delete widget;
		}
		delete item;
	}
}
