#include "http.h"
#include <sys/socket.h>
#include <cstring>
#include <format>
#include <iostream>

int sendStatusCodeResponse(int clientSocket, int statusCode) {
	std::string response = std::format(
		"HTTP/1.1 {}\r\n"
		"Content-Length: 0\r\n\r\n", statusCode
	);
	return send(clientSocket, response.c_str(), response.size(), 0);
}

int sendFileContentResponse(int clientSocket, const char* const filename) {
	const char* const response =
		"HTTP/1.1 200 OK\r\n"
		"Content-Type: text/html\r\n"
		"Transfer-Encoding: chuncked\r\n"
		"\r\n"
		"<b>Hi there</b>";
	return send(clientSocket, response, strlen(response), 0);
}

