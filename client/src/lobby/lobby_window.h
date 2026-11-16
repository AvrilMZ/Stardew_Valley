#ifndef __LOBBY_WINDOW_H__
#define __LOBBY_WINDOW_H__

#include <QMainWindow>
#include <QWidget>
#include <QStackedWidget>
#include <QPushButton>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QDialog>
#include <QString>
#include <string>

#include "customize_window.h"
#include "settings_window.h"
#include "games_window.h"
#include "player_appearance.h"
#include "client/src/net/lobby_handler.h"

#define LOBBY_WIDTH 900
#define LOBBY_HEIGHT 600
#define BUTTON_WIDTH 200
#define BUTTON_HEIGHT 60

class LobbyWindow : public QMainWindow {
	Q_OBJECT
    private:
	bool entered = false;
	LobbyHandler &handler;

	QStackedWidget *screens;
	QWidget *mainScreen;

	GamesWindow *games;
	CustomizeWindow *customize;
	SettingsWindow *settings;

	QPushButton *playButton;
	QPushButton *customizeButton;
	QPushButton *settingsButton;
	QPushButton *exitButton;

	QString username;
	CharacterAppearance selectedAppearance;
	PlayerAppearance playerAppearances;

	QMediaPlayer *lobbyMusic;
	QAudioOutput *audioOutput;

	/*
    * Agrega el fondo de la pantalla
    */
	void addBackground(QWidget *screen, const QString &img,
			   const QString &nameScreen);

	/*
    * Estiliza el botón pasado por parámetro
    */
	void stylizeButton(QPushButton *button);

	/*
    * Se inicializa la pantalla principal
    */
	void setupMainScreen();

	/*
    * Detiene la música del lobby
    */
	void stopLobbyMusic();

	/*
	* Obtiene el nombre de usuario
	*/
	bool askUsername();

	/*
    * Muestra la pantalla principal
    */
	void showMainScreen();

	/*
	* Muestra la pantalla del listado de juegos
	*/
	void openGames();

	/*
    * Abre la costumización
    */
	void openCustomize();

	/*
    * Abre la configuración
    */
	void openSettings();

	/*
	* Se crea ua partida
	*/
	void createGame();

	/*
	* Se une a una partida existente
	*/
	void joinGame(int gameIndex);

	/*
	* Devuelve el nombre de usuario
	*/
	std::string getUsername() const;

    public:
	/*
    * Crea la vista del lobby
    */
	explicit LobbyWindow(LobbyHandler &handler);

	/**
	 * Indica si se ingresó a la partida o no.
	 */
	bool entered_match() const;

	/*
	* Devuelve la apariencia del jugador con sus 4 direcciones
	*/
	PlayerAppearance getPlayerAppearances() const;
};

#endif // __LOBBY_WINDOW_H__
