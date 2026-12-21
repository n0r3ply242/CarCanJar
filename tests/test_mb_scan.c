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
    assert(strstr(json,"not_tested_no_verified_target"));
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
    assert(mb_json(&s,json,sizeof json));
    return 0;
}
