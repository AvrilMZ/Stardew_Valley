#include "settings_window.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>

SettingsWindow::SettingsWindow(double initialVolume, QWidget *parent)
	: QWidget(parent)
{
	setupWindow();
	volumeSlider->setValue(static_cast<int>(initialVolume * 100));
}

void SettingsWindow::stylizeButton(QPushButton *button)
{
	// clang-format off
    button->setStyleSheet(R"(
        QPushButton {
            background-color: #8B5A2B;
            color: #FFF4D6;
            border: 2px solid #D6A65C;
            border-radius: 6px;
            padding: 8px;
            font-weight: bold;
        }

        QPushButton:hover {
            background-color: #A8733D;
            border: 2px solid #FFE09A;
        }

        QPushButton:pressed {
            background-color: #65401F;
        }
    )");
	// clang-format on
}

void SettingsWindow::setupWindow()
{
	QLabel *title = new QLabel("Configuración");
	title->setAlignment(Qt::AlignCenter);
	// clang-format off
    title->setStyleSheet(
        "font-size: 28px;"
        "font-weight: bold;"
        "color: #FFF4D6;");
	// clang-format on

	QLabel *volumeLabel = new QLabel("Volumen de música");
	// clang-format off
    volumeLabel->setStyleSheet(
        "font-size: 16px;"
        "font-weight: bold;"
        "color: #FFF4D6;");
	// clang-format on

	volumeSlider = new QSlider(Qt::Horizontal);
	volumeSlider->setRange(0, 100);
	volumeSlider->setValue(25);
	// clang-format off
    volumeSlider->setStyleSheet(R"(
        QSlider::groove:horizontal {
            background: #65401F;
            height: 8px;
            border-radius: 4px;
        }

        QSlider::handle:horizontal {
            background: #D6A65C;
            width: 18px;
            margin: -5px 0;
            border-radius: 9px;
        }
    )");
    // clang-format on

    muteCheckBox = new QCheckBox("Silenciar música");
	// clang-format off
    muteCheckBox->setStyleSheet(
        "font-size: 14px;"
        "color: #FFF4D6;");
	// clang-format on

	backButton = new QPushButton("Volver");
	stylizeButton(backButton);

	QVBoxLayout *mainLayout = new QVBoxLayout(this);

	mainLayout->addStretch();
	mainLayout->addWidget(title);
	mainLayout->addSpacing(30);
	mainLayout->addWidget(volumeLabel);
	mainLayout->addWidget(volumeSlider);
	mainLayout->addWidget(muteCheckBox);
	mainLayout->addSpacing(20);
	mainLayout->addWidget(backButton);
	mainLayout->addStretch();

	connect(volumeSlider, &QSlider::valueChanged, this, [this](int value) {
		if (!muteCheckBox->isChecked()) {
			emit volumeChanged(value / 100.0);
		}
	});
	connect(muteCheckBox, &QCheckBox::toggled, this, [this](bool muted) {
		if (muted) {
			emit volumeChanged(0.0);
		} else {
			emit volumeChanged(volumeSlider->value() / 100.0);
		}
	});
	connect(backButton, &QPushButton::clicked, this,
		&SettingsWindow::backRequested);
}
