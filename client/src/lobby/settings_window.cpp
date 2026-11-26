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

void SettingsWindow::setupWindow()
{
	QLabel *title = new QLabel("Configuración");
	title->setAlignment(Qt::AlignCenter);
	Style::stylizeTitle(title);

	QLabel *volumeLabel = new QLabel("Volumen de música");
	Style::stylizeVolumeText(volumeLabel);

	QLabel *volumeValue = new QLabel("25%");
	Style::stylizeVolumeText(volumeValue);

	volumeSlider = new QSlider(Qt::Horizontal);
	volumeSlider->setRange(0, 100);
	volumeSlider->setValue(25);
	Style::stylizeVolumeSlider(volumeSlider);

	muteCheckBox = new QCheckBox("Silenciar música");
	// clang-format off
    muteCheckBox->setStyleSheet("font-size: 14px; color: #65401F;");
	// clang-format on

	const QSize buttonSize(120, 100);
	backButton = Style::createSpriteButton(
		IMG::LOBBY_TILESET, QRect(258, 222, 50, 22), buttonSize, false);

	QWidget *content = new QWidget;
	content->setObjectName("settingsPanel");
	content->setFixedWidth(420);

	QHBoxLayout *volumeHeader = new QHBoxLayout;
	volumeHeader->addWidget(volumeLabel);
	volumeHeader->addStretch();
	volumeHeader->addWidget(volumeValue);

	QVBoxLayout *contentLayout = new QVBoxLayout(content);
	contentLayout->setContentsMargins(40, 30, 40, 30);
	contentLayout->addWidget(title);
	contentLayout->addSpacing(15);
	contentLayout->addLayout(volumeHeader);
	contentLayout->addWidget(volumeSlider);
	contentLayout->addWidget(muteCheckBox);
	contentLayout->addSpacing(20);
	contentLayout->addWidget(backButton, 0, Qt::AlignHCenter);

	QVBoxLayout *mainLayout = new QVBoxLayout(this);
	mainLayout->addStretch();
	mainLayout->addWidget(content, 0, Qt::AlignHCenter);
	mainLayout->addStretch();

	connect(volumeSlider, &QSlider::valueChanged, this,
		[this, volumeValue](int value) {
			volumeValue->setText(QString::number(value) + "%");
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
