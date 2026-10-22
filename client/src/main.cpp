#include <exception>
#include <iostream>

#include "client.h"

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

	try {
		Client client(argv[HOSTNAME_INDEX], argv[SERVNAME_INDEX]);
		client.run();
	} catch (const std::exception &e) {
		std::cerr << "MainClient: " << e.what() << std::endl;
		return 1;
	}

	return 0;
}
