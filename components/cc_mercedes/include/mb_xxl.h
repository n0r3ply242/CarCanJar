#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#define MB_RATES 7
#define MB_WINDOWS 2
#define MB_WINDOW_MS 2500
#define MB_MIN_FRAMES 10
#define MB_MIN_IDS 2
#define XXL_MAX 960
#define XXL_POOL 32768
#define XXL_REPLY_MAX 512
#define XXL_FUNC_MAX 8
#define XXL_STEP_MS 1000
#define XXL_PASSIVE_MS 3000
#define XXL_SAVE_MS 4000
#define XXL_SETUP_MS 3000
#define XXL_BATCH 32
#define XXL_DETAIL_MS 6000
#define XXL_DETAIL_COUNT 15

typedef enum { XXL_OBD, XXL_UDS, XXL_KWP } xxl_protocol;
typedef enum { XXL_NOT_TESTED, XXL_POSITIVE, XXL_NEGATIVE, XXL_TIMEOUT, XXL_PENDING_TIMEOUT, XXL_INVALID, XXL_RESERVED, XXL_COLLISION, XXL_NO_RATE, XXL_BUS_ERROR, XXL_ABORTED, XXL_UNSUPPORTED } xxl_status;
typedef struct { uint16_t tx,rx; const char *names; uint8_t sources; } xxl_reference;
extern const xxl_reference xxl_refs[], xxl_most[];
extern const unsigned xxl_ref_count, xxl_most_count;
typedef struct {
    uint32_t tx,rx;
    uint16_t offset,len,total,ms;
    uint8_t protocol,status,nrc,extended,query,functional,sent;
} xxl_row;
typedef struct {
    uint8_t data[XXL_REPLY_MAX],seq,nrc,status;
    uint16_t used,need,ms;
    bool pending;
} xxl_reply;
typedef struct {
    xxl_row rows[XXL_MAX], functional[2][XXL_FUNC_MAX];
    uint16_t n,done,pool_used;
    uint8_t pool[XXL_POOL],func_n[2];
    bool truncated,enabled;
} xxl_plan;

void xxl_init(xxl_plan *p,bool active);
uint32_t xxl_estimate(unsigned n,bool active);
uint32_t xxl_budget(const xxl_plan *p);
const char *xxl_state(unsigned id);
const char *xxl_protocol_name(unsigned id);
bool xxl_request(const xxl_row *r,uint8_t data[8]);
/* Returns true only for a matching ISO-TP first frame requiring FC. */
bool xxl_feed(xxl_reply *r,const xxl_row *row,const uint8_t *d,unsigned dlc,unsigned ms);
void xxl_finish(xxl_plan *p,xxl_row *row,const xxl_reply *r);
bool xxl_is_reserved(unsigned addr);
