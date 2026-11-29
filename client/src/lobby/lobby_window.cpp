#include "lobby_window.h"

#include <QComboBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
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
#include <functional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#define VOLUMEN 0.25

namespace
{

using LoginStatus = LobbyHandler::LoginStatus;
using JoinMatchStatus = LobbyHandler::JoinMatchStatus;
using MatchesAndWorlds = std::pair<std::vector<LobbyHandler::MatchSummary>,
				   std::vector<LobbyHandler::WorldSummary> >;

const std::unordered_map<LoginStatus, const char *> LOGIN_ERRORS = {
	{ LoginStatus::INVALID_USERNAME, "El nombre de usuario no es válido." },
	{ LoginStatus::ALREADY_CONNECTED, "Ese usuario ya está conectado." },
};

QString login_error_text(const LoginStatus status)
{
	const auto it = LOGIN_ERRORS.find(status);
	if (it == LOGIN_ERRORS.end()) {
		return QString::fromUtf8("No se pudo iniciar sesión.");
	}
	return QString::fromUtf8(it->second);
}

const std::unordered_map<JoinMatchStatus, const char *> JOIN_ERRORS = {
	{ JoinMatchStatus::WORLD_NOT_FOUND, "No existe ese mundo." },
	{ JoinMatchStatus::MATCH_NOT_FOUND,
	  "No existe una partida con ese código." },
	{ JoinMatchStatus::MATCH_FULL, "La partida está llena." },
	{ JoinMatchStatus::PLAYER_NAME_TAKEN,
	  "Ese nombre ya está en uso en la partida." },
	{ JoinMatchStatus::NOT_MEMBER, "No sos miembro de esta partida." },
	{ JoinMatchStatus::ALREADY_MEMBER, "Ya sos miembro de esta partida." },
};

QString join_error_text(const JoinMatchStatus status)
{
	const auto it = JOIN_ERRORS.find(status);
	if (it == JOIN_ERRORS.end()) {
		return QString::fromUtf8("No se pudo entrar a la partida.");
	}
	return QString::fromUtf8(it->second);
}
} // namespace

LobbyWindow::LobbyWindow(LobbyHandler &handler)
	: handler(handler)
	, screens(new QStackedWidget(this))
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
	askUsername();
}

bool LobbyWindow::entered_match() const
{
	return entered;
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

void LobbyWindow::askUsername()
{
	QDialog dialog(this);
	dialog.setWindowTitle("Bienvenido a Stardew Valley");
	dialog.setFixedSize(350, 180);

	QLabel *label = new QLabel("Inserte un nombre de usuario:");
	QLineEdit *usernameInput = new QLineEdit();
	usernameInput->setPlaceholderText("Nombre de usuario...");

	QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok);
	QVBoxLayout *layout = new QVBoxLayout(&dialog);
	layout->addWidget(label);
	layout->addWidget(usernameInput);
	layout->addWidget(buttons);

	connect(buttons, &QDialogButtonBox::accepted, &dialog,
		&QDialog::accept);

	Style::stylizeDialog(dialog);
	while (true) {
		if (dialog.exec() != QDialog::Accepted) {
			// Se cierra cuando vuelva el event loop: este método
			// también se llama desde el constructor.
			QTimer::singleShot(0, this, &QWidget::close);
			return;
		}
		username = usernameInput->text().trimmed();
		if (!username.isEmpty()) {
			break;
		}
		QMessageBox::warning(&dialog, "Nombre inválido",
				     "Debes ingresar un nombre de usuario.");
	}
	runRequest<LoginStatus>(
		[&lobby = handler, name = username.toStdString()]() {
			return lobby.login(name);
		},
		[this](const LoginStatus &status) {
			if (status == LoginStatus::OK) {
				lobbyMusic->play();
				return;
			}
			QMessageBox::warning(this, "No se pudo ingresar",
					     login_error_text(status));
			askUsername();
		});
}

void LobbyWindow::cancelPendingAction()
{
	pendingAction = PendingAction::NONE;
	pendingMatchCode.clear();
	pendingMatchName.clear();
	pendingWorldName.clear();
}

void LobbyWindow::enterMatch()
{
	entered = true;
	stopLobbyMusic();
	close();
	QApplication::quit();
}

void LobbyWindow::finishCustomization(
	const QString &characterName,
	const Customization::Appearance &appearance)
{
	if (characterName.trimmed().isEmpty()) {
		QMessageBox::warning(
			this, "Nombre inválido",
			"Debés ingresar un nombre para tu personaje.");
		return;
	}
	selectedAppearance = appearance;
	const Customization::Character character = {
		characterName.trimmed().toStdString(), selectedAppearance
	};
	// El pedido corre en otro hilo: se capturan copias de los datos y
	// solo el handler por referencia.
	std::function<JoinMatchStatus()> request;
	if (pendingAction == PendingAction::CREATE) {
		request = [&lobby = handler,
			   name = pendingMatchName.toStdString(),
			   world = pendingWorldName.toStdString(),
			   character]() {
			return lobby.create(name, world, character);
		};
	} else if (pendingAction == PendingAction::JOIN) {
		request = [&lobby = handler,
			   code = pendingMatchCode.toStdString(),
			   character]() { return lobby.join(code, character); };
	} else {
		return;
	}
	runRequest<JoinMatchStatus>(
		request, [this](const JoinMatchStatus &status) {
			if (status != JoinMatchStatus::OK) {
				QMessageBox::warning(
					this,
					"No se pudo ingresar a la partida",
					join_error_text(status));
				return;
			}
			pendingAction = PendingAction::NONE;
			enterMatch();
		});
}

