#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "mcp79411.h"

#define PROTOCOL_RESPONSE_SIZE 128U

void protocol_handle(const char *command,
                     char response[PROTOCOL_RESPONSE_SIZE]);

#endif
