#include "options_panel.h"
#include "asset_path.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QLayoutItem>
#include <QIcon>
#include <QSize>
#include <QToolButton>
#include <QSizePolicy>
#include <QString>

#define SPRITE_WIDTH 16
#define SPRITE_HEIGHT 16
#define BUTTON_SIZE_ICON 48
#define MIN_WIDTH 180
#define MIN_HEIGHT 90
#define CABIN_WIDTH 80
#define CABIN_HEIGHT 112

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
	tile.spriteWidth = width;
	tile.spriteHeight = height;
	QPixmap sprite = tileset.copy(x, y, width, height);
	spriteAdded(tile, sprite);
	addTileOption(type, sprite, tile);
}

void OptionsPanel::addTileOption(const QString &name, const QPixmap &sprite,
				 const Tile &tile)
{
	auto *button = new QToolButton(this);
	button->setText(name);
	button->setIcon(QIcon(sprite.scaled(BUTTON_SIZE_ICON, BUTTON_SIZE_ICON,
					    Qt::KeepAspectRatio,
					    Qt::FastTransformation)));
	button->setIconSize(QSize(BUTTON_SIZE_ICON, BUTTON_SIZE_ICON));
	button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
	button->setMinimumSize(MIN_WIDTH, MIN_HEIGHT);
	button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	button->setCursor(Qt::PointingHandCursor);
	button->setToolTip(name);
	// clang-format off
	button->setStyleSheet(R"(
		QToolButton {
			background-color: #454545;
			color: #F2E8D5;
			border: 1px solid #66605A;
			border-radius: 6px;
			padding: 6px;
			margin: 3px;
			font-size: 11px;
		}
	)");
		// clang-format on
		optionsLayout->addWidget(button);
	connect(button, &QToolButton::clicked, this,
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
	createTile("Camino horizontal", ground, TilesetType::FarmGround,
		   GroundType::Road, TileLayer::Ground, 16, 176, SPRITE_WIDTH,
		   SPRITE_HEIGHT);
	createTile("Camino vertical", ground, TilesetType::FarmGround,
		   GroundType::Road, TileLayer::Ground, 64, 192, SPRITE_WIDTH,
		   SPRITE_HEIGHT);
	createTile("Agua", tileset_ground, TilesetType::FarmEnvironment,
		   GroundType::Water, TileLayer::Ground, 0, 160, SPRITE_WIDTH,
		   SPRITE_HEIGHT);
	createTile("Punta superior izquierda", ground, TilesetType::FarmGround,
		   GroundType::Ground, TileLayer::Overlay, 128, 0, SPRITE_WIDTH,
		   SPRITE_HEIGHT);
	createTile("Punta superior derecha", ground, TilesetType::FarmGround,
		   GroundType::Ground, TileLayer::Overlay, 144, 0, SPRITE_WIDTH,
		   SPRITE_HEIGHT);
	createTile("Punta inferior izquierda", ground, TilesetType::FarmGround,
		   GroundType::Ground, TileLayer::Overlay, 128, 16,
		   SPRITE_WIDTH, SPRITE_HEIGHT);
	createTile("Punta inferior derecha", ground, TilesetType::FarmGround,
		   GroundType::Ground, TileLayer::Overlay, 144, 16,
		   SPRITE_WIDTH, SPRITE_HEIGHT);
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
	createTile("Esquina superior izquierda", ground,
		   TilesetType::FarmGround, GroundType::Ground,
		   TileLayer::Overlay, 128, 32, SPRITE_WIDTH, SPRITE_HEIGHT);
	createTile("Esquina superior derecha", ground, TilesetType::FarmGround,
		   GroundType::Ground, TileLayer::Overlay, 160, 32,
		   SPRITE_WIDTH, SPRITE_HEIGHT);
	createTile("Esquina inferior izquierda", ground,
		   TilesetType::FarmGround, GroundType::Ground,
		   TileLayer::Overlay, 128, 64, SPRITE_WIDTH, SPRITE_HEIGHT);
	createTile("Esquina inferior derecha", ground, TilesetType::FarmGround,
		   GroundType::Ground, TileLayer::Overlay, 160, 64,
		   SPRITE_WIDTH, SPRITE_HEIGHT);
}

void OptionsPanel::showFarmObjectOptions()
{
}

void OptionsPanel::showFarmStructsOptions()
{
	const QPixmap &cabins = assetsManager.getPixMap(
		AssetPaths::Farm::Environment::TilesetsCabins);
	int num_cabin = 1;
	for (int i = 0; i < 240; i += 80) {
		for (int j = 0; j < 784; j += 112) {
			createTile(QString("Cabaña %1").arg(num_cabin), cabins,
				   TilesetType::Cabins, GroundType::Ground,
				   TileLayer::Entity, i, j, CABIN_WIDTH,
				   CABIN_HEIGHT);
			num_cabin++;
		}
	}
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
			showFarmStructsOptions();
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
