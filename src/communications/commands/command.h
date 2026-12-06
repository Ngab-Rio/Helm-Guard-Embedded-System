#pragma once

#include <stddef.h>

bool commandsBegin();

bool commandsProcess(
    const char* json,
    char* ackBuffer,
    size_t ackBufferSize
);