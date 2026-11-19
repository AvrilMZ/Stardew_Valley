#ifndef STYLE_H
#define STYLE_H

#include <QPushButton>
#include <QDialog>
#include <QFrame>
#include <QLabel>
#include <QListWidget>
#include <QComboBox>

namespace Style
{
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
    * Estiliza el listado de partidas
    */
void stylizeGamesList(QListWidget *gamesList);
}

#endif
