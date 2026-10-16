#ifndef __CLIENT_H__
#define __CLIENT_H__

// #include "../common/queue.h"
// #include "../common/socket.h"

#include "view/SDL/window_config.h"

class Client {
    private:
	// Socket socket;
	// ClientProtocol protocol;

	WindowConfig config;

	Client(const Client &) = delete;
	Client &operator=(const Client &) = delete;

    public:
	// Client(const char *hostname, const char *port);
	Client() = default;

	void run();

	~Client() = default;
};

#endif //__CLIENT_H__
