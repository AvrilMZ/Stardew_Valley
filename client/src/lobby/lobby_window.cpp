#include "lobby_window.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QPixmap>
#include <QUrl>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QApplication>
#include <QDialog>
#include <QLineEdit>
#include <QLabel>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QTimer>
#include <QString>
#include <string>

#define VOLUMEN 0.25

LobbyWindow::LobbyWindow()
	: screens(new QStackedWidget(this))
	, games(nullptr)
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
	screens->addWidget(mainScreen);
	setCentralWidget(screens);
	showMainScreen();
	if (!askUsername()) {
		QTimer::singleShot(0, this, &QWidget::close);
		return;
	}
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
	screen->setStyleSheet(QString(R"(
		QWidget#%1 {
			border-image: url(%2) 0 0 0 0 stretch stretch;
		}
	)").arg(nameScreen, img));
	// clang-format on
	screen->setAttribute(Qt::WA_StyledBackground, true);
}

void LobbyWindow::stylizeButton(QPushButton *button)
{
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

bool LobbyWindow::askUsername()
{
	QDialog dialog(this);
	dialog.setWindowTitle("Bienvenido a Stardew Valley");
	dialog.setFixedSize(350, 180);

	QLabel *label = new QLabel("Inserte un nombre de usuario:");
	QLineEdit *usernameInput = new QLineEdit();
	usernameInput->setPlaceholderText("Nombre de usuario...");

	QDialogButtonBox *buttons = new QDialogButtonBox(
		QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
	QVBoxLayout *layout = new QVBoxLayout(&dialog);
	layout->addWidget(label);
	layout->addWidget(usernameInput);
	layout->addWidget(buttons);

	connect(buttons, &QDialogButtonBox::accepted, &dialog,
		&QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, &dialog,
		&QDialog::reject);

	// clang-format off
    dialog.setStyleSheet(R"(
        QDialog {
            background-color: #EBDDBD;
        }

        QLabel {
            color: #65401F;
            font-size: 16px;
            font-weight: bold;
        }

        QLineEdit {
            background-color: #FFF4D6;
            color: #65401F;
            border: 2px solid #D6A65C;
            border-radius: 6px;
            padding: 7px;
        }

        QPushButton {
            background-color: #8B5A2B;
            color: #FFF4D6;
            border: 2px solid #D6A65C;
            border-radius: 6px;
            padding: 6px 15px;
            font-weight: bold;
        }

        QPushButton:hover {
            background-color: #A8733D;
        }
    )");
		// clang-format on
		while (true)
	{
		if (dialog.exec() != QDialog::Accepted) {
			return false;
		}
		username = usernameInput->text().trimmed();
		if (!username.isEmpty()) {
			return true;
		}
		QMessageBox::warning(&dialog, "Nombre inválido",
				     "Debes ingresar un nombre de usuario.");
	}
}

void LobbyWindow::createGame()
{
	selectedAction = LobbyAction::CREATE_MATCH;
	stopLobbyMusic();
	close();
	QApplication::quit();
}

void LobbyWindow::joinGame(int gameIndex)
{
	selectedAction = LobbyAction::JOIN_MATCH;
	(void)gameIndex;
	stopLobbyMusic();
	close();
	QApplication::quit();
}

void LobbyWindow::openGames()
{
	if (!games) {
		games = new GamesWindow();
		screens->addWidget(games);
		connect(games, &GamesWindow::backRequested, this,
			&LobbyWindow::showMainScreen);
		connect(games, &GamesWindow::createGameRequested, this,
			&LobbyWindow::createGame);
		connect(games, &GamesWindow::joinGameRequested, this,
			&LobbyWindow::joinGame);
	}
	screens->setCurrentWidget(games);
}

void LobbyWindow::openCustomize()
{
	if (!customize) {
		customize = new CustomizeWindow();
		screens->addWidget(customize);
		addBackground(customize, ":/img/fondo_lobby.png",
			      "customizeWindow");
		connect(customize, &CustomizeWindow::backRequested, this,
			&LobbyWindow::showMainScreen);
		connect(customize, &CustomizeWindow::appearanceSaved, this,
			[this](const CharacterAppearance &appearance) {
				selectedAppearance = appearance;
				Appearance selected =
					customize->getSelectedAppearance();
				playerAppearances.down = selected;
			});
	}
	screens->setCurrentWidget(customize);
}

void LobbyWindow::openSettings()
{
	if (!settings) {
		settings = new SettingsWindow();
		screens->addWidget(settings);
	}
	screens->setCurrentWidget(settings);
}

void LobbyWindow::showMainScreen()
{
	show();
	screens->setCurrentWidget(mainScreen);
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
		&LobbyWindow::openGames);
	connect(customizeButton, &QPushButton::clicked, this,
		&LobbyWindow::openCustomize);
	connect(settingsButton, &QPushButton::clicked, this,
		&LobbyWindow::openSettings);
	connect(exitButton, &QPushButton::clicked, this, &LobbyWindow::close);
}

LobbyAction LobbyWindow::getSelectedAction() const
{
	return selectedAction;
}

std::string LobbyWindow::getUsername() const
{
	return username.toStdString();
}
