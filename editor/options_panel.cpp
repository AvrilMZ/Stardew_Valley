#include "options_panel.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QLayoutItem>
#include <QIcon>
#include <QSize>
#include <QToolButton>
#include <QSizePolicy>
#include <QString>
#include <vector>

OptionsPanel::OptionsPanel(SpriteSheet &sheet, QWidget *parent)
	: QWidget(parent)
	, sheet(sheet)
{
	optionsLayout = new QVBoxLayout(this);
	optionsLayout->setSizeConstraint(QLayout::SetMinimumSize);
}

void OptionsPanel::addTileOption(const TileOption &option)
{
	const QPixmap *sprite = sheet.getSprite(option.tile);
	if (sprite == nullptr) {
		return;
	}
	auto *button = new QToolButton(this);
	button->setText(option.name);
	button->setIcon(QIcon(sprite->scaled(BUTTON_SIZE_ICON, BUTTON_SIZE_ICON,
					     Qt::KeepAspectRatio,
					     Qt::FastTransformation)));
	button->setIconSize(QSize(BUTTON_SIZE_ICON, BUTTON_SIZE_ICON));
	button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
	button->setMinimumSize(MIN_WIDTH, MIN_HEIGHT);
	button->setToolTip(option.name);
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
	connect(button, &QToolButton::clicked, this, [this, option]() {
		if (option.category == TileCategory::NPC) {
			emit npcSelected(option.tile, option.npc);
		} else {
			emit tileSelected(option.tile, option.entityType,
					  option.portalType);
		}
	});
}

void OptionsPanel::showTileOptions(const std::vector<TileOption> &options)
{
	clear();
	auto *backButton = new QPushButton("Volver", this);
	optionsLayout->addWidget(backButton);
	connect(backButton, &QPushButton::clicked, this,
		&OptionsPanel::backToCategories);
	for (const TileOption &option : options) {
		addTileOption(option);
	}
	optionsLayout->addStretch();
}

void OptionsPanel::showCategoryOptions(MapType type, const QString &category)
{
	clear();
	optionsLayout->addWidget(new QLabel(category, this));
	switch (type) {
	case MapType::Farm:
		if (category == "Terreno") {
			showTileOptions(
				sheet.getOptions(type, TileCategory::Ground));
		} else if (category == "Objetos") {
			showTileOptions(
				sheet.getOptions(type, TileCategory::Object));
		} else if (category == "Estructuras") {
			showTileOptions(sheet.getOptions(
				type, TileCategory::Structure));
		} else {
			showTileOptions(sheet.getOptions(
				type, TileCategory::Decoration));
		}
		break;
	case MapType::HomeInterior:
		if (category == "Pisos y paredes") {
			showTileOptions(sheet.getOptions(
				type, TileCategory::FloorAndWall));
		} else if (category == "Objetos") {
			showTileOptions(
				sheet.getOptions(type, TileCategory::Object));
		} else {
			showTileOptions(sheet.getOptions(
				type, TileCategory::Decoration));
		}
		break;
	case MapType::Town:
		if (category == "Terreno") {
			showTileOptions(
				sheet.getOptions(type, TileCategory::Ground));
		} else if (category == "Objetos") {
			showTileOptions(
				sheet.getOptions(type, TileCategory::Object));
		} else if (category == "NPCs") {
			showTileOptions(
				sheet.getOptions(type, TileCategory::NPC));
		} else if (category == "Estructuras") {
			showTileOptions(sheet.getOptions(
				type, TileCategory::Structure));
		} else {
			showTileOptions(sheet.getOptions(
				type, TileCategory::Decoration));
		}
		break;
	case MapType::Cavern:
		if (category == "Pisos y paredes") {
			showTileOptions(sheet.getOptions(
				type, TileCategory::FloorAndWall));
		} else if (category == "Objetos") {
			showTileOptions(
				sheet.getOptions(type, TileCategory::Object));
		} else if (category == "Entradas y salidas") {
			showTileOptions(sheet.getOptions(
				type, TileCategory::EntranceAndExit));
		} else {
			showTileOptions(sheet.getOptions(
				type, TileCategory::Decoration));
		}
		break;
	default:
		break;
	}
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
