#pragma once
#include "mb_scan.h"
bool diag_start(bool active,bool confirmed_w251);
bool diag_busy(void);
void diag_cancel(void);
unsigned diag_progress(void);
unsigned diag_reserve(void);
bool diag_store(const mb_scan *scan);
const char *diag_result(void);
unsigned diag_saved(void);
unsigned diag_ids(unsigned ids[8]);
char *diag_load(unsigned id,size_t *len,uint32_t *crc);
bool diag_delete(unsigned id);
