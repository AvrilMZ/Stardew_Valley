#include "selected_asset_panel.h"
#include <QHBoxLayout>

SelectedAssetPanel::SelectedAssetPanel(SpriteSheet &sheet, QWidget *parent)
	: QFrame(parent)
	, sheet(sheet)
{
	setObjectName("selection_frame");
	setMinimumHeight(64);
	setStyleSheet(R"(
		QFrame#selection_frame {
			background-color: #2E3B32;
			border: 2px solid #8FB98A;
			border-radius: 6px;
		}
	)");
	auto *layout = new QHBoxLayout(this);
	icon = new QLabel(this);
	icon->setFixedSize(44, 44);
	icon->setAlignment(Qt::AlignCenter);
	name = new QLabel(this);
	name->setWordWrap(true);
	layout->addWidget(icon);
	layout->addWidget(name, 1);
	show(TileOption{});
}

void SelectedAssetPanel::show(const TileOption &option)
{
	const QPixmap *sprite = sheet.get_sprite(option.tile);
	if (sprite == nullptr) {
		icon->clear();
	} else {
		icon->setPixmap(sprite->scaled(40, 40, Qt::KeepAspectRatio,
					       Qt::FastTransformation));
	}
	if (option.name.isEmpty()) {
		name->setText("Asset seleccionado: ninguno");
		name->setStyleSheet("color: #B9B0A0; font-style: italic;");
	} else {
		name->setText(
			QString("<b>%1</b><br><span style='color:#B9B0A0;'>%2</span>")
				.arg(option.name.toHtmlEscaped())
				.arg(AssetUtils::category_name(option.category)));
		name->setStyleSheet("color: #F2E8D5; font-size: 11px;");
	}
}
