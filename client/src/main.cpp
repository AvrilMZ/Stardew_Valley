#include <exception>
#include <iostream>

#include "client.h"

#include <QApplication>
#include <QSize>
#include <QTimer>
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
		const QSize lobby_size = lobby.size();
		LoadingWindow loading(lobby_size);
        loading.show();

		std::exception_ptr error;
		QTimer::singleShot(0, &app, [&]() {
			try {
				client.run([&loading]() { loading.close(); });
			} catch (...) {
				error = std::current_exception();
			}
			QApplication::quit();
		});
		app.exec();
		if (error) {
			std::rethrow_exception(error);
		}
	} catch (const std::exception &e) {
		std::cerr << "MainClient: " << e.what() << std::endl;
		return 1;
	}

	return 0;
}
