#include <sys/socket.h>
#include <iostream>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cerrno>
#include <format>
#include <cstring>
#include <unistd.h>
#include "http.h"
#include <fstream>

#define RECV_BUFFER_SIZE	1024

std::vector<std::string> extractResources(char* resources);
bool checkIfFileExists(std::string filename);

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
	
	int reuse = 1;
	if (setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, (void *)&reuse, sizeof(reuse)) == -1) {
		std::cout << "Error when setting socket options: " << std::strerror(errno) << std::endl;
		close(serverSocket);
		return 1;
	}

	if (bind(serverSocket, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
		std::cout << "Error when binding socket: " << std::strerror(errno) << std::endl;
		close(serverSocket);
		return 1;
	}
	if (listen(serverSocket, 5) == -1) {
		std::cout << "Error when listening on socket: " << std::strerror(errno) << std::endl;
		close(serverSocket);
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
		if (methodEnd == nullptr) {
			std::cout << "Error when parsing request" << std::endl;
			if (sendStatusCodeResponse(clientSocket, 400, "Bad Request") == -1) {
				std::cout << "Error when sending status code response: " << std::strerror(errno) << std::endl;
			}
			close(clientSocket);
			continue;
		}
		*methodEnd = '\0';

		char* resources = methodEnd + 2;
		char* resourcesEnd = strchr(resources, ' ');
		if (resourcesEnd == nullptr) {
			std::cout << "Error when parsing request" << std::endl;
			if (sendStatusCodeResponse(clientSocket, 400, "Bad Request") == -1) {
				std::cout << "Error when sending status code response: " << std::strerror(errno) << std::endl;
			}
			close(clientSocket);
			continue;
		}
		*resourcesEnd = '\0';

		char* version = resourcesEnd + 1;
		char* versionEnd = strchr(version, '\r');
		if (versionEnd == nullptr) {
			std::cout << "Error when parsing request" << std::endl;
			if (sendStatusCodeResponse(clientSocket, 400, "Bad Request") == -1) {
				std::cout << "Error when sending status code response: " << std::strerror(errno) << std::endl;
			}
			close(clientSocket);
			continue;
		}
		*versionEnd = '\0';

		std::cout << "Request received: " << method << " /" << resources << " " << version << std::endl;

		if (strcmp(method, "GET") != 0) {
			if (sendStatusCodeResponse(clientSocket, 405, "Method Not Allowed") == -1) {
				std::cout << "Error when sending status code response: " << std::strerror(errno) << std::endl;
			}
			close(clientSocket);
			continue;
		}

		if (strcmp(resources, "index.js") == 0) {
			std::string resource = std::format("data/{}", resources);
			if (!checkIfFileExists(resource)) {
				if (sendStatusCodeResponse(clientSocket, 404, "Not Found") == -1) {
					std::cout << "Error when sending status code response: " << std::strerror(errno) << std::endl;
				}
			} else {
				if (sendJSResponse(clientSocket, resource) == -1) {
					std::cout << "Error when sending js response: " << std::strerror(errno) << std::endl;
				}
			}
			close(clientSocket);
			continue;
		}

		std::vector<std::string> resourcesVector = extractResources(resources);
		if (resourcesVector.empty()) {
			if (sendStatusCodeResponse(clientSocket, 404, "Not Found") == -1) {
				std::cout << "Error when sending status code response: " << std::strerror(errno) << std::endl;
			}
			close(clientSocket);
			continue;
		}

		if (sendHTMLResponse(clientSocket, resourcesVector) == -1) {
			std::cout << "Error when sending html response: " << std::strerror(errno) << std::endl;
		}
		close(clientSocket);
	}

	close(serverSocket);
	std::cout << "Server shut down" << std::endl;
	return 0;
}

std::vector<std::string> extractResources(char* resources) {
	std::vector<std::string> resourcesVector;
	char* token = strtok(resources, "_");
	while (token != nullptr) {
		std::string resource = std::format("data/{}.txt", token);
		token = strtok(nullptr, "_");
		if (checkIfFileExists(resource)) {
			resourcesVector.push_back(resource);
		}
	}
	return resourcesVector;
}

bool checkIfFileExists(std::string filename) {
	std::ifstream file(filename);
	return file.good();
}
