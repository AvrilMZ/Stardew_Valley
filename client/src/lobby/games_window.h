#ifndef __GAMES_WINDOW_H__
#define __GAMES_WINDOW_H__

#include <QWidget>
#include <QPushButton>
#include <QListWidget>
#include <QLineEdit>
#include <vector>
#include "common/protocol/server/message/dto/match_summary_dto.h"
#include "character/character_render.h"
#include "character/character_options.h"

using MatchSummary = Protocol::Server::Message::DTO::MatchSummary;

class GamesWindow : public QWidget {
	Q_OBJECT

    private:
	QListWidget *gamesList;
	QPushButton *createButton;
	QPushButton *joinButton;
	QPushButton *resumeButton;
	QPushButton *backButton;
	CharacterOptions options;
	CharacterRender renderer;

	/*
    * Inicia la pantalla de las partidas
    */
	void setupWindow();

	/*
    * Estiliza el botón
    */
	void stylizeButton(QPushButton *button);

	/*
	* Se completa toda la información de la partida
	*/
	QListWidgetItem *completeGame(const MatchSummary &match,
				      const QString &mode, int i);

    public:
	/*
    * Crea la pantalla de la creación de partidas y el listado de partida
    */
	explicit GamesWindow(QWidget *parent = nullptr);

	/*
	* Actualiza las partidas que se pueden retomar
	*/
	void setMatches(
		const std::vector<Protocol::Server::Message::DTO::MatchSummary>
			&matches);

    signals:
	void backRequested();
	void createGameRequested();
	void joinGameRequested();
	void resumeGameRequested(int gameIndex);
};

#endif // __GAMES_WINDOW_H__
