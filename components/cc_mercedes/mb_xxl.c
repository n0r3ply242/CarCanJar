#include "mb_xxl.h"
#include <string.h>

const xxl_reference xxl_refs[]={
#include "mb_refs.inc"
};
const xxl_reference xxl_most[]={
#include "mb_most.inc"
};
const unsigned xxl_ref_count=sizeof(xxl_refs)/sizeof(*xxl_refs);
const unsigned xxl_most_count=sizeof(xxl_most)/sizeof(*xxl_most);

bool xxl_is_reserved(unsigned a) { return a==0x33 || a>=0xf0; }
static void add(xxl_plan *p,uint32_t tx,uint32_t rx,bool ext,unsigned proto,bool func,unsigned status)
{
    if(p->n>=XXL_MAX) { p->truncated=true; return; }
    p->rows[p->n++]=(xxl_row){.tx=tx,.rx=rx,.extended=ext,.protocol=proto,.functional=func,.status=status};
}
void xxl_init(xxl_plan *p,bool active)
{
    memset(p,0,sizeof(*p)); p->enabled=active;
    if(!active)return;
    add(p,0x7df,0,false,XXL_OBD,true,XXL_NOT_TESTED);
    add(p,0x18db33f1,0,true,XXL_OBD,true,XXL_NOT_TESTED);
    for(unsigned a=0;a<8;a++) add(p,0x7e0+a,0x7e8+a,false,XXL_OBD,false,XXL_NOT_TESTED);
    for(unsigned i=0;i<xxl_ref_count;i++)
        for(unsigned proto=XXL_UDS;proto<=XXL_KWP;proto++)
            add(p,xxl_refs[i].tx,xxl_refs[i].rx,false,proto,false,XXL_NOT_TESTED);
    for(unsigned a=0;a<256;a++) for(unsigned proto=0;proto<=XXL_KWP;proto++)
        add(p,0x18da00f1u|(a<<8),0x18daf100u|a,true,proto,false,xxl_is_reserved(a)?XXL_RESERVED:XXL_NOT_TESTED);
}
uint32_t xxl_estimate(unsigned n,bool active)
{
    return (MB_RATES*MB_WINDOWS+(active?1:0))*XXL_PASSIVE_MS+XXL_SETUP_MS+
        XXL_SAVE_MS*(MB_RATES+3+(n+XXL_BATCH-1)/XXL_BATCH)+n*XXL_STEP_MS+
        (active?XXL_DETAIL_COUNT*XXL_DETAIL_MS:0);
}
uint32_t xxl_budget(const xxl_plan *p) { return xxl_estimate(p->n,p->enabled); }
const char *xxl_state(unsigned id)
{
    static const char *const s[]={"not_tested","positive_response","negative_response","timeout","pending_timeout","invalid_or_incomplete","reserved_target","observed_tx_collision","no_confirmed_rate","bus_error","aborted","unsupported"};
    return id<sizeof(s)/sizeof(*s)?s[id]:"unknown";
}
const char *xxl_protocol_name(unsigned id)
{
    static const char *const p[]={"OBD-II","UDS","KWP2000"};
    return id<3?p[id]:"unknown";
}
bool xxl_request(const xxl_row *r,uint8_t d[8])
{
    if(r->status!=XXL_NOT_TESTED || r->protocol>XXL_KWP) return false;
    bool allowed=false;
    if(r->functional)allowed=r->protocol==XXL_OBD&&r->rx==0&&r->tx==(r->extended?0x18db33f1u:0x7dfu);
    else if(r->extended){
        unsigned a=(r->tx>>8)&255;
        allowed=!xxl_is_reserved(a)&&r->tx==(0x18da00f1u|(a<<8))&&r->rx==(0x18daf100u|a);
    }else if(r->protocol==XXL_OBD)allowed=r->tx>=0x7e0&&r->tx<=0x7e7&&r->rx==r->tx+8;
    else for(unsigned i=0;i<xxl_ref_count;i++)if(r->tx==xxl_refs[i].tx&&r->rx==xxl_refs[i].rx){allowed=true;break;}
    if(!allowed)return false;
    memset(d,0,8);
    if(r->protocol==XXL_OBD){d[0]=2;d[1]=0x01;}
    else if(r->protocol==XXL_UDS){d[0]=3;d[1]=0x22;d[2]=0xf1;d[3]=0x90;}
    else {d[0]=2;d[1]=0x1a;d[2]=0x90;}
    return true;
}
static bool matches(const xxl_row *row,const uint8_t *d,unsigned n)
{
    if(row->protocol==XXL_OBD)return n>=2&&d[0]==0x41&&d[1]==0;
    if(row->protocol==XXL_UDS)return n>=3&&d[0]==0x62&&d[1]==0xf1&&d[2]==0x90;
    return n>=2&&d[0]==0x5a&&d[1]==0x90;
}
bool xxl_feed(xxl_reply *r,const xxl_row *row,const uint8_t *d,unsigned n,unsigned ms)
{
    if(n<2||n>8||r->status==XXL_POSITIVE||r->status==XXL_NEGATIVE||r->status==XXL_INVALID)return false;
    unsigned type=d[0]>>4;
    if(type==2){
        if(!r->need||r->used>=r->need)return false;
        unsigned rest=r->need-r->used,k=rest>7?7:rest;
        if((d[0]&15)!=r->seq||n<k+1){r->status=XXL_INVALID;return false;}
        memcpy(r->data+r->used,d+1,k);r->used+=k;r->seq=(r->seq+1)&15;
    }else{
        if(type>1||r->need)return false;
        unsigned pos=type?2:1, len=type?((d[0]&15)*256u+d[1]):d[0];
        if(n<=pos||!len)return false;
        const uint8_t *p=d+pos;
        unsigned sid=row->protocol==XXL_OBD?1:row->protocol==XXL_UDS?0x22:0x1a;
        if(!type&&len==3&&n>=4&&p[0]==0x7f&&p[1]==sid){
            r->nrc=p[2];r->pending=p[2]==0x78;r->ms=ms;
            memcpy(r->data,p,3);r->used=3;
            if(!r->pending)r->status=XXL_NEGATIVE;
            return false;
        }
        if(!matches(row,p,n-pos))return false;
        if((!type&&(len>n-pos||len<(row->protocol==XXL_UDS?3u:2u)))||
           (type&&(n!=8||len<=7||len>XXL_REPLY_MAX))){r->status=XXL_INVALID;return false;}
        r->ms=ms;r->nrc=0;r->pending=false;r->need=len;r->used=type?6:len;r->seq=1;
        memcpy(r->data,p,r->used);
        if(type){if(row->protocol==XXL_OBD){r->status=XXL_INVALID;return false;}return true;}
    }
    if(r->need&&r->used==r->need){
        r->status=(row->protocol==XXL_OBD&&r->used!=6)?XXL_INVALID:XXL_POSITIVE;
    }
    return false;
}
void xxl_finish(xxl_plan *p,xxl_row *row,const xxl_reply *r)
{
    row->status=r->status?r->status:r->pending?XXL_PENDING_TIMEOUT:r->need?XXL_INVALID:XXL_TIMEOUT;
    row->nrc=r->nrc;row->ms=r->ms;row->total=r->used;
    unsigned left=XXL_POOL-p->pool_used,n=r->used<left?r->used:left;
    row->offset=p->pool_used;row->len=n;
    memcpy(p->pool+p->pool_used,r->data,n);p->pool_used+=n;
    if(n<r->used)p->truncated=true;
}
