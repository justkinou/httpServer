#include "http.h"
#include <sys/socket.h>
#include <ios>
#include <cstring>
#include <format>
#include <iostream>
#include <fstream>

#define HELPER_BUFFER_SIZE	320
#define FILE_BUFFER_SIZE	256

int sendChunk(int clientSocket, char helperBuffer[], char contentBuffer[], int bytesCount);

int sendStatusCodeResponse(int clientSocket, int statusCode) {
	std::string response = std::format(
		"HTTP/1.1 {}\r\n"
		"Content-Length: 0\r\n\r\n", statusCode
	);
	return send(clientSocket, response.c_str(), response.size(), 0);
}

int sendPageResponse(int clientSocket, const char* const filename) {
	const char* const response =
		"HTTP/1.1 200 OK\r\n"
		"Content-Type: text/html\r\n"
		"Transfer-Encoding: chunked\r\n\r\n";
	int headerBytesSent = send(clientSocket, response, strlen(response), 0);
	if (headerBytesSent == -1) {
		return -1;
	}

	std::ifstream file;
	file.open(filename);

	int start = file.tellg();
	file.seekg (0, std::ios::end);
	int end = file.tellg();
	int fileSize = end - start;
	file.seekg(0);

	char helperBuffer[HELPER_BUFFER_SIZE];
	char contentBuffer[FILE_BUFFER_SIZE];
	sprintf(contentBuffer, "<table border=\"1\"><tr><th>Towar</th><th>Cena</th></tr>\n");
	int contentBytesSent = sendChunk(clientSocket, helperBuffer, contentBuffer, strlen(contentBuffer));
	if (contentBytesSent == -1) {
		return -1;
	}

	int readCount = 0;
	while (readCount < fileSize) {
		file.read(contentBuffer, FILE_BUFFER_SIZE);
		int bytesCount = file.gcount();
		readCount += bytesCount;

		int bytesSent = sendChunk(clientSocket, helperBuffer, contentBuffer, bytesCount);
		if (bytesSent == -1) {
			return -1;
		}
		contentBytesSent += bytesSent;
	}

	sprintf(contentBuffer, "</table>\n");
	int lastChunkBytesSent = sendChunk(clientSocket, helperBuffer, contentBuffer, strlen(contentBuffer));
	if (lastChunkBytesSent == -1) {
		return -1;
	}
	contentBytesSent += lastChunkBytesSent;

	int endingBytesSent = send(clientSocket, "0\r\n\r\n", 5, 0);
	if (endingBytesSent == -1) {
		return -1;
	}

	return headerBytesSent + contentBytesSent + endingBytesSent;
}


int sendChunk(int clientSocket, char helperBuffer[], char contentBuffer[], int bytesCount) {
		sprintf(helperBuffer, "%x\r\n", bytesCount);
		int chunkHeaderBytes = strlen(helperBuffer);
		memcpy(helperBuffer + chunkHeaderBytes, contentBuffer, bytesCount);
		int chunkBytes = chunkHeaderBytes + bytesCount + 2;
		helperBuffer[chunkBytes - 2] = '\r';
		helperBuffer[chunkBytes - 1] = '\n';
		return send(clientSocket, helperBuffer, chunkBytes, 0);
}
