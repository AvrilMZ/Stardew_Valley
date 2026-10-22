#include <iostream>

#include "server.h"

#define ARGC_SERVER 2
#define SERVNAME_INDEX 1

int main(const int argc, const char *argv[])
{
	if (argc != ARGC_SERVER) {
		std::cerr
			<< "Invalid call: incorrect number of arguments. Expected: <servicename/port>\n";
		return 1;
	}

	try {
		Server server(argv[SERVNAME_INDEX]);
		server.run();
	} catch (const std::exception &e) {
		std::cerr << "MainServer: " << e.what() << std::endl;
		return 1;
	}

	return 0;
}
