#include "resize_bar.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include "utils.h"

ResizeBar::ResizeBar(QWidget *parent)
	: QWidget(parent)
{
	auto *layout = new QHBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(6);
	layout->addStretch();

	layout->addWidget(new QLabel("Filas", this));
	rows = new QSpinBox(this);
	rows->setRange(MIN_MAP_SIZE, MAX_MAP_SIZE);
	rows->setToolTip("Cantidad de filas del mapa");
	layout->addWidget(rows);

	layout->addWidget(new QLabel("Columnas", this));
	columns = new QSpinBox(this);
	columns->setRange(MIN_MAP_SIZE, MAX_MAP_SIZE);
	columns->setToolTip("Cantidad de columnas del mapa");
	layout->addWidget(columns);

	auto *apply = new QPushButton("Aplicar", this);
	apply->setToolTip("Ajusta el mapa a las dimensiones indicadas");
	layout->addWidget(apply);

	auto *clear = new QPushButton("Borrar todo", this);
	clear->setToolTip("Vacía el mapa actual (se puede deshacer con Ctrl+Z)");
	clear->setStyleSheet(
		"QPushButton { color: #F2E8D5; background-color: #7A3B3B; "
		"border: 1px solid #A45B5B; border-radius: 4px; }");
	layout->addWidget(clear);

	connect(apply, &QPushButton::clicked, this,
		&ResizeBar::on_apply_clicked);
	connect(clear, &QPushButton::clicked, this,
		&ResizeBar::clear_requested);
}

void ResizeBar::on_apply_clicked()
{
	emit resize_requested(columns->value(), rows->value());
}

void ResizeBar::set_size(int width, int height)
{
	columns->setValue(width);
	rows->setValue(height);
}
