#include "mb_scan.h"
#include "cc_version.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

/* Nominal rates; 83,333 is rounded from 83 1/3 kbit/s. */
const uint32_t mb_rates[MB_RATES]={83333,100000,125000,250000,500000,800000,1000000};
void mb_capture(mb_passive *p,const cc_frame_t *f)
{
    if (f->dlc>8 || f->flags&CC_FRAME_FLAG_RTR) return;
    p->frames++;
    unsigned i=0;
    for (;i<p->n;i++) if (p->ids[i].id==f->id && p->ids[i].flags==f->flags) break;
    if (i==p->n) {
        if (p->n==MB_IDS) { p->overflow++; return; }
        p->n++;
    }
    mb_id *v=&p->ids[i];
    v->id=f->id; v->flags=f->flags; v->dlc=f->dlc; v->count++;
    memcpy(v->data,f->data,f->dlc);
}

/* No probing at guessed rates. A recognized OBD response is evidence only
 * within a valid passive window. W251 500k/11-bit is an explicit user choice. */
uint32_t mb_select_rate(const mb_scan *s)
{
    uint32_t rate=0;
    for (unsigned i=0;i<MB_RATES;i++) {
        const mb_passive *p=&s->passive[i];
        if (p->status==MB_ERROR && (p->frames || (s->confirmed_w251 && p->rate==500000))) return 0;
        if (p->status==MB_OBSERVED) {
            if (rate && rate!=p->rate) return 0;
            rate=p->rate;
        }
    }
    if (rate && rate!=250000 && rate!=500000) return 0;
    if (s->confirmed_w251) return (!rate || rate==500000)?500000:0;
    if (!rate) return 0;
    for (unsigned i=0;i<MB_RATES;i++) if (s->passive[i].rate==rate) {
        const mb_passive *p=&s->passive[i];
        for (unsigned j=0;j<p->n;j++) {
            const mb_id *v=&p->ids[j];
            if (!v->flags && v->id>=0x7e8 && v->id<=0x7ef && v->dlc>=3 &&
                v->data[0]>=2 && v->data[0]<=7 && v->data[0]<v->dlc &&
                (v->data[1]==0x41 || v->data[1]==0x43 || v->data[1]==0x47 ||
                 v->data[1]==0x49 || v->data[1]==0x4a)) return rate;
        }
    }
    return 0;
}

/* Documentary W211 identifiers, NOT an active transmit allowlist.
 * Sources: rnd-ash/mb-w211-pc can_spec_canb.txt and can_spec_canc.txt. */
