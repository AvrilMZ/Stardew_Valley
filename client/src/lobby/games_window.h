#ifndef __GAMES_WINDOW_H__
#define __GAMES_WINDOW_H__

#include <QWidget>
#include <QPushButton>
#include <QListWidget>
#include <QLineEdit>
#include <QStackedWidget>
#include <QSpinBox>
#include <vector>
#include "common/protocol/server/message/dto/match_summary_dto.h"
#include "common/protocol/server/message/dto/world_summary_dto.h"
#include "character/character_render.h"
#include "character/character_options.h"
#include "style.h"
#include "img_paths.h"

using MatchSummary = Protocol::Server::Message::DTO::MatchSummary;
using WorldSummary = Protocol::Server::Message::DTO::WorldSummary;

class GamesWindow : public QWidget {
	Q_OBJECT

    private:
	QStackedWidget *pages;
	QListWidget *gamesList;
	QPushButton *newButton;
	QPushButton *loadButton;
	QPushButton *coopButton;
	QPushButton *resumeButton;
	QPushButton *backButton;

	QLineEdit *matchNameInput;
	QSpinBox *worldSelector;
	QLabel *worldInfoLabel;
	QLabel *createErrorLabel;

	QLineEdit *codeInput;
	QLabel *joinErrorLabel;

	CharacterOptions options;
	CharacterRender renderer;
	std::vector<WorldSummary> worlds;

	/*
    * Inicia la pantalla de las partidas
    */
	void setupWindow();

	/*
	* Crea la página del listado de partidas
	*/
	QWidget *createListPage();

	/*
	* Crea la página de creación de partida
	*/
	QWidget *createCreatePage();

	/*
	* Crea la página de unirse a la partida
	*/
	QWidget *createJoinPage();

	/*
	* Crea el formulario que tendra a las páginas
	*/
	QLabel *createFormLabel(const QString &text);

	/*
	* Crea el texto de error
	*/
	QLabel *createErrorText();

	/*
	* Muestra la página pedida
	*/
	void showPage(int index);

	/*
	* Se completa toda la información de la partida
	*/
	QListWidgetItem *completeGame(const MatchSummary &match,
				      const QString &mode, int i);

	/*
	* Actualiza la información del mundo actual
	*/
	void updateWorldInfo();

    public:
	/*
    * Crea la pantalla de la creación de partidas y el listado de partida
    */
	explicit GamesWindow(QWidget *parent = nullptr);

	/*
	* Actualiza las partidas que se pueden retomar
	*/
	void setMatches(const std::vector<MatchSummary> &matches);

	/*
	* Actualiza los mundos a seleccionar
	*/
	void setWorlds(const std::vector<WorldSummary> &worlds);

    signals:
	void backRequested();
	void createGameRequested(const QString &name, const QString &world);
	void joinGameRequested(const QString &code);
	void resumeGameRequested(int gameIndex);
};

#endif // __GAMES_WINDOW_H__
