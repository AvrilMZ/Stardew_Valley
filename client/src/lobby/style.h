#ifndef STYLE_H
#define STYLE_H

#include <QPushButton>
#include <QDialog>
#include <QFrame>
#include <QLabel>
#include <QListWidget>
#include <QComboBox>
#include <QSlider>

namespace Style
{
/*
* Estiliza el título
*/
void stylizeTitle(QLabel *title);

/*
* Estiliza un botón
*/
void stylizeButton(QPushButton *button);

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
* Estiliza la vista previa del personaje
*/
void stylizeCharacterPreview(QLabel *characterPreview);

/*
* Estiliza el listado de partidas
*/
void stylizeGamesList(QListWidget *gamesList);

/*
* Estiliza la barra de volumen
*/
void stylizeVolumeSlider(QSlider *slider);

/*
* Estiliza el texto del volumen
*/
void stylizeVolumeText(QLabel *vol);

}

#endif
