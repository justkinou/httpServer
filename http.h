#ifndef HEADER_HTTP_H
#define HEADER_HTTP_H

#include <vector>
#include <string>

int sendStatusCodeResponse(int clientSocket, int statusCode);
int sendHTMLResponse(int clientSocket, std::vector<std::string> resources);
int sendJSResponse(int clientSocket, std::string jsFilename);

#endif
