#ifndef __LOBBY_WINDOW_H__
#define __LOBBY_WINDOW_H__
#undef slots

#include <QMainWindow>
#include <QWidget>
#include <QStackedWidget>
#include <QPushButton>
#include <QMediaPlayer>
#include <QAudioOutput>

#include "customize_window.h"
#include "settings_window.h"

#define LOBBY_WIDTH 900
#define LOBBY_HEIGHT 600
#define BUTTON_WIDTH 200
#define BUTTON_HEIGHT 60

enum class GameMode {
	NONE,
	SINGLEPLAYER,
	MULTIPLAYER,
};

class LobbyWindow : public QMainWindow {
	Q_OBJECT
    private:
	QStackedWidget *screens;
	QWidget *mainScreen;
	QWidget *playScreen;

	CustomizeWindow *customize;
	SettingsWindow *settings;

	QPushButton *playButton;
	QPushButton *customizeButton;
	QPushButton *settingsButton;
	QPushButton *exitButton;

	QPushButton *singleplayerButton;
	QPushButton *multiplayerButton;
	QPushButton *backButton;

	GameMode selectedMode = GameMode::NONE;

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
    * Se inicializa la pantalla para SinglePlayer o Multiplayer
    */
	void setupPlayScreen();

	/*
    * Detiene la música del lobby
    */
	void stopLobbyMusic();

	/*
    * Muestra la pantalla principal
    */
	void showMainScreen();

	/*
    * Muestra la pantalla de las opciones de juego
    */
	void showPlayScreen();

	/*
    * Abre la costumización
    */
	void openCustomize();

	/*
    * Abre la configuración
    */
	void openSettings();

	/*
    * Inicializa el juego según el modo elegido
    */
	void startGame(GameMode mode);

    public:
	/*
    * Crea la vista del lobby
    */
	LobbyWindow();

	/*
    * Devuelve el modo de juego seleccionado
    */
	GameMode getSelectedMode() const;
};

#endif // __LOBBY_WINDOW_H__
