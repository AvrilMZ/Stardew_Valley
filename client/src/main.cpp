#include <exception>
#include <iostream>
#include <cstdlib>
#include <memory>
#include <optional>
#include <string>

#include "client.h"

#include <QApplication>
#include <QMessageBox>

#include "lobby/connect_window.h"
#include "lobby/lobby_window.h"
#include "lobby/loading_window.h"
#include "lobby/style.h"

// The host and the port are asked in the first screen.
#define ARGC_CLIENT 1

const QString LOST_CONNECTION_TITLE = "Connection lost";
const QString LOST_CONNECTION_TEXT = "The connection to the server was closed.";

void show_lost_connection()
{
	QMessageBox box(QMessageBox::Warning, LOST_CONNECTION_TITLE,
			LOST_CONNECTION_TEXT);
	Style::stylizeDialog(box);
	box.show();
	QApplication::exec();
}

// A rejected login drops the connection, so the next try starts again.
std::optional<LobbyHandler::LoginStatus>
connect_and_login(std::unique_ptr<Client> &client, const std::string &host,
		  const std::string &port, const std::string &username)
{
	try {
		client = std::make_unique<Client>(host.c_str(), port.c_str());
	} catch (const std::exception &) {
		return std::nullopt;
	}
	LobbyHandler::LoginStatus status =
		client->get_lobby_handler().login(username);
	if (status != LobbyHandler::LoginStatus::OK) {
		client.reset();
	}
	return status;
}

int main(int argc, char *argv[])
{
	if (argc != ARGC_CLIENT) {
		std::cerr << "Invalid call: the client takes no arguments.\n";
		return EXIT_FAILURE;
	}

	QApplication app(argc, argv);

	try {
		std::unique_ptr<Client> connected;
		ConnectWindow connect_window(
			[&connected](const std::string &host,
				     const std::string &port,
				     const std::string &username) {
				return connect_and_login(connected, host, port,
							 username);
			});
		connect_window.show();
		app.exec();
		if (!connect_window.isConnected()) {
			return EXIT_SUCCESS;
		}
		Client &client = *connected;

		LobbyWindow lobby(client.get_lobby_handler(),
				  connect_window.getUsername());
		lobby.show();
		app.exec();
		if (!lobby.entered_match()) {
			return EXIT_SUCCESS;
		}
		LoadingWindow loading(lobby.size());
		loading.show();
		loading.close();
		client.run();
		if (client.lost_connection()) {
			show_lost_connection();
		}
	} catch (const std::exception &e) {
		std::cerr << "MainClient: " << e.what() << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}
