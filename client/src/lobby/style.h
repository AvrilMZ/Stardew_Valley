#ifndef STYLE_H
#define STYLE_H

#include <QPushButton>
#include <QDialog>
#include <QFrame>
#include <QLabel>
#include <QListWidget>
#include <QComboBox>
#include <QString>
#include <QRect>
#include <QWidget>
#include <QSpinBox>
#include <QSlider>
#include "img_paths.h"

namespace Style
{
/*
* Agrego un fondo al widget
*/
void addBackground(QWidget *widget, const QString &img,
		   const QString &nameWidget);

/*
* Crea un botón en base a un sprite
*/
QPushButton *createSpriteButton(const QString &asset, const QRect &rect,
				const QSize &targetSize, bool mirror = false,
				const QString &text = QString(),
				Qt::AspectRatioMode mode = Qt::KeepAspectRatio);

/*
* Estiliza un título
*/
void stylizeTitle(QLabel *title);

/*
* Estiliza la ventana de solicitud de información
*/
void stylizeDialog(QDialog &dialog);

/*
* Estiliza la lista desplegable
*/
void stylizeComboBox(QComboBox *comboBox);

/*
* Estiliza la carta de una partida
*/
void stylizeFrame(QFrame *card);

/*
* Estiliza la imagen del personaje de una partida
*/
void stylizePortrait(QLabel *portrait);

/*
* Crea el conjunto de botones para las diferentes opciones
*/
QWidget *createArrowSelector(QSpinBox *spinBox);

/*
* Estiliza el listado de partidas
*/
void stylizeGamesList(QListWidget *gamesList, const QString &img);

/*
* Estiliza la barra de volumen
*/
void stylizeVolumeSlider(QSlider *slider);

/*
* Estiliza el texto del volumen
*/
void stylizeVolumeText(QLabel *vol);

/*
* Estiliza el slider de colores
*/
QString stylizeSlider(const QString &gradient);

/*
* Estiliza el nombre que se inserta en la pantalla de customización
*/
QString nameInputStyle(bool error);
}

#endif
