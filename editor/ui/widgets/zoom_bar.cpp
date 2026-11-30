#include "zoom_bar.h"
#include <QHBoxLayout>
#include <QPushButton>

ZoomBar::ZoomBar(QWidget *parent)
	: QWidget(parent)
{
	auto *layout = new QHBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	auto *zoom_out_button = new QPushButton("-", this);
	auto *zoom_in_button = new QPushButton("+", this);
	auto *reset_button = new QPushButton("Restablecer", this);
	label = new QLabel("100%", this);
	zoom_out_button->setFixedSize(32, 30);
	zoom_in_button->setFixedSize(32, 30);
	layout->addStretch();
	layout->addWidget(zoom_out_button);
	layout->addWidget(label);
	layout->addWidget(zoom_in_button);
	layout->addWidget(reset_button);
	connect(zoom_in_button, &QPushButton::clicked, this, &ZoomBar::zoom_in);
	connect(zoom_out_button, &QPushButton::clicked, this, &ZoomBar::zoom_out);
	connect(reset_button, &QPushButton::clicked, this, &ZoomBar::reset_zoom);
}

void ZoomBar::update_label()
{
	label->setText(QString("%1%").arg(static_cast<int>(zoom * 100)));
}

void ZoomBar::set_zoom(double value)
{
	// Limitamos el rango antes de avisar a la vista.
	if (value < 0.5) {
		value = 0.5;
	}
	if (value > 3.0) {
		value = 3.0;
	}
	zoom = value;
	update_label();
	emit zoom_changed(zoom);
}

void ZoomBar::zoom_in()
{
	set_zoom(zoom + 0.25);
}

void ZoomBar::zoom_out()
{
	set_zoom(zoom - 0.25);
}

void ZoomBar::reset_zoom()
{
	set_zoom(1.0);
}
