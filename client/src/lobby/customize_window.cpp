#include "customize_window.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QSpinBox>
#include <QPainter>

namespace
{
QString gradient(const QColor &from, const QColor &to)
{
	return QString("qlineargradient(x1:0, y1:0, x2:1, y2:0, "
		       "stop:0 %1, stop:1 %2)")
		.arg(from.name(), to.name());
}
const QSize saveSize(140, 55);
const QSize buttonSize(120, 100);
const QRect buttonRect(1, 0, 133, 125);

} // namespace

CustomizeWindow::CustomizeWindow(QWidget *parent)
	: QWidget(parent)
	, appearance(options.getCharacterAppearance())
	, renderer(options)
{
	setupWindow();
}

void CustomizeWindow::setupWindow()
{
	QLabel *title = new QLabel("Personalizar personaje");
	title->setAlignment(Qt::AlignCenter);
	// clang-format off
    title->setStyleSheet(
        "font-size: 26px;"
        "font-weight: bold;"
        "color: #FFF4D6;");
	// clang-format on

	const QPixmap original(IMG::BACKGROUND_CHARACTER_PREVIEW);
	previewBackground =
		original.copy(0, 0, original.width() / 2, original.height());

	characterPreview = new QLabel("Vista previa");
	characterPreview->setAlignment(Qt::AlignCenter);
	characterPreview->setFixedSize(previewBackground.size());
	characterPreview->setScaledContents(false);

	setupCustomizationControls();

	saveButton = Style::createSpriteButton(IMG::BUTTON_WITHOUT_TEXT,
					       buttonRect, saveSize, false,
					       "SAVE", Qt::IgnoreAspectRatio);
	backButton = Style::createSpriteButton(
		IMG::LOBBY_TILESET, QRect(258, 222, 50, 22), buttonSize, false);

	QHBoxLayout *buttons = new QHBoxLayout();
	buttons->addStretch();
	buttons->addWidget(saveButton);
	buttons->addSpacing(30);
	buttons->addWidget(backButton);
	buttons->addStretch();

	QWidget *panel = new QWidget;
	Style::addBackground(panel, IMG::BACKGROUND_CUSTOMIZATION,
			     "customizePanel");
	QLabel *nameLabel = new QLabel("Nombre de personaje:");
	nameLabel->setAlignment(Qt::AlignCenter);
	nameLabel->setStyleSheet(
		"color: #65401F; font-size: 14px; font-weight: bold; background: transparent;");

	QWidget *previewColumn = new QWidget;
	previewColumn->setMinimumWidth(200);
	QVBoxLayout *previewLayout = new QVBoxLayout(previewColumn);
	previewLayout->setContentsMargins(0, 0, 0, 0);
	previewLayout->setSpacing(6);
	previewLayout->addWidget(characterPreview, 0, Qt::AlignHCenter);
	previewLayout->addWidget(nameLabel);
	previewLayout->addWidget(characterNameInput);
	previewLayout->addWidget(nameErrorLabel);

	QHBoxLayout *content = new QHBoxLayout(panel);
	content->setContentsMargins(30, 25, 30, 25);
	content->setSpacing(40);
	content->addWidget(previewColumn, 0, Qt::AlignVCenter);
	content->addWidget(controlsContainer, 0, Qt::AlignVCenter);

	QVBoxLayout *mainLayout = new QVBoxLayout(this);
	mainLayout->addWidget(title);
	mainLayout->addStretch(1);
	mainLayout->addWidget(panel, 0, Qt::AlignHCenter);
	mainLayout->addLayout(buttons);

	connect(saveButton, &QPushButton::clicked, this,
		&CustomizeWindow::saveCustomization);
	connect(backButton, &QPushButton::clicked, this,
		[this]() { emit backRequested(); });
	updatePreview();
}

void CustomizeWindow::updatePreview()
{
	QPixmap canvas = previewBackground;
	const QPixmap character = renderer.render(appearance)
					  .scaled(canvas.size() * 0.85,
						  Qt::KeepAspectRatio,
						  Qt::FastTransformation);
	QPainter painter(&canvas);
	painter.drawPixmap((canvas.width() - character.width()) / 2,
			   (canvas.height() - character.height()) / 2,
			   character);
	painter.end();
	characterPreview->setPixmap(canvas);
}

