#include "mb_scan.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void)
{
    static mb_scan s;
    static char json[MB_REPORT_CAP];
    assert(!mb_select_rate(&s)&&s.decision==RATE_PENDING);
    for(unsigned i=0;i<MB_RATES;i++){
        s.passive[i].rate=mb_rates[i];s.passive[i].windows=MB_WINDOWS;s.passive[i].status=MB_SILENT;
    }
    assert(!mb_select_rate(&s)&&s.decision==RATE_SILENT);
    s.manual_rate=500000;
    assert(mb_select_rate(&s)==500000);
    s.passive[4].status=MB_ERROR;
    assert(!mb_select_rate(&s));
    s.passive[4].status=MB_SILENT;
    mb_passive *p=&s.passive[3];
    p->status=MB_OBSERVED;p->windows=0;
    cc_frame_t f={.id=0x7e8,.dlc=3,.data={2,0x43,0}};
    mb_capture(p,&f);mb_capture(p,&f);
    assert(p->n==1&&p->ids[0].count==2&&p->obd_seen);
    f.flags=CC_FRAME_FLAG_EXT;mb_capture(p,&f);assert(p->n==2);
    p->windows=MB_WINDOWS;
    assert(!mb_select_rate(&s)&&s.decision==RATE_CONFLICT);
    s.manual_rate=0;
    assert(!mb_select_rate(&s)&&s.decision==RATE_WEAK);
    for(unsigned i=3;i<=4;i++)for(unsigned kind=0;kind<3;kind++){
        *p=(mb_passive){.rate=mb_rates[3],.status=MB_SILENT,.windows=MB_WINDOWS};
        p=&s.passive[i];*p=(mb_passive){.rate=mb_rates[i],.status=MB_OBSERVED};
        for(;p->windows<MB_WINDOWS;p->windows++){
            for(unsigned k=0;k<MB_MIN_FRAMES;k++){
                f=(cc_frame_t){.id=0x120+k%2,.flags=kind==1||(kind==2&&k%2)?CC_FRAME_FLAG_EXT:0,.dlc=8};
                mb_capture(p,&f);
            }
        }
        assert(!p->obd_seen&&mb_select_rate(&s)==mb_rates[i]);
        p->window_ids[1]=1;assert(!mb_select_rate(&s));p->window_ids[1]=2;
        p->window_frames[0]--;assert(!mb_select_rate(&s));p->window_frames[0]++;
        p->lost=1;assert(!mb_select_rate(&s));p->lost=0;
        p->errors=1;assert(!mb_select_rate(&s));p->errors=0;
        p->overflow=1;assert(!mb_select_rate(&s));p->overflow=0;
        *p=(mb_passive){.rate=mb_rates[i],.status=MB_SILENT,.windows=MB_WINDOWS};
        p=&s.passive[3];
    }
    s.passive[4].frames=1;p->frames=1;
    assert(!mb_select_rate(&s)&&s.decision==RATE_CONFLICT);
    s.passive[4].frames=0;
    *p=(mb_passive){.rate=250000,.status=MB_SILENT,.windows=MB_WINDOWS};
    s.manual_rate=250000;assert(mb_select_rate(&s)==250000);
    s.active_rate=250000;
    s.obd.attempted=PID00+1;
    s.obd.sent_mask=(1u<<STORED)|(1u<<PENDING)|(1u<<PID00);
    obd_feed(&s.obd.replies[STORED][0],STORED,(uint8_t[]){4,0x43,1,0x02,0x99},5);
    obd_feed(&s.obd.replies[PENDING][1],PENDING,(uint8_t[]){3,0x7f,7,0x11},4);
    obd_feed(&s.obd.replies[PID00][0],PID00,(uint8_t[]){6,0x41,0,0x08,0x10,0x00,0x01},7);
    assert(obd_valid(&s.obd.replies[PID00][0],PID00));
    s.aborted=true;
    s.fault="quote \" slash \\ newline\n";
    assert(mb_json(&s,json,20)==0);
    assert(mb_json(&s,json,sizeof(json)));
    assert(strstr(json,"P0299") && strstr(json,"negative_response") && strstr(json,"aborted"));
    assert(strstr(json,"see_rows_shared_service_22_not_unique"));
    puts(json);
    /* Worst-case passive table plus large OBD replies must fit. */
    memset(&s,0,sizeof s);
    for(unsigned i=0;i<MB_RATES;i++){
        s.passive[i].rate=mb_rates[i];
        for(unsigned j=0;j<MB_IDS+1;j++){
            f.id=0x10000000+j; f.flags=CC_FRAME_FLAG_EXT; f.dlc=8;
            mb_capture(&s.passive[i],&f);
        }
        assert(s.passive[i].n==MB_IDS && s.passive[i].overflow==1);
    }
    s.obd.attempted=QUERIES;s.obd.sent_mask=(1u<<QUERIES)-1;
    for(unsigned q=0;q<QUERIES;q++) for(unsigned i=0;i<8;i++){
        s.obd.replies[q][i].need=512;s.obd.replies[q][i].used=512;
    }
    xxl_init(&s.xxl,true);
    assert(xxl_ref_count==59 && s.xxl.n==896);
    unsigned reserved=0;
    for(unsigned i=0;i<s.xxl.n;i++){
        xxl_row *r=&s.xxl.rows[i];uint8_t req[8];
        if(r->status==XXL_RESERVED){reserved++;assert(!xxl_request(r,req));continue;}
        assert(xxl_request(r,req));
        xxl_reply rep={.status=XXL_POSITIVE,.used=512};
        xxl_finish(&s.xxl,r,&rep);
    }
    assert(reserved==51 && s.xxl.truncated && s.xxl.pool_used==XXL_POOL);
    size_t bytes=mb_json(&s,json,sizeof json);assert(bytes);
    fprintf(stderr,"Worst-case JSON: %zu bytes\n",bytes);
    xxl_row r={.tx=0x18da10f1,.rx=0x18daf110,.extended=1,.protocol=XXL_UDS};
    xxl_reply q={0};
    assert(!xxl_feed(&q,&r,(uint8_t[]){3,0x7f,0x22,0x78},4,10)&&q.pending);
    assert(!xxl_feed(&q,&r,(uint8_t[]){4,0x62,0xf1,0x91,1},5,20)&&q.pending);
    assert(xxl_feed(&q,&r,(uint8_t[]){0x10,0x0a,0x62,0xf1,0x90,1,2,3},8,30));
    assert(!xxl_feed(&q,&r,(uint8_t[]){0x21,4,5,6,7},5,40)&&q.status==XXL_POSITIVE&&q.used==10);
    memset(&q,0,sizeof q);
    assert(xxl_feed(&q,&r,(uint8_t[]){0x10,0x0a,0x62,0xf1,0x90,1,2,3},8,30));
    assert(!xxl_feed(&q,&r,(uint8_t[]){0x22,4,5,6,7},5,40)&&q.status==XXL_INVALID);
    r.protocol=XXL_KWP;memset(&q,0,sizeof q);
    assert(!xxl_feed(&q,&r,(uint8_t[]){3,0x5a,0x90,1},4,10)&&q.status==XXL_POSITIVE);
    r.tx=0x123;uint8_t req[8];assert(!xxl_request(&r,req));
    return 0;
}
