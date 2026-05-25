#include "http.h"
#include <sys/socket.h>
#include <ios>
#include <cstring>
#include <format>
#include <iostream>
#include <fstream>

#define HELPER_BUFFER_SIZE	320
#define FILE_BUFFER_SIZE	256

int sendChunk(int clientSocket, char helperBuffer[], const char* const contentBuffer, int bytesCount);
int sendFileContent(int clientSocket, char helperBuffer[], char* contentBuffer, std::string filename);

int sendStatusCodeResponse(int clientSocket, int statusCode, const char* const message) {
	std::string response = std::format(
		"HTTP/1.1 {} {}\r\n"
		"Content-Length: 0\r\n\r\n", statusCode, message
	);
	return send(clientSocket, response.c_str(), response.size(), 0);
}

int sendHTMLResponse(int clientSocket, std::vector<std::string> resources) {
	const char* const response =
		"HTTP/1.1 200 OK\r\n"
		"Content-Type: text/html\r\n"
		"Transfer-Encoding: chunked\r\n\r\n";
	int headerBytesSent = send(clientSocket, response, strlen(response), 0);
	if (headerBytesSent == -1) {
		return -1;
	}

	char helperBuffer[HELPER_BUFFER_SIZE];

	const char* const tableHeaderBuffer = "<table border=\"1\"><tr><th>Towar</th><th>Cena</th></tr>\n";
	int tableHeaderBytesSent = sendChunk(clientSocket, helperBuffer, tableHeaderBuffer, strlen(tableHeaderBuffer));
	if (tableHeaderBytesSent == -1) {
		return -1;
	}

	char contentBuffer[FILE_BUFFER_SIZE];
	int contentBytesSent = tableHeaderBytesSent;
	for (std::string resource : resources) {
		int fileBytesSent = sendFileContent(clientSocket, helperBuffer, contentBuffer, resource);
		if (fileBytesSent == -1) {
			return -1;
		}
		contentBytesSent += fileBytesSent;
	}

	const char* const closingTableTagBuffer = "</table>\n";
	int closingTableChunkBytesSent = sendChunk(clientSocket, helperBuffer, closingTableTagBuffer, strlen(closingTableTagBuffer));
	if (closingTableChunkBytesSent == -1) {
		return -1;
	}
	contentBytesSent += closingTableChunkBytesSent;

	const char* const sumTagBuffer = "<p id=\"sum\"></p>\n";
	int sumTagBytesSent = sendChunk(clientSocket, helperBuffer, sumTagBuffer, strlen(sumTagBuffer));
	if (sumTagBytesSent == -1) {
		return -1;
	}
	contentBytesSent += sumTagBytesSent;

	const char* const jsTagBuffer = "<script src=\"index.js\"></script>\n";
	int jsChunkBytesSent = sendChunk(clientSocket, helperBuffer, jsTagBuffer, strlen(jsTagBuffer));
	if (jsChunkBytesSent == -1) {
		return -1;
	}
	contentBytesSent += jsChunkBytesSent;

	const char* const endingBuffer = "0\r\n\r\n";
	int endingBytesSent = send(clientSocket, endingBuffer, strlen(endingBuffer), 0);
	if (endingBytesSent == -1) {
		return -1;
	}

	return headerBytesSent + contentBytesSent + endingBytesSent;
}

int sendFileContent(int clientSocket, char helperBuffer[], char* contentBuffer, std::string filename) {
	std::ifstream file(filename);
	if (!file.good()) {
		return 0;
	}

	int start = file.tellg();
	file.seekg (0, std::ios::end);
	int end = file.tellg();
	int fileSize = end - start;
	file.seekg(0);

	int totalSent = 0;
	int readCount = 0;
	while (readCount < fileSize) {
		file.read(contentBuffer, FILE_BUFFER_SIZE);
		int bytesCount = file.gcount();
		readCount += bytesCount;

		int bytesSent = sendChunk(clientSocket, helperBuffer, contentBuffer, bytesCount);
		if (bytesSent == -1) {
			return -1;
		}
		totalSent += bytesSent;
	}
	return totalSent;
}

int sendChunk(int clientSocket, char helperBuffer[], const char* const contentBuffer, int bytesCount) {
	sprintf(helperBuffer, "%x\r\n", bytesCount);
	int chunkHeaderBytes = strlen(helperBuffer);
	memcpy(helperBuffer + chunkHeaderBytes, contentBuffer, bytesCount);
	int chunkBytes = chunkHeaderBytes + bytesCount + 2;
	helperBuffer[chunkBytes - 2] = '\r';
	helperBuffer[chunkBytes - 1] = '\n';
	return send(clientSocket, helperBuffer, chunkBytes, 0);
}

int sendJSResponse(int clientSocket, std::string jsFilename) {
	const char* const response =
		"HTTP/1.1 200 OK\r\n"
		"Content-Type: application/javascript\r\n"
		"Transfer-Encoding: chunked\r\n\r\n";
	int headerBytesSent = send(clientSocket, response, strlen(response), 0);
	if (headerBytesSent == -1) {
		return -1;
	}

	char helperBuffer[HELPER_BUFFER_SIZE];

	char contentBuffer[FILE_BUFFER_SIZE];
	int contentBytesSent = sendFileContent(clientSocket, helperBuffer, contentBuffer, jsFilename);
	if (contentBytesSent == -1) {
		return -1;
	}

	const char* const endingBuffer = "0\r\n\r\n";
	int endingBytesSent = send(clientSocket, endingBuffer, strlen(endingBuffer), 0);
	if (endingBytesSent == -1) {
		return -1;
	}

	return headerBytesSent + contentBytesSent + endingBytesSent;
}
