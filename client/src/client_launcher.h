#ifndef __CLIENT_LAUNCHER_H__
#define __CLIENT_LAUNCHER_H__

#include <memory>
#include <optional>
#include <string>

#include "client.h"

#include <QApplication>
#include <QWidget>

#include "lobby/connect_window.h"
#include "lobby/loading_window.h"
#include "lobby/lobby_window.h"

// Goes through the screens of the client: connection, lobby and match.
// Owns every window.
class ClientLauncher {
    private:
	using LoginStatus = LobbyHandler::LoginStatus;

	QApplication &app;
	std::unique_ptr<Client> client;
	ConnectWindow connect_window;
	std::optional<LobbyWindow> lobby;
	std::optional<LoadingWindow> loading;

	// A rejected login drops the connection, so the next try starts again.
	std::optional<LoginStatus>
	connect_and_login(const std::string &host, const std::string &port,
			  const std::string &username);
	void show_and_wait(QWidget &window);
	void show_lost_connection();

	ClientLauncher(const ClientLauncher &) = delete;
	ClientLauncher &operator=(const ClientLauncher &) = delete;

    public:
	explicit ClientLauncher(QApplication &app);

	bool connect();
	bool enter_lobby();
	void play();

	~ClientLauncher() = default;
};

#endif // __CLIENT_LAUNCHER_H__
