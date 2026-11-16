#ifndef __GAMES_WINDOW_H__
#define __GAMES_WINDOW_H__

#include <QWidget>
#include <QPushButton>
#include <QListWidget>

class GamesWindow : public QWidget {
	Q_OBJECT

    private:
	QListWidget *gamesList;
	QPushButton *createButton;
	QPushButton *joinButton;
	QPushButton *backButton;

	/*
    * Inicia la pantalla de las partidas
    */
	void setupWindow();

	/*
    * Estiliza el botón
    */
	void stylizeButton(QPushButton *button);

    public:
	/*
    * Crea la pantalla de la creación de partidas y el listado de partida
    */
	explicit GamesWindow(QWidget *parent = nullptr);

    signals:
	void backRequested();
	void createGameRequested();
	void joinGameRequested(int gameIndex);
	void resumeGameRequested(int gameIndex);
};

#endif // __GAMES_WINDOW_H__
