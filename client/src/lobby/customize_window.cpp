#include "customize_window.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QDialogButtonBox>
#include <QLineEdit>

CustomizeWindow::CustomizeWindow(QWidget *parent)
	: QWidget(parent)
	, appearance(options.getCharacterAppearance())
	, renderer(options)
{
	setupWindow();
}

void CustomizeWindow::stylizeButton(QPushButton *button)
{
	// clang-format off
    QString buttonStyle =(R"(
        QPushButton {
            background-color: #8B5A2B;
            color: #FFF4D6;
            border: 2px solid #D6A65C;
            border-radius: 6px;
            padding: 6px;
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
    button->setStyleSheet(buttonStyle);
}

void CustomizeWindow::stylizeComboBox(QComboBox *comboBox)
{
	// clang-format off
    QString comboStyle = R"(
        QComboBox {
            background-color: #FFF4D6;
            color: #65401F;
            border: 2px solid #D6A65C;
            border-radius: 6px;
            padding: 6px;
            font-size: 14px;
            min-width: 130px;
        }

        QComboBox:hover {
            border: 2px solid #FFE09A;
            background-color: #FFFFFF;
        }

        QComboBox:focus {
            border: 2px solid #8B5A2B;
        }

        QComboBox::drop-down {
            border: none;
            width: 25px;
        }
        QComboBox QAbstractItemView {
            background-color: #FFF4D6;
            color: #65401F;
            selection-background-color: #D6A65C;
            selection-color: #FFFFFF;
            border: 2px solid #D6A65C;
            outline: none;
        }
    )";
    // clang-format on
    comboBox->setStyleSheet(comboStyle);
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

	characterPreview = new QLabel("Vista previa");
	characterPreview->setAlignment(Qt::AlignCenter);
	characterPreview->setFixedSize(250, 350);
	characterPreview->setScaledContents(false);
	// clang-format off
    characterPreview->setStyleSheet(
        "background-color: #EBDDBD;"
        "color: #65401F;"
        "border: 3px solid #D6A65C;"
        "border-radius: 10px;"
        "font-size: 18px;");
	// clang-format on

	setupCustomizationControls();

	saveButton = new QPushButton("Guardar cambios");
	backButton = new QPushButton("Volver");

	QHBoxLayout *buttons = new QHBoxLayout();
	buttons->addWidget(saveButton);
	buttons->addWidget(backButton);
	stylizeButton(saveButton);
	stylizeButton(backButton);

	QHBoxLayout *content = new QHBoxLayout();
	content->addWidget(characterPreview, 0, Qt::AlignVCenter);
	content->addWidget(controlsContainer, 0, Qt::AlignVCenter);
	content->setAlignment(Qt::AlignCenter);
	content->setSpacing(50);

	QVBoxLayout *mainLayout = new QVBoxLayout(this);
	mainLayout->addWidget(title);
	mainLayout->addStretch(1);
	mainLayout->addLayout(content);
	mainLayout->addStretch(1);
	mainLayout->addLayout(buttons);

	connect(saveButton, &QPushButton::clicked, this,
		&CustomizeWindow::saveCustomization);
	connect(backButton, &QPushButton::clicked, this,
		[this]() { emit backRequested(); });
	updatePreview();
}

void CustomizeWindow::updatePreview()
{
	QPixmap character = renderer.render(appearance);
	QPixmap scaledCharacter = character.scaled(characterPreview->size(),
						   Qt::KeepAspectRatio,
						   Qt::FastTransformation);
	characterPreview->setPixmap(scaledCharacter);
}

void CustomizeWindow::saveCustomization()
{
	QDialog dialog(this);
	dialog.setWindowTitle("Nombre del personaje");
	dialog.setFixedSize(350, 180);
	QLabel *label = new QLabel("Ingresá el nombre de tu personaje:");
	QLineEdit *nameInput = new QLineEdit();
	nameInput->setPlaceholderText("Nombre del personaje...");
	QDialogButtonBox *buttons = new QDialogButtonBox(
		QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
	QVBoxLayout *layout = new QVBoxLayout(&dialog);
	layout->addWidget(label);
	layout->addWidget(nameInput);
	layout->addWidget(buttons);
	connect(buttons, &QDialogButtonBox::accepted, &dialog,
		&QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, &dialog,
		&QDialog::reject);

	// clang-format off
    dialog.setStyleSheet(R"(
        QDialog {
            background-color: #EBDDBD;
        }

        QLabel {
            color: #65401F;
            font-size: 16px;
            font-weight: bold;
        }

        QLineEdit {
            background-color: #FFF4D6;
            color: #65401F;
            border: 2px solid #D6A65C;
            border-radius: 6px;
            padding: 7px;
        }

        QPushButton {
            background-color: #8B5A2B;
            color: #FFF4D6;
            border: 2px solid #D6A65C;
            border-radius: 6px;
            padding: 6px 15px;
            font-weight: bold;
        }

        QPushButton:hover {
            background-color: #A8733D;
        }
    )");
		// clang-format on

		while (true)
	{
		if (dialog.exec() != QDialog::Accepted) {
			return;
		}
		QString characterName = nameInput->text().trimmed();
		if (characterName.isEmpty()) {
			QMessageBox::warning(
				&dialog, "Nombre inválido",
				"Debés ingresar un nombre para tu personaje.");
			continue;
		}
		emit appearanceSaved(characterName, getCustomization());
		return;
	}
}

void CustomizeWindow::addOptions(QComboBox *comboBox, QString name,
				 const std::vector<CroppedSprite> &sprites)
{
	for (size_t i = 0; i < sprites.size(); i++) {
		comboBox->addItem(name + QString::number(i + 1));
	}
}

void CustomizeWindow::setupCustomizationControls()
{
	controlsContainer = new QWidget(this);
	QFormLayout *form = new QFormLayout(controlsContainer);
	hairCombo = new QComboBox();
	shirtCombo = new QComboBox();
	pantsCombo = new QComboBox();
	hatCombo = new QComboBox();
	accessoriesCombo = new QComboBox();
	hairColorButton = new QPushButton("Elegir color");

	auto hairSprites = options.getSprites(HAIR);
	auto shirtSprites = options.getSprites(SHIRTS);
	auto pantsSprites = options.getSprites(PANTS);
	auto hatSprites = options.getSprites(HATS);
	auto accessoriesSprites = options.getSprites(ACCESSORIES);

	addOptions(hairCombo, "Peinado ", hairSprites);
	addOptions(shirtCombo, "Remera ", shirtSprites);
	addOptions(pantsCombo, "Pantalón ", pantsSprites);
	hatCombo->addItem("Sin sombrero");
	addOptions(hatCombo, "Sombrero ", hatSprites);
	accessoriesCombo->addItem("Sin accesorios");
	addOptions(accessoriesCombo, "Accesorio", accessoriesSprites);

	form->addRow("Peinado:", hairCombo);
	form->addRow("Remera:", shirtCombo);
	form->addRow("Pantalón:", pantsCombo);
	form->addRow("Sombrero:", hatCombo);
	form->addRow("Accesorios:", accessoriesCombo);
	form->addRow("Color del pelo:", hairColorButton);

	stylizeComboBox(hairCombo);
	stylizeComboBox(shirtCombo);
	stylizeComboBox(pantsCombo);
	stylizeComboBox(hatCombo);
	stylizeComboBox(accessoriesCombo);
	stylizeButton(hairColorButton);

	connect(hairCombo, qOverload<int>(&QComboBox::currentIndexChanged),
		this, [this](int index) {
			changeAttribute(HAIR, appearance.hair, index,
					appearance.hairIndex);
		});
	connect(shirtCombo, qOverload<int>(&QComboBox::currentIndexChanged),
		this, [this](int index) {
			changeAttribute(SHIRTS, appearance.shirt, index,
					appearance.shirtIndex);
		});
	connect(pantsCombo, qOverload<int>(&QComboBox::currentIndexChanged),
		this, [this](int index) {
			changeAttribute(PANTS, appearance.pants, index,
					appearance.pantsIndex);
		});
	connect(hatCombo, qOverload<int>(&QComboBox::currentIndexChanged), this,
		[this](int index) {
			changeAttribute(HATS, appearance.hats, index,
					appearance.hatIndex, true);
		});
	connect(accessoriesCombo,
		qOverload<int>(&QComboBox::currentIndexChanged), this,
		[this](int index) {
			changeAttribute(ACCESSORIES, appearance.accessories,
					index, appearance.accessoryIndex, true);
		});
	connect(hairColorButton, &QPushButton::clicked, this, [this]() {
		QColor color = QColorDialog::getColor(
			appearance.hairColor, this, "Elegir color de pelo");
		if (color.isValid()) {
			changeHairColor(color);
		}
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
	return options.getCustomization();
}
