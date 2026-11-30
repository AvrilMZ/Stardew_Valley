#include "options_panel.h"
#include <QButtonGroup>
#include <QLabel>
#include <QLayoutItem>
#include <QPushButton>
#include "asset_button.h"
#include "category_catalog.h"

OptionsPanel::OptionsPanel(SpriteSheet &sheet, QWidget *parent)
	: QWidget(parent)
	, sheet(sheet)
	, buttons(new QButtonGroup(this))
{
	buttons->setExclusive(true);
	connect(buttons, &QButtonGroup::buttonClicked, this,
		&OptionsPanel::on_asset_clicked);
	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(6, 6, 6, 6);
	layout->setSpacing(6);
	selection = new SelectedAssetPanel(sheet, this);
	layout->addWidget(selection);
	options = new QVBoxLayout();
	layout->addLayout(options, 1);
}

void OptionsPanel::add_tile_option(const TileOption &option)
{
	if (sheet.get_sprite(option.tile) == nullptr) {
		return;
	}
	auto *button = new AssetButton(option, sheet, this);
	button->setChecked(selected == AssetUtils::key(option));
	buttons->addButton(button);
	options->addWidget(button);
}

void OptionsPanel::on_asset_clicked(QAbstractButton *button)
{
	auto *asset = qobject_cast<AssetButton *>(button);
	if (asset == nullptr) {
		return;
	}
	// El botón emite la señal con el asset que representa.
	const TileOption &option = asset->get_option();
	selected = AssetUtils::key(option);
	selection->show(option);
	if (option.category == TileCategory::NPC) {
		emit npc_selected(option.tile, option.npc);
	} else {
		emit tile_selected(option.tile, option.entity_type,
				  option.portal_type);
	}
}

void OptionsPanel::on_category_clicked()
{
	auto *button = qobject_cast<QPushButton *>(sender());
	if (button != nullptr) {
		emit category_selected(button->text());
	}
}

void OptionsPanel::add_title(const QString &text)
{
	auto *title = new QLabel(text, this);
	title->setObjectName("panel_title");
	options->addWidget(title);
}

void OptionsPanel::show_tile_options(const std::vector<TileOption> &tiles)
{
	clear();
	auto *back = new QPushButton("Volver", this);
	options->addWidget(back);
	connect(back, &QPushButton::clicked, this,
		&OptionsPanel::back_to_categories);
	for (const TileOption &tile : tiles) {
		add_tile_option(tile);
	}
	options->addStretch();
}

void OptionsPanel::show_category_options(MapType zone, const QString &category)
{
	clear();
	add_title(category);
	auto type = CategoryCatalog::from_name(category);
	if (type) {
		show_tile_options(sheet.get_options(zone, *type));
	}
}

void OptionsPanel::show_categories(const QStringList &categories)
{
	clear();
	add_title("Categorías");
	for (const QString &category : categories) {
		auto *button = new QPushButton(category, this);
		options->addWidget(button);
		connect(button, &QPushButton::clicked, this,
			&OptionsPanel::on_category_clicked);
	}
	options->addStretch();
}

void OptionsPanel::clear()
{
	while (QLayoutItem *item = options->takeAt(0)) {
		delete item->widget();
		delete item;
	}
}