static const struct { unsigned tx,rx; const char *name,*bus; } refs[]={
    {0x4e0,0x5ff,"EZS","CAN-B"},
    {0x730,0x4f0,"AAG","CAN-B"},
    {0x5d6,0x4f6,"AGW","CAN-B"},
    {0x561,0x4c1,"ALB","CAN-B"},
    {0x6bc,0x4fc,"ARMADA","CAN-B"},
    {0x732,0x4f2,"BSG","CAN-B"},
    {0x667,0x4e7,"DBE","CAN-B"},
    {0x6be,0x4fe,"FDSVL","CAN-B"},
    {0x6bf,0x4ff,"FDSVR","CAN-B"},
    {0x577,0x4f7,"HFS","CAN-B"},
    {0x791,0x4f1,"KLA","CAN-B"},
    {0x5b4,0x4f4,"KOMBI","CAN-B"},
    {0x6af,0x4ef,"LRK","CAN-B"},
    {0x6d5,0x4f5,"MRM","CAN-B"},
    {0x726,0x4e6,"MSS","CAN-B"},
    {0x6a5,0x4e5,"OBF","CAN-B"},
    {0x72e,0x4ee,"PFDS","CAN-B"},
    {0x733,0x4f3,"PTS","CAN-B"},
    {0x6b8,0x4f8,"RDK","CAN-B"},
    {0x560,0x4c0,"RWT","CAN-B"},
    {0x661,0x4e1,"SAM_B","CAN-B"},
    {0x563,0x4e3,"SAM_H","CAN-B"},
    {0x662,0x4e2,"SAM_V","CAN-B"},
    {0x6ad,0x4ed,"SB","CAN-B"},
    {0x6ac,0x4ec,"SF","CAN-B"},
    {0x57b,0x4fb,"SHZ","CAN-B"},
    {0x739,0x4f9,"STH","CAN-B"},
    {0x749,0x4e9,"THL","CAN-B"},
    {0x74b,0x4eb,"THR","CAN-B"},
    {0x6c8,0x4e8,"TVL","CAN-B"},
    {0x6ca,0x4ea,"TVR","CAN-B"},
    {0x6bd,0x4fd,"UBF","CAN-B"},
    {0x6a8,0x4c6,"WSS","CAN-B"},
    {0x784,0x785,"BS","CAN-C"},
    {0x79a,0x79b,"EHB","CAN-C"},
    {0x702,0x4a0,"DTR","CAN-C"},
    {0x77a,0x77b,"CAS","CAN-C"},
    {0x778,0x779,"FSCM","CAN-C"},
    {0x7e0,0x7e8,"MS","CAN-C"},
    {0x7e1,0x7e9,"GS","CAN-C"},
    {0x788,0x789,"EWM","CAN-C"},
    {0x78c,0x78d,"FS","CAN-C"},
    {0x796,0x797,"KOMBI_C","CAN-C"},
    {0x794,0x795,"LWR","CAN-C"},
    {0x7b2,0x7b3,"RGS_L","CAN-C"},
    {0x7b4,0x7b5,"RGS_R","CAN-C"},
};
typedef struct { char *p; size_t n, cap; } writer;
static void emit(writer *w,const char *fmt,...)
{
    if (w->n>=w->cap) return;
    va_list ap; va_start(ap,fmt);
    int n=vsnprintf(w->p+w->n,w->cap-w->n,fmt,ap);
    va_end(ap);
    w->n=n<0 || (size_t)n>=w->cap-w->n ? w->cap:w->n+(size_t)n;
}
static void quoted(writer *w,const char *s)
{
    if (!s || !*s) { emit(w,"null"); return; }
    emit(w,"\"");
    for (;*s;s++) {
        unsigned char c=*s;
        if (c=='"' || c=='\\') emit(w,"\\%c",c);
        else if (c<32) emit(w,"\\u%04x",c);
        else emit(w,"%c",c);
    }
    emit(w,"\"");
}
static void hex(writer *w,const uint8_t *d,unsigned n)
{
    emit(w,"\"");
    for (unsigned i=0;i<n;i++) emit(w,"%02X",d[i]);
    emit(w,"\"");
}
size_t mb_json(const mb_scan *s,char *out,size_t cap)
{
    static const char *statuses[]={"not_tested","unsupported","silent","observed","bus_error","aborted"};
    writer w={out,0,cap};
    emit(&w,"{\n\"schema_version\":1,\"scan_id\":%u,\"firmware_version\":\"" CC_FW_VERSION "\",\"core_version\":\"" CC_CORE_VERSION "\",\"device\":\"ToCa\",\"timestamp\":",s->id);
    quoted(&w,s->timestamp);
    emit(&w,",\"timestamp_valid\":%s,\"duration_ms\":%u,\"scan_status\":\"%s\",\"phase\":%u,\"fault\":",
         s->timestamp[0]?"true":"false",(unsigned)s->duration_ms,s->aborted?"aborted":s->fault||s->obd.fault?"partial":s->complete?"complete":"in_progress",s->phase);
    quoted(&w,s->fault?s->fault:s->obd.fault);
    emit(&w,",\n\"passive\":[");
    for (unsigned i=0;i<MB_RATES;i++) {
        const mb_passive *p=&s->passive[i];
        emit(&w,"%s{\"bitrate\":%u,\"status\":\"%s\",\"frames\":%u,\"lost\":%u,\"errors\":%u,\"overflow\":%u,\"ids\":[",
            i?",":"",(unsigned)p->rate,statuses[p->status],(unsigned)p->frames,(unsigned)p->lost,(unsigned)p->errors,(unsigned)p->overflow);
        for (unsigned j=0;j<p->n;j++) {
            const mb_id *v=&p->ids[j];
            emit(&w,"%s\n{\"id\":%u,\"identifier_bits\":%u,\"count\":%u,\"last_hex\":",j?",":"",(unsigned)v->id,v->flags&CC_FRAME_FLAG_EXT?29:11,(unsigned)v->count);
            hex(&w,v->data,v->dlc); emit(&w,"}");
        }
        emit(&w,"]}");
    }
    emit(&w,"],\n\"active_bitrate\":%u,\"basis\":\"%s\",\"obd\":[",(unsigned)s->active_rate,s->confirmed_w251?"user_confirmed_w251_500k":"passive_obd_evidence");
    bool first=true;
    for (unsigned q=0;q<s->obd.attempted && q<QUERIES;q++) for (unsigned i=0;i<8;i++) {
        if (!(s->obd.sent_mask&(1u<<q))) continue;
        const obd_reply *r=&s->obd.replies[q][i];
        uint8_t req[8]; obd_request(q,req);
        emit(&w,"%s\n{\"protocol\":\"OBD-II\",\"transport\":\"ISO-TP\",\"identifier_bits\":11,\"tx_id\":2015,\"rx_id\":%u,\"ecu_name\":null,\"request_hex\":",first?"":",",0x7e8+i);
        first=false;
        hex(&w,req,8); emit(&w,",\"response_hex\":"); hex(&w,r->bytes,r->used);
        emit(&w,",\"last_observed_frame_hex\":"); hex(&w,r->last_frame,r->last_dlc);
        emit(&w,",\"first_observed_frame_ms\":"); if (r->seen) emit(&w,"%u",(unsigned)r->first_ms); else emit(&w,"null");
        emit(&w,",\"status\":\"%s\",\"nrc\":%u",obd_valid(r,q)?"positive_response":r->pending?"pending_timeout":r->nrc?"negative_response":r->bad||r->need?"incomplete_or_invalid":"timeout",r->nrc);
        if (q<=PERMANENT && obd_valid(r,q)) {
            emit(&w,",\"dtc\":[");
            for (unsigned k=2;k<r->used;k+=2) emit(&w,"%s\"%c%u%X%02X\"",k==2?"":",","PCBU"[r->bytes[k]>>6],(r->bytes[k]>>4)&3,r->bytes[k]&15,r->bytes[k+1]);
            emit(&w,"]");
        }
        if (obd_valid(r,q) && q>=LIVE_TEMP) {
            if(q==LIVE_TEMP) emit(&w,",\"measurement\":%d,\"unit\":\"degC\"",r->bytes[2]-40);
            else if(q==LIVE_RPM) emit(&w,",\"measurement\":%.2f,\"unit\":\"rpm\"",(r->bytes[2]*256u+r->bytes[3])/4.0);
            else emit(&w,",\"measurement\":%u,\"unit\":\"km/h\"",r->bytes[2]);
        }
        emit(&w,"}");
    }
    emit(&w,"],\n\"reference_candidates\":[");
    for (unsigned i=0;i<sizeof(refs)/sizeof(refs[0]);i++) {
        emit(&w,"%s{\"chassis\":\"W211\",\"bus\":\"%s\",\"name\":\"%s\",\"tx_id\":%u,\"rx_id\":%u,\"verification\":\"not_verified_for_W251_or_W639\",\"active_probe\":false,\"passive_matches\":[",i?",":"",refs[i].bus,refs[i].name,refs[i].tx,refs[i].rx);
        bool match=false;
        for (unsigned k=0;k<MB_RATES;k++) {
            const mb_passive *p=&s->passive[k];
            for(unsigned j=0;j<p->n;j++) {
                const mb_id *v=&p->ids[j];
                if(v->flags || (v->id!=refs[i].tx && v->id!=refs[i].rx)) continue;
                emit(&w,"%s{\"bitrate\":%u,\"id\":%u}",match?",":"",(unsigned)p->rate,(unsigned)v->id); match=true;
            }
        }
        emit(&w,"]}");
    }
    emit(&w,"],\n\"reference_source\":\"https://github.com/rnd-ash/mb-w211-pc\",\n\"protocol_coverage\":{\"OBD-II\":\"%s\",\"UDS\":\"not_tested_no_verified_target\",\"KWP2000\":\"not_tested_no_verified_target\",\"K-Line\":\"unsupported_hardware\"},\"limitations\":[\"Gateway may filter traffic\",\"Passive IDs do not identify ECUs\",\"29-bit active OBD not implemented\",\"No arbitrary CAN-ID probes\",\"No memory address reads\"]}\n",
        s->obd.attempted?"attempted_11bit":"not_tested");
    return w.n<w.cap?w.n:0;
}