void LobbyWindow::createGame(const QString &name, const QString &world)
{
	pendingMatchName = name;
	pendingWorldName = world;
	pendingAction = PendingAction::CREATE;
	openCustomize();
}

void LobbyWindow::joinGame(const QString &code)
{
	pendingMatchCode = code;
	pendingAction = PendingAction::JOIN;
	openCustomize();
}

void LobbyWindow::resumeGame(int gameIndex)
{
	if (gameIndex < 0 ||
	    gameIndex >= static_cast<int>(availableMatches.size())) {
		return;
	}
	runRequest<JoinMatchStatus>(
		[&lobby = handler, matchId = availableMatches[gameIndex].id]() {
			return lobby.resume(matchId);
		},
		[this](const JoinMatchStatus &status) {
			if (status != JoinMatchStatus::OK) {
				QMessageBox::warning(
					this, "No se pudo retomar la partida",
					join_error_text(status));
				return;
			}
			enterMatch();
		});
}

void LobbyWindow::openGames()
{
	if (!games) {
		games = new GamesWindow();
		screens->addWidget(games);
		Style::addBackground(games, IMG::BACKGROUND, "gamesWindow");
		connect(games, &GamesWindow::backRequested, this,
			&LobbyWindow::showMainScreen);
		connect(games, &GamesWindow::createGameRequested, this,
			&LobbyWindow::createGame);
		connect(games, &GamesWindow::joinGameRequested, this,
			&LobbyWindow::joinGame);
		connect(games, &GamesWindow::resumeGameRequested, this,
			&LobbyWindow::resumeGame);
	}
	// Se muestra la pantalla enseguida; las listas se completan cuando
	// responde el servidor.
	screens->setCurrentWidget(games);
	runRequest<MatchesAndWorlds>(
		[&lobby = handler]() {
			return MatchesAndWorlds{ lobby.list_matches(),
						 lobby.list_worlds() };
		},
		[this](const MatchesAndWorlds &lists) {
			availableMatches = lists.first;
			games->setMatches(availableMatches);
			games->setWorlds(lists.second);
		});
}

void LobbyWindow::openCustomize()
{
	if (!customize) {
		customize = new CustomizeWindow();
		screens->addWidget(customize);
		addBackground(customize, IMG::BACKGROUND, "customizeWindow");
		connect(customize, &CustomizeWindow::backRequested, this,
			[this]() {
				cancelPendingAction();
				showMainScreen();
			});
		connect(customize, &CustomizeWindow::appearanceSaved, this,
			&LobbyWindow::finishCustomization);
	}
	screens->setCurrentWidget(customize);
}

void LobbyWindow::openSettings()
{
	if (!settings) {
		settings = new SettingsWindow(audioOutput->volume(), this);
		screens->addWidget(settings);
		addBackground(settings, IMG::BACKGROUND, "settingsWindow");
		connect(settings, &SettingsWindow::backRequested, this,
			&LobbyWindow::showMainScreen);
		connect(settings, &SettingsWindow::volumeChanged, audioOutput,
			&QAudioOutput::setVolume);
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
	addBackground(mainScreen, IMG::LOBBY_BACKGROUND, "mainScreen");

	const QSize buttonSize(135, 125);
	const QRect buttonRect(1, 0, 133, 125);
	playButton = Style::createSpriteButton(IMG::BUTTON_WITHOUT_TEXT,
					       buttonRect, buttonSize, false,
					       "PLAY");
	settingsButton = Style::createSpriteButton(IMG::BUTTON_WITHOUT_TEXT,
						   buttonRect, buttonSize,
						   false, "CONF");
	exitButton = Style::createSpriteButton(IMG::BUTTON_WITHOUT_TEXT,
					       buttonRect, buttonSize, false,
					       "EXIT");

	QWidget *buttonContainer = new QWidget(mainScreen);
	QHBoxLayout *layout = new QHBoxLayout(buttonContainer);
	layout->setSpacing(20);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->addWidget(playButton);
	layout->addWidget(settingsButton);
	layout->addWidget(exitButton);

	QVBoxLayout *mainLayout = new QVBoxLayout(mainScreen);
	mainLayout->addStretch(4);
	mainLayout->addWidget(buttonContainer, 0, Qt::AlignHCenter);
	mainLayout->addStretch(1);

	connect(playButton, &QPushButton::clicked, this,
		&LobbyWindow::openGames);
	connect(settingsButton, &QPushButton::clicked, this,
		&LobbyWindow::openSettings);
	connect(exitButton, &QPushButton::clicked, this, &LobbyWindow::close);
}

std::string LobbyWindow::getUsername() const
{
	return username.toStdString();
}