void CustomizeWindow::saveCustomization()
{
	const QString characterName = characterNameInput->text().trimmed();
	if (characterName.isEmpty()) {
		nameErrorLabel->setText(
			"Debes ingresar un nombre para tu personaje.");
		characterNameInput->setStyleSheet(Style::nameInputStyle(true));
		characterNameInput->setFocus();
		return;
	}
	emit appearanceSaved(characterName, getCustomization());
}

void CustomizeWindow::setupCustomizationControls()
{
	controlsContainer = new QWidget(this);
	controlsContainer->setFixedWidth(360);
	QFormLayout *form = new QFormLayout(controlsContainer);
	hairSelector = new QSpinBox();
	shirtSelector = new QSpinBox();
	pantsSelector = new QSpinBox();
	hatSelector = new QSpinBox();
	accessoriesSelector = new QSpinBox();
	characterNameInput = new QLineEdit();
	characterNameInput->setPlaceholderText("Nombre del personaje...");
	characterNameInput->setMaxLength(20);
	characterNameInput->setAlignment(Qt::AlignCenter);
	characterNameInput->setStyleSheet(Style::nameInputStyle(false));
	nameErrorLabel = new QLabel;
	nameErrorLabel->setAlignment(Qt::AlignCenter);
	nameErrorLabel->setWordWrap(true);
	nameErrorLabel->setFixedHeight(32);
	nameErrorLabel->setStyleSheet(
		"color: #8b281d; font-size: 12px; font-weight: bold; background: transparent;");

	auto hairSprites = options.getSprites(HAIR);
	auto shirtSprites = options.getSprites(SHIRTS);
	auto pantsSprites = options.getSprites(PANTS);
	auto hatSprites = options.getSprites(HATS);
	auto accessoriesSprites = options.getSprites(ACCESSORIES);
	hairSelector->setRange(1, hairSprites.size());
	shirtSelector->setRange(1, shirtSprites.size());
	pantsSelector->setRange(1, pantsSprites.size());

	hatSelector->setRange(0, hatSprites.size());
	accessoriesSelector->setRange(0, accessoriesSprites.size());

	hairSelector->setPrefix("Peinado ");
	shirtSelector->setPrefix("Remera ");
	pantsSelector->setPrefix("Pantalón ");
	hatSelector->setPrefix("Sombrero ");
	accessoriesSelector->setPrefix("Accesorio ");
	hatSelector->setSpecialValueText("Sin sombrero");
	accessoriesSelector->setSpecialValueText("Sin accesorios");

	form->addRow(Style::createArrowSelector(hairSelector));
	form->addRow(Style::createArrowSelector(shirtSelector));
	form->addRow(Style::createArrowSelector(pantsSelector));
	form->addRow(Style::createArrowSelector(hatSelector));
	form->addRow(Style::createArrowSelector(accessoriesSelector));
	form->addRow(createColorPicker());

	connect(characterNameInput, &QLineEdit::textChanged, this, [this]() {
		nameErrorLabel->clear();
		characterNameInput->setStyleSheet(Style::nameInputStyle(false));
	});
	connect(characterNameInput, &QLineEdit::returnPressed, this,
		&CustomizeWindow::saveCustomization);

	connect(hairSelector, qOverload<int>(&QSpinBox::valueChanged), this,
		[this](int value) {
			changeAttribute(HAIR, appearance.hair, value - 1,
					appearance.hairIndex);
		});

	connect(shirtSelector, qOverload<int>(&QSpinBox::valueChanged), this,
		[this](int value) {
			changeAttribute(SHIRTS, appearance.shirt, value - 1,
					appearance.shirtIndex);
		});

	connect(pantsSelector, qOverload<int>(&QSpinBox::valueChanged), this,
		[this](int value) {
			changeAttribute(PANTS, appearance.pants, value - 1,
					appearance.pantsIndex);
		});

	connect(hatSelector, qOverload<int>(&QSpinBox::valueChanged), this,
		[this](int value) {
			changeAttribute(HATS, appearance.hats, value,
					appearance.hatIndex, true);
		});

	connect(accessoriesSelector, qOverload<int>(&QSpinBox::valueChanged),
		this, [this](int value) {
			changeAttribute(ACCESSORIES, appearance.accessories,
					value, appearance.accessoryIndex, true);
		});
}

