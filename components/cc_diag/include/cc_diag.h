#pragma once
#include <stdint.h>
#include <stddef.h>
const char *diag_reason(uint8_t nrc);
void diag_status_text(uint8_t flags,char *out,size_t cap);
