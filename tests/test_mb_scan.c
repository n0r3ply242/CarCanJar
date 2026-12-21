#include "mb_scan.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void)
{
    static mb_scan s;
    static char json[MB_REPORT_CAP];
    for(unsigned i=0;i<MB_RATES;i++) s.passive[i].rate=mb_rates[i];
    assert(mb_select_rate(&s)==0);
    s.confirmed_w251=true;
    assert(mb_select_rate(&s)==500000);
    s.passive[4].status=MB_ERROR;
    assert(mb_select_rate(&s)==0);
    s.passive[4].status=MB_UNTESTED;
    s.passive[3].status=MB_OBSERVED;
    assert(mb_select_rate(&s)==0);
    s.confirmed_w251=false;
    assert(mb_select_rate(&s)==0);
    cc_frame_t f={.id=0x7e8,.dlc=3,.data={2,0x43,0}};
    mb_capture(&s.passive[3],&f); mb_capture(&s.passive[3],&f);
    assert(s.passive[3].n==1 && s.passive[3].ids[0].count==2);
    assert(mb_select_rate(&s)==250000);
    f.flags=CC_FRAME_FLAG_EXT;
    mb_capture(&s.passive[3],&f);
    assert(s.passive[3].n==2);
    s.passive[4].status=MB_OBSERVED;
    assert(mb_select_rate(&s)==0);
    s.passive[4].status=MB_UNTESTED;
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