void CustomizeWindow::changeAttribute(CustomType type, QRect &attribute,
				      int index, int &selectedIndex,
				      bool allowNone)
{
	if (allowNone && index == 0) {
		attribute = QRect();
		selectedIndex = -1;
		updatePreview();
		return;
	}
	auto sprites = options.getSprites(type);
	int spriteIndex = index;
	if (allowNone) {
		spriteIndex = index - 1;
	}
	if (spriteIndex < 0 ||
	    spriteIndex >= static_cast<int>(sprites.size())) {
		return;
	}
	attribute = sprites[spriteIndex].sourceRect;
	selectedIndex = spriteIndex;
	updatePreview();
}

QWidget *CustomizeWindow::createColorPicker()
{
	hueSlider = new QSlider(Qt::Horizontal);
	satSlider = new QSlider(Qt::Horizontal);
	valSlider = new QSlider(Qt::Horizontal);
	hueSlider->setRange(0, 359);
	satSlider->setRange(0, 255);
	valSlider->setRange(0, 255);
	int h, s, v;
	appearance.hairColor.getHsv(&h, &s, &v);
	if (h < 0) {
		h = 0;
	}
	for (QSlider *slider : { hueSlider, satSlider, valSlider }) {
		slider->blockSignals(true);
	}
	hueSlider->setValue(h);
	satSlider->setValue(s);
	valSlider->setValue(v);
	for (QSlider *slider : { hueSlider, satSlider, valSlider }) {
		slider->blockSignals(false);
		connect(slider, &QSlider::valueChanged, this, [this]() {
			updateColorSliderStyles();
			changeHairColor(QColor::fromHsv(hueSlider->value(),
							satSlider->value(),
							valSlider->value()));
		});
	}
	updateColorSliderStyles();

	QWidget *container = new QWidget;
	QVBoxLayout *layout = new QVBoxLayout(container);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(6);
	QLabel *colorLabel = new QLabel("Color del pelo");
	colorLabel->setAlignment(Qt::AlignCenter);
	colorLabel->setStyleSheet(
		"color: #65401F; font-size: 14px; font-weight: bold; background: transparent;");
	layout->addWidget(colorLabel);
	layout->addWidget(hueSlider);
	layout->addWidget(satSlider);
	layout->addWidget(valSlider);
	return container;
}

void CustomizeWindow::updateColorSliderStyles()
{
	const int h = hueSlider->value();
	const int s = satSlider->value();
	const int v = valSlider->value();
	hueSlider->setStyleSheet(Style::stylizeSlider(
		"qlineargradient(x1:0, y1:0, x2:1, y2:0,"
		"stop:0 #ff0000, stop:0.17 #ffff00, stop:0.33 #00ff00,"
		"stop:0.5 #00ffff, stop:0.67 #0000ff, stop:0.83 #ff00ff,"
		"stop:1 #ff0000)"));
	satSlider->setStyleSheet(Style::stylizeSlider(gradient(
		QColor::fromHsv(h, 0, v), QColor::fromHsv(h, 255, v))));
	valSlider->setStyleSheet(Style::stylizeSlider(
		gradient(Qt::black, QColor::fromHsv(h, s, 255))));
}

void CustomizeWindow::changeHairColor(const QColor &color)
{
	if (!color.isValid()) {
		return;
	}
	appearance.hairColor = color;
	updatePreview();
}

Customization::Appearance CustomizeWindow::getCustomization() const
{
	Customization::Accessory accessory;
	if (appearance.accessoryIndex == -1) {
		accessory = Customization::Accessory::NONE;
	} else {
		accessory = static_cast<Customization::Accessory>(
			appearance.accessoryIndex + 1);
	}
	Customization::Hat hat;
	if (appearance.hatIndex == -1) {
		hat = Customization::Hat::NONE;
	} else {
		hat = static_cast<Customization::Hat>(appearance.hatIndex + 1);
	}
	return { static_cast<Customization::Hair>(appearance.hairIndex),
		 static_cast<Customization::Shirt>(appearance.shirtIndex),
		 static_cast<Customization::Pants>(appearance.pantsIndex),
		 accessory,
		 hat,
		 { static_cast<uint8_t>(appearance.hairColor.red()),
		   static_cast<uint8_t>(appearance.hairColor.green()),
		   static_cast<uint8_t>(appearance.hairColor.blue()) } };
}
