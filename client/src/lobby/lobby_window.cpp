#include "lobby_window.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QPixmap>
#include <QUrl>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QApplication>

#define VOLUMEN 0.5

LobbyWindow::LobbyWindow()
	: screens(new QStackedWidget(this))
	, customize(nullptr)
	, settings(nullptr)
	, lobbyMusic(new QMediaPlayer(this))
	, audioOutput(new QAudioOutput(this))
{
	setWindowTitle("Stardew Valley");
	resize(LOBBY_WIDTH, LOBBY_HEIGHT);
	setMinimumSize(LOBBY_WIDTH, LOBBY_HEIGHT);
	lobbyMusic->setAudioOutput(audioOutput);
	audioOutput->setVolume(VOLUMEN);
	lobbyMusic->setSource(QUrl(
		"qrc:/sound/free_sound_786273__sergequadrado__menu-music.mp3"));
	lobbyMusic->setLoops(QMediaPlayer::Infinite);
	setupMainScreen();
	setupPlayScreen();
	screens->addWidget(mainScreen);
	screens->addWidget(playScreen);
	setCentralWidget(screens);
	showMainScreen();
	lobbyMusic->play();
}

void LobbyWindow::stopLobbyMusic()
{
	lobbyMusic->stop();
}

void LobbyWindow::addBackground(QWidget *screen, const QString &img,
				const QString &nameScreen)
{
	screen->setObjectName(nameScreen);
	// clang-format off
	screen->setStyleSheet(QString(
        "QWidget#%1 {"
		"border-image: url(%2) 0 0 0 0 stretch stretch;"
		"}"
    ).arg(nameScreen, img));
	// clang-format on
}

void LobbyWindow::stylizeButton(QPushButton* button) {
    button->setFixedSize(BUTTON_WIDTH, BUTTON_HEIGHT);
    // clang-format off
    QString buttonStyle = R"(
        QPushButton {
            background-color: #8B5A2B;
            color: #FFF4D6;
            border: 3px solid #D6A65C;
            border-radius: 8px;
            font-size: 18px;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #A8733D;
            border: 3px solid #FFE09A;
        }
        QPushButton:pressed {
            background-color: #65401F;
        }
    )";
    // clang-format on
    button->setStyleSheet(buttonStyle);
}

void LobbyWindow::openCustomize()
{
	if (!customize) {
		customize = new CustomizeWindow();
	}
	customize->show();
}

void LobbyWindow::openSettings()
{
	if (!settings) {
		settings = new SettingsWindow();
	}
	settings->show();
}

void LobbyWindow::showMainScreen()
{
	screens->setCurrentWidget(mainScreen);
}

void LobbyWindow::showPlayScreen()
{
	screens->setCurrentWidget(playScreen);
}

void LobbyWindow::startGame(GameMode mode)
{
	stopLobbyMusic();
	selectedMode = mode;
	close();
	QApplication::quit();
}

void LobbyWindow::setupMainScreen()
{
	mainScreen = new QWidget();
	addBackground(mainScreen, ":/img/Stardew-Valley-Fondo-Lobby.png",
		      "mainScreen");

	playButton = new QPushButton("Jugar");
	customizeButton = new QPushButton("Customizar");
	settingsButton = new QPushButton("Configuración");
	exitButton = new QPushButton("Salir");

	stylizeButton(playButton);
	stylizeButton(customizeButton);
	stylizeButton(settingsButton);
	stylizeButton(exitButton);

	QWidget *buttonContainer = new QWidget(mainScreen);
	QHBoxLayout *layout = new QHBoxLayout(buttonContainer);
	layout->setSpacing(20);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->addWidget(playButton);
	layout->addWidget(customizeButton);
	layout->addWidget(settingsButton);
	layout->addWidget(exitButton);

	QVBoxLayout *mainLayout = new QVBoxLayout(mainScreen);
	mainLayout->addStretch(4);
	mainLayout->addWidget(buttonContainer, 0, Qt::AlignHCenter);
	mainLayout->addStretch(1);

	connect(playButton, &QPushButton::clicked, this,
		&LobbyWindow::showPlayScreen);
	connect(customizeButton, &QPushButton::clicked, this,
		&LobbyWindow::openCustomize);
	connect(settingsButton, &QPushButton::clicked, this,
		&LobbyWindow::openSettings);
	connect(exitButton, &QPushButton::clicked, this, &LobbyWindow::close);
}

void LobbyWindow::setupPlayScreen()
{
	playScreen = new QWidget();
	addBackground(playScreen, ":/img/fondo_lobby.png", "playScreen");

	singleplayerButton = new QPushButton("Un jugador");
	multiplayerButton = new QPushButton("Multijugador");
	backButton = new QPushButton("Volver");

	stylizeButton(singleplayerButton);
	stylizeButton(multiplayerButton);
	stylizeButton(backButton);

	QWidget *buttonContainer = new QWidget(playScreen);
	QVBoxLayout *layout = new QVBoxLayout(buttonContainer);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->addWidget(singleplayerButton);
	layout->addWidget(multiplayerButton);
	layout->addWidget(backButton);

	QVBoxLayout *playLayout = new QVBoxLayout(playScreen);
	playLayout->addStretch();
	playLayout->addWidget(buttonContainer, 0, Qt::AlignHCenter);
	playLayout->addStretch();
	playScreen->setLayout(playLayout);

	connect(singleplayerButton, &QPushButton::clicked, this,
		[this]() { startGame(GameMode::SINGLEPLAYER); });
	connect(multiplayerButton, &QPushButton::clicked, this,
		[this]() { startGame(GameMode::MULTIPLAYER); });
	connect(backButton, &QPushButton::clicked, this,
		&LobbyWindow::showMainScreen);
}

GameMode LobbyWindow::getSelectedMode() const
{
	return selectedMode;
}
