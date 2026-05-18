#include <sys/socket.h>
#include <iostream>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cerrno>
#include <format>
#include <cstring>
#include <unistd.h>
#include "http.h"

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
	
	while (true) {
		int clientSocket = accept(serverSocket, nullptr, nullptr);
		if (clientSocket == -1) {
			std::cout << "Error when accepting on socket: " << std::strerror(errno) << std::endl;
			break;
		}

		char buffer[RECV_BUFFER_SIZE] = {0};
		int bytesReceived = recv(clientSocket, buffer, RECV_BUFFER_SIZE, 0);
		if (bytesReceived == -1) {
			std::cout << "Error when receiving on client socket: " << std::strerror(errno) << std::endl;
			close(clientSocket);
			continue;
		}

		char* method = buffer;
		char* methodEnd = strchr(buffer, ' ');
		*methodEnd = '\0';

		char* resource = methodEnd + 2;
		char* resourceEnd = strchr(resource, ' ');
		*resourceEnd = '\0';

		char* version = resourceEnd + 1;
		char* versionEnd = strchr(version, '\r');
		*versionEnd = '\0';

		std::cout << "Request received: " << method << " /" << resource << " " << version << std::endl;

		if (strcmp(method, "GET") != 0) {
			if (sendStatusCodeResponse(clientSocket, 405) == -1) {
				std::cout << "Error when sending status code response: " << std::strerror(errno) << std::endl;
			}
			close(clientSocket);
			continue;
		}

		if (strlen(resource) == 0) {
			if (sendStatusCodeResponse(clientSocket, 404) == -1) {
				std::cout << "Error when sending status code response: " << std::strerror(errno) << std::endl;
			}
			close(clientSocket);
			continue;
		}

		std::string resourceFilename = std::format("data/{}.txt", resource);
		if (sendFileContentResponse(clientSocket, resourceFilename.c_str()) == -1) {
			std::cout << "Error when sending file content: " << std::strerror(errno) << std::endl;
		}
		close(clientSocket);
	}

	close(serverSocket);
	return 0;
}
