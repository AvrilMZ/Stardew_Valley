#include <cstdlib>
#include <exception>
#include <iostream>

#include "client_launcher.h"

#include <QApplication>

const int ARGC_CLIENT = 1;
const char USAGE[] = "Usage: ./client";

int main(int argc, char *argv[])
{
	if (argc != ARGC_CLIENT) {
		std::cerr << USAGE << std::endl;
		return EXIT_FAILURE;
	}

	QApplication app(argc, argv);
	try {
		ClientLauncher launcher(app);
		if (launcher.connect() && launcher.enter_lobby()) {
			launcher.play();
		}
	} catch (const std::exception &e) {
		std::cerr << "MainClient: " << e.what() << std::endl;
		return EXIT_FAILURE;
	}
	return EXIT_SUCCESS;
}
