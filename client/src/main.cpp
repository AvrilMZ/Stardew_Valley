#include <iostream>
#include <cstdlib>

#include "client.h"

// int main(int argc, char *argv[])

int main()
{
	try {
		Client client;
		client.run();
	} catch (const std::exception &e) {
		std::cerr << "Error: " << e.what() << std::endl;
		return EXIT_FAILURE;
	}
	return EXIT_SUCCESS;
}
