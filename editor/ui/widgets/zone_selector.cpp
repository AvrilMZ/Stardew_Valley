#include "zone_selector.h"
#include <QHBoxLayout>

ZoneSelector::ZoneSelector(QWidget *parent)
	: QWidget(parent)
{
	auto *layout = new QHBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	zones = new QComboBox(this);
	zones->addItem("Granja");
	zones->addItem("Interior de la cabaña");
	zones->addItem("Pueblo");
	zones->addItem("Caverna");
	cavern_levels = new QComboBox(this);
	for (int level = 1; level <= 10; level++) {
		cavern_levels->addItem(QString("Nivel %1").arg(level));
	}
	cavern_levels->setVisible(false);
	layout->addWidget(zones);
	layout->addWidget(cavern_levels);
	layout->addStretch();
	connect(zones, &QComboBox::currentIndexChanged, this,
		&ZoneSelector::on_zone_changed);
	connect(cavern_levels, &QComboBox::currentIndexChanged, this,
		&ZoneSelector::on_cavern_level_changed);
}

void ZoneSelector::on_zone_changed(int index)
{
	if (index >= 0) {
		emit zone_changed(static_cast<MapType>(index));
	}
}

void ZoneSelector::on_cavern_level_changed(int index)
{
	if (index >= 0) {
		emit cavern_level_changed(index + 1);
	}
}

void ZoneSelector::set_cavern_level_visible(bool visible)
{
	cavern_levels->setVisible(visible);
}
