#ifndef __SETTINGS_WINDOW_H__
#define __SETTINGS_WINDOW_H__

#include <QWidget>
#include <QPushButton>
#include <QSlider>
#include <QCheckBox>

class SettingsWindow : public QWidget {
	Q_OBJECT
    private:
	QSlider *volumeSlider;
	QCheckBox *muteCheckBox;
	QPushButton *backButton;

	/*
    * Inicia la pantalla de configuración
    */
	void setupWindow();

	/*
    * Estiliza el botón
    */
	void stylizeButton(QPushButton *button);

    public:
	/*
    * Crea la pantalla de configuración
    */
	explicit SettingsWindow(double initialVolume = 0.25,
				QWidget *parent = nullptr);

    signals:
	void backRequested();
	void volumeChanged(double volume);
};

#endif // __SETTINGS_WINDOW_H__
