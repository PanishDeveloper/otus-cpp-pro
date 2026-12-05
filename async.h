#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void* connect(size_t bulk_size);
int receive(void* ctx, const char* data, size_t size);
void disconnect(void* ctx);

#ifdef __cplusplus
}
#endif

