#include <sys/socket.h>
#include <iostream>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <unistd.h>

#define RECV_BUFFER_SIZE	256

int main() {
	struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(8000);
	addr.sin_addr.s_addr = htonl(INADDR_ANY);

	int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
	if (serverSocket == -1) {
		std::cout << "Error when creating socket: " << std::strerror(errno) << std::endl;
		return 1;
	}
	if (bind(serverSocket, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
		std::cout << "Error when binding socket: " << std::strerror(errno) << std::endl;
		return 1;
	}
	if (listen(serverSocket, 5) == -1) {
		std::cout << "Error when listening on socket: " << std::strerror(errno) << std::endl;
		return 1;
	}

	std::cout << "Listening on port 8000" << std::endl;
	
	char buffer[RECV_BUFFER_SIZE] = {0};
	while (true) {
		int clientSocket = accept(serverSocket, nullptr, nullptr);
		if (clientSocket == -1) {
			std::cout << "Error when accepting on socket: " << std::strerror(errno) << std::endl;
			break;
		}

		int bytesReceived = recv(clientSocket, buffer, RECV_BUFFER_SIZE, 0);
		if (bytesReceived == -1) {
			std::cout << "Error when receiving on client socket: " << std::strerror(errno) << std::endl;
			break;
		}

		for (int i = 0; i < bytesReceived; ++i) {
			std::cout << buffer[i];
		}
		std::cout << std::endl;

		char* methodEnd = strchr(buffer, ' ');
		*methodEnd = '\0';
		if (strcmp(buffer, "GET") != 0) {
			const char* const response =
				"HTTP/1.1 405 Method Not Allowed\r\n"
				"Content-Length: 0\r\n\r\n";
			int bytesSent = send(clientSocket, response, strlen(response), 0);
			close(clientSocket);
			if (bytesSent == -1) {
				std::cout << "Error when sending on client socket: " << std::strerror(errno) << std::endl;
				break;
			}
			continue;
		}

		char* resource = buffer + 5;
		char* end = strchr(resource, ' ');
		*end = '\0';
		std::cout << resource << std::endl;

		close(clientSocket);
	}

	close(serverSocket);
	return 0;
}
