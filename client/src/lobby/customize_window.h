#ifndef __CUSTOMIZE_WINDOW_H__
#define __CUSTOMIZE_WINDOW_H__

#include <QWidget>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QString>
#include <vector>
#include <QSpinBox>
#include <QPixmap>
#include <QLineEdit>

#include "character/character_options.h"
#include "character/character_render.h"
#include "common/customization/appearance.h"
#include "style.h"
#include "img_paths.h"

class CustomizeWindow : public QWidget {
	Q_OBJECT
    private:
	QLabel *backgroundLabel;
	CharacterOptions options;
	CharacterAppearance appearance;
	CharacterRender renderer;

	QLabel *characterPreview;
	QLineEdit *characterNameInput;
	QLabel *nameErrorLabel;
	QPixmap previewBackground;

	QPushButton *saveButton;
	QPushButton *backButton;

	QSpinBox *hairSelector;
	QSpinBox *shirtSelector;
	QSpinBox *pantsSelector;
	QSpinBox *hatSelector;
	QSpinBox *accessoriesSelector;

	QSlider *hueSlider;
	QSlider *satSlider;
	QSlider *valSlider;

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

	/*
	* Crea los sliders para elegir el color de pelo
	*/
	QWidget *createColorPicker();

	/*
	* Actualiza los degradés de los sliders de color
	*/
	void updateColorSliderStyles();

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
