#ifndef HEADER_HTTP_H
#define HEADER_HTTP_H

int sendStatusCodeResponse(int clientSocket, int statusCode);
int sendPageResponse(int clientSocket, const char* const filename);

#endif
