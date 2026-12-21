#pragma once
#include <stdint.h>
#include <stdbool.h>
typedef struct {
    uint32_t elapsed_ms,max_ms,remaining_ms,rate,tx,rx,live_id;
    unsigned done,total,positive,negative,timeouts,skipped,frames,protocol,phase;
    uint8_t bytes[8],dlc;
    bool extended,live_ext;
} diag_view;
