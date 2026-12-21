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
    emit(&w,"{\n\"schema_version\":2,\"scan_id\":%u,\"firmware_version\":\"" CC_FW_VERSION "\",\"core_version\":\"" CC_CORE_VERSION "\",\"device\":\"ToCa\",\"timestamp\":",s->id);
    quoted(&w,s->timestamp);
    emit(&w,",\"timestamp_valid\":%s,\"duration_ms\":%u,\"scan_status\":\"%s\",\"phase\":%u,\"fault\":",
         s->timestamp[0]?"true":"false",(unsigned)s->duration_ms,s->aborted?"aborted":s->fault||s->obd.fault?"partial":s->complete?"complete":"in_progress",s->phase);
    quoted(&w,s->fault?s->fault:s->obd.fault);
    emit(&w,",\n\"passive\":[");
    for (unsigned i=0;i<MB_RATES;i++) {
        const mb_passive *p=&s->passive[i];
        emit(&w,"%s{\"bitrate\":%u,\"status\":\"%s\",\"frames\":%u,\"lost\":%u,\"errors\":%u,\"overflow\":%u,\"id_columns\":[\"id\",\"identifier_bits\",\"count\",\"last_hex\"],\"ids\":[",
            i?",":"",(unsigned)p->rate,statuses[p->status],(unsigned)p->frames,(unsigned)p->lost,(unsigned)p->errors,(unsigned)p->overflow);
        for (unsigned j=0;j<p->n;j++) {
            const mb_id *v=&p->ids[j];
            emit(&w,"%s\n[%u,%u,%u,",j?",":"",(unsigned)v->id,v->flags&CC_FRAME_FLAG_EXT?29:11,(unsigned)v->count);
            hex(&w,v->data,v->dlc); emit(&w,"]");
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
    emit(&w,"],\n\"known_vehicle_observations\":{\"W251\":{\"bitrate\":500000,\"identifier_bits\":11,\"rx_ids\":[2024,2025],\"ecu_identity_confirmed\":false}},");
    emit(&w,"\n\"reference_sources\":[\"W211 CAN-B\",\"W211 CAN-C\",\"W203/W209 CAN-B\",\"W203/W209 CAN-C\",\"W211/W219 CAN-C\",\"W204 powertrain sub-bus\"],\n\"reference_candidates\":[");
    for(unsigned i=0;i<xxl_ref_count;i++){
        const xxl_reference *r=&xxl_refs[i];
        emit(&w,"%s[%u,%u,\"%s\",%u]",i?",":"",r->tx,r->rx,r->names,r->sources);
    }
    emit(&w,"],\"most_excluded\":[");
    for(unsigned i=0;i<xxl_most_count;i++)emit(&w,"%s[%u,%u,\"%s\",%u]",i?",":"",xxl_most[i].tx,xxl_most[i].rx,xxl_most[i].names,xxl_most[i].sources);
    emit(&w,"],\"reference_columns\":[\"tx_id\",\"rx_id\",\"reference_name_not_confirmed\",\"source_mask\"],");
    emit(&w,"\n\"xxl\":{\"enabled\":%s,\"planned\":%u,\"done\":%u,\"maximum_budget_ms\":%u,\"raw_truncated\":%s,\"columns\":[\"tx_id\",\"rx_id\",\"identifier_bits\",\"protocol_requested\",\"status\",\"sent\",\"response_ms\",\"nrc\",\"received_bytes\",\"response_hex\"],\"rows\":[",s->xxl.enabled?"true":"false",s->xxl.n,s->xxl.done,(unsigned)xxl_budget(&s->xxl),s->xxl.truncated?"true":"false");
    bool comma=false;
    for(unsigned group=0;group<3;group++){
        unsigned n=group==0?s->xxl.n:s->xxl.func_n[group-1];
        for(unsigned i=0;i<n;i++){
            const xxl_row *r=group==0?&s->xxl.rows[i]:&s->xxl.functional[group-1][i];
            emit(&w,"%s\n[%u,%u,%u,\"%s\",\"%s\",%s,%u,%u,%u,",comma?",":"",(unsigned)r->tx,(unsigned)r->rx,r->extended?29:11,xxl_protocol_name(r->protocol),xxl_state(r->status),r->sent?"true":"false",r->ms,r->nrc,r->total);
            hex(&w,s->xxl.pool+r->offset,r->len);emit(&w,"]");comma=true;
        }
    }
    emit(&w,"],\"request_payloads\":{\"OBD-II\":\"0100\",\"UDS\":\"22F190\",\"KWP2000\":\"1A90\"}},\n\"protocol_coverage\":{\"OBD-II\":\"see_rows\",\"UDS\":\"see_rows_shared_service_22_not_unique\",\"KWP2000\":\"see_rows\",\"K-Line\":\"unsupported_hardware\"},\"limitations\":[\"Gateway may filter or answer on behalf of ECUs\",\"Passive IDs do not identify ECUs\",\"No arbitrary CAN-ID probes\",\"No memory address reads\",\"Normal ISO-TP and normal fixed only\",\"Timeout does not prove absence\",\"Raw response pool capped at 32KiB\"]}\n");
    return w.n<w.cap?w.n:0;
}
