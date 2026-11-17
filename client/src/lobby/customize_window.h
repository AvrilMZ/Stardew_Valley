#ifndef __CUSTOMIZE_WINDOW_H__
#define __CUSTOMIZE_WINDOW_H__

#include <QWidget>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QColorDialog>
#include <QString>
#include <vector>

#include "character/character_options.h"
#include "character/character_render.h"
#include "common/customization/appearance.h"

class CustomizeWindow : public QWidget {
	Q_OBJECT
    private:
	QLabel *backgroundLabel;
	CharacterOptions options;
	CharacterAppearance appearance;
	CharacterRender renderer;

	QLabel *characterPreview;
	QLineEdit *characterNameInput;

	QPushButton *saveButton;
	QPushButton *backButton;

	QComboBox *hairCombo;
	QComboBox *shirtCombo;
	QComboBox *pantsCombo;
	QComboBox *hatCombo;
	QComboBox *accessoriesCombo;

	QPushButton *hairColorButton;

	QWidget *controlsContainer;

	/*
    * Inicia la ventana de la customización
    */
	void setupWindow();

	/*
    * Actualiza la ventana
    */
	void updatePreview();

	/*
    * Guarda la customización
    */
	void saveCustomization();

	/*
    * Estiliza el botón
    */
	void stylizeButton(QPushButton *button);

	/*
    * Estiliza la caja de las opciones
    */
	void stylizeComboBox(QComboBox *comboBox);

	/*
    * Agrego las opciones de la sección pedida
    */
	void addOptions(QComboBox *comboBox, QString name,
			const std::vector<CroppedSprite> &sprites);

	/*
    * Inicia los controles de customización
    */
	void setupCustomizationControls();

	/*
    * Cambia el atributo de la apariencia dado
    */
	void changeAttribute(CustomType type, QRect &attribute, int index,
			     int &selectedIndex, bool allowNone = false);

	/*
    * Cambia el color de pelo
    */
	void changeHairColor(const QColor &color);

    public:
	/*
    * Crea la pantalla de customización del personaje
    */
	explicit CustomizeWindow(QWidget *parent = nullptr);

	/*
    * Obtiene la apariencia seleccionada
    */
	Customization::Appearance getCustomization() const;

    signals:
	void appearanceSaved(const QString &characterName,
			     const Customization::Appearance &appearance);
	void backRequested();
};

#endif // __CUSTOMIZE_WINDOW_H__
