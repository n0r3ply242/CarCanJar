#pragma once
#include "obd.h"
bool diag_start(void);
bool diag_busy(void);
void diag_cancel(void);
void diag_store(const obd_scan *scan);
const char *diag_result(void);
unsigned diag_saved(void);
unsigned diag_ids(unsigned ids[8]);
char *diag_load(unsigned id, size_t *len, uint32_t *crc);
