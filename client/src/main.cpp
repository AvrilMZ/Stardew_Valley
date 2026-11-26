#include <exception>
#include <iostream>

#include "client.h"

#include <QApplication>
#include "lobby/lobby_window.h"
#include "lobby/loading_window.h"

#define ARGC_CLIENT 3
#define HOSTNAME_INDEX 1
#define SERVNAME_INDEX 2

int main(int argc, char *argv[])
{
	if (argc != ARGC_CLIENT) {
		std::cerr
			<< "Invalid call: incorrect number of arguments. Expected: <hostname> <servicename/port>\n";
		return 1;
	}

	QApplication app(argc, argv);

	try {
		Client client(argv[HOSTNAME_INDEX], argv[SERVNAME_INDEX]);

		LobbyWindow lobby(client.get_lobby_handler());
		lobby.show();
		app.exec();
		if (!lobby.entered_match()) {
			return 0;
		}
		LoadingWindow loading(lobby.size());
		loading.show();
		loading.close();
		client.run();
	} catch (const std::exception &e) {
		std::cerr << "MainClient: " << e.what() << std::endl;
		return 1;
	}

	return 0;
}
