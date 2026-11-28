#include <exception>
#include <iostream>
#include <cstdlib>

#include "client.h"

#include <QApplication>
#include <QMessageBox>

#include "lobby/lobby_window.h"
#include "lobby/loading_window.h"
#include "lobby/style.h"

#define ARGC_CLIENT 3
#define HOSTNAME_INDEX 1
#define SERVNAME_INDEX 2

const QString LOST_CONNECTION_TITLE = "Connection lost";
const QString LOST_CONNECTION_TEXT =
	"The connection to the server was closed.\nThe game will now exit.";

void show_lost_connection()
{
	QMessageBox box(QMessageBox::Warning, LOST_CONNECTION_TITLE,
			LOST_CONNECTION_TEXT);
	Style::stylizeDialog(box);
	box.exec();
}

int main(int argc, char *argv[])
{
	if (argc != ARGC_CLIENT) {
		std::cerr
			<< "Invalid call: incorrect number of arguments. Expected: <hostname> <servicename/port>\n";
		return EXIT_FAILURE;
	}

	QApplication app(argc, argv);

	try {
		Client client(argv[HOSTNAME_INDEX], argv[SERVNAME_INDEX]);

		LobbyWindow lobby(client.get_lobby_handler());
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
