#ifndef __CLIENT_H__
#define __CLIENT_H__

#include "../common/socket.h"
#include "../common/queue.h"

class Client {
    private:
	// Socket socket;
	// ClientProtocol protocol;

	Client(const Client &) = delete;
	Client &operator=(const Client &) = delete;

    public:
	// Client(const char *hostname, const char *port);
	Client();

	void run();

	~Client();
};

#endif //__CLIENT_H__
