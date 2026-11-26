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
#include <QFutureWatcher>
#include <QMessageBox>
#include <QtConcurrent/QtConcurrentRun>
#include <exception>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "customize_window.h"
#include "settings_window.h"
#include "games_window.h"
#include "client/src/net/lobby_handler.h"
#include "common/customization/character.h"
#include "img_paths.h"

#define LOBBY_WIDTH 900
#define LOBBY_HEIGHT 600
#define BUTTON_WIDTH 200
#define BUTTON_HEIGHT 60

enum class PendingAction { NONE, CREATE, JOIN };

class LobbyWindow : public QMainWindow {
	Q_OBJECT
    private:
	bool entered = false;
	LobbyHandler &handler;

	QStackedWidget *screens;
	QWidget *mainScreen;

	GamesWindow *games;
	std::vector<LobbyHandler::MatchSummary> availableMatches;
	CustomizeWindow *customize;
	SettingsWindow *settings;

	QPushButton *playButton;
	QPushButton *settingsButton;
	QPushButton *exitButton;

	QString username;
	Customization::Appearance selectedAppearance{
		Customization::Hair::HAIR_1,   Customization::Shirt::SHIRT_1,
		Customization::Pants::PANTS_1, Customization::Accessory::NONE,
		Customization::Hat::NONE,      { 80, 45, 25 }
	};
	QString pendingMatchCode;
	QString pendingMatchName;
	QString pendingWorldName;
	PendingAction pendingAction = PendingAction::NONE;

	QMediaPlayer *lobbyMusic;
	QAudioOutput *audioOutput;

	/*
    * Agrega el fondo de la pantalla
    */
	void addBackground(QWidget *screen, const QString &img,
			   const QString &nameScreen);

	/*
    * Se inicializa la pantalla principal
    */
	void setupMainScreen();

	/*
    * Detiene la música del lobby
    */
	void stopLobbyMusic();

	/*
	* Ejecuta `request` (un pedido al servidor) en otro hilo para que la
	* ventana no se congele mientras espera la respuesta. Mientras tanto el
	* lobby queda deshabilitado, así hay un solo pedido en vuelo a la vez.
	* Cuando llega la respuesta llama a `onDone` en el hilo de Qt. Si falla
	* la conexión muestra un error y no llama a `onDone`.
	*/
	template <typename T>
	void runRequest(std::function<T()> request,
			std::function<void(const T &)> onDone);

	/*
	* Pide el nombre de usuario y hace el login. Si el servidor lo rechaza,
	* lo vuelve a pedir. Si se cancela el diálogo, cierra el lobby.
	*/
	void askUsername();

	/*
	* Marca que se entró a la partida y cierra el lobby
	*/
	void enterMatch();

	/*
	* Termina la customización
	*/
	void finishCustomization(const QString &characterName,
				 const Customization::Appearance &appearance);

	/*
	* Cancela la acción pendiente
	*/
	void cancelPendingAction();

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
	void createGame(const QString &name, const QString &world);

	/*
	* Se une a una partida existente
	*/
	void joinGame(const QString &code);

	/*
	* Retoma una partida a la cual se unió anteriormente
	*/
	void resumeGame(int gameIndex);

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
	* Devuelve el nombre de usuario
	*/
	std::string getUsername() const;
};

// Al ser un template, la definición tiene que estar en el header.
template <typename T>
void LobbyWindow::runRequest(std::function<T()> request,
			     std::function<void(const T &)> onDone)
{
	screens->setEnabled(false);
	QFutureWatcher<T> *watcher = new QFutureWatcher<T>(this);
	// Se conecta antes de setFuture para no perder la señal si el pedido
	// termina enseguida.
	connect(watcher, &QFutureWatcher<T>::finished, this,
		[this, watcher, onDone]() {
			screens->setEnabled(true);
			watcher->deleteLater();
			std::optional<T> result;
			try {
				// Relanza acá la excepción que haya tirado el
				// pedido en el otro hilo.
				result = watcher->result();
			} catch (const std::exception &) {
				QMessageBox::warning(
					this, "Error de conexión",
					"No se pudo comunicar con el servidor.");
				return;
			}
			onDone(result.value());
		});
	watcher->setFuture(QtConcurrent::run(std::move(request)));
}

#endif // __LOBBY_WINDOW_H__
