#include "obd.h"
#include "cc_diag.h"
#ifdef ESP_PLATFORM
#include "cc_hal.h"
#endif
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "cc_vehicle.h"
#include "cc_version.h"

static const uint8_t queries[QUERIES][8] = {
    {1,3}, {1,7}, {1,10}, {2,9,2}, {2,1,1},
    {3,2,2,0}, {3,2,5,0}, {3,2,12,0}, {3,2,13,0},
    {2,1,0}, {2,1,0x20}, {2,1,0x40}, {2,1,5}, {2,1,12}, {2,1,13}
};

bool obd_request(unsigned q, uint8_t d[8])
{
    if (q >= QUERIES) return false;
    memcpy(d, queries[q], 8);
    return true;
}

bool obd_feed(obd_reply *r, unsigned q, const uint8_t *d, unsigned dlc)
{
    if (q >= QUERIES || dlc < 2 || dlc > 8 || r->bad ||
        (r->need && r->used == r->need)) return false;
    unsigned type = d[0] >> 4;
    if (type == 2) {
        if (!r->need) return false;
        unsigned n = r->need - r->used;
        if (n > 7) n = 7;
        if ((d[0] & 15) != r->seq || dlc < n+1) {
            r->bad = true;
            return false;
        }
        memcpy(r->bytes+r->used, d+1, n);
        r->used += n;
        r->seq = (r->seq+1) & 15;
        return false;
    }
    if (type > 1 || r->need) return false;
    unsigned pos = type ? 2 : 1;
    if (dlc <= pos) return false;
    unsigned len = type ? ((d[0]&15)*256u+d[1]) : d[0];
    const uint8_t *p = d+pos;
    if (!type && len == 3 && dlc >= 4 && p[0] == 0x7f && p[1] == queries[q][1]) {
        r->nrc = p[2];
        r->pending = p[2] == 0x78;
        return false;
    }
    if (p[0] != 0x40+queries[q][1]) return false;
    if (q >= VIN && (dlc < pos+2 || p[1] != queries[q][2])) return false;
    if (!len || len > sizeof(r->bytes) || (!type && len+1 > dlc) ||
        (type && (dlc != 8 || len <= 7 || q > VIN ||
         (q == VIN ? (len != 20 || p[2] != 1) : len != 2u+2u*p[1])))) {
        r->bad = true;
        return false;
    }
    r->pending = false;
    r->nrc = 0;
    r->need = len;
    r->used = type ? 6 : len;
    r->seq = 1;
    memcpy(r->bytes, p, r->used);
    return type == 1;
}

bool obd_valid(const obd_reply *r, unsigned q)
{
    if (q >= QUERIES || r->bad || !r->need || r->used != r->need) return false;
    const uint8_t *p = r->bytes;
    if (q <= PERMANENT) {
        if (r->used != 2u+2u*p[1]) return false;
        for (unsigned i=2; i<r->used; i+=2) if (!p[i] && !p[i+1]) return false;
        return true;
    }
    if (q == VIN) {
        char vin[18] = {0}, folder[32];
        memcpy(vin, p+3, 17);
        return r->used == 20 && p[2] == 1 && cc_vehicle_folder(CC_VEHICLE_W251, vin, folder);
    }
    if (q == MIL || (q>=PID00 && q<=PID40)) return r->used == 6;
    if (q>=LIVE_TEMP) return r->used == (q==LIVE_RPM?4u:3u);
    return r->used == ((q == RPM || q == FREEZE) ? 5u : 4u) && p[2] == 0;
}

static void code(char out[6], const uint8_t *p)
{
    const char *hex = "0123456789ABCDEF";
    out[0] = "PCBU"[p[0] >> 6];
    out[1] = '0'+((p[0]>>4)&3);
    out[2] = hex[p[0]&15];
    out[3] = hex[p[1]>>4];
    out[4] = hex[p[1]&15];
    out[5] = 0;
}

static const char *hint(const char *c)
{
    static const char *const db[][2] = {
        {"P0087","Kraftstoff-Raildruck zu niedrig; Soll-/Istwerte vergleichen"},
        {"P0100","Luftmassenmesser Stromkreis; Stecker und Leitung prüfen"},
        {"P0101","Luftmasse unplausibel; Ansaugweg prüfen"},
        {"P0115","Kühlmitteltemperatur-Sensorkreis prüfen"},
        {"P0128","Kühlmittel bleibt unter Regeltemperatur; Temperaturverlauf prüfen"},
        {"P0171","Gemisch zu mager Bank 1; Ansauglecks prüfen"},
        {"P0172","Gemisch zu fett Bank 1; Kraftstoffkorrekturen prüfen"},
        {"P0201","Einspritzventil Zylinder 1, Stromkreis prüfen"},
        {"P0234","Ladedruck zu hoch; Ladedruckregelung prüfen"},
        {"P0299","Ladedruck zu niedrig; Ladeluftstrecke prüfen"},
        {"P0300","Mehrere oder zufällige Verbrennungsaussetzer"},
        {"P0335","Kurbelwellensensor A, Stromkreis prüfen"},
        {"P0340","Nockenwellensensor A Bank 1, Stromkreis prüfen"},
        {"P0380","Vorglühanlage Stromkreis A prüfen"},
        {"P0401","Abgasrückführung zu gering; Durchfluss prüfen"},
        {"P0402","Abgasrückführung zu hoch; Regelung prüfen"},
        {"P0420","Katalysatorwirkung Bank 1 unter Grenzwert"},
        {"P0430","Katalysatorwirkung Bank 2 unter Grenzwert"},
        {"P0562","Bordnetzspannung zu niedrig; Spannungsverlauf prüfen"},
        {"P0700","Getriebesteuerung fordert Warnlampe an; separate Diagnose nötig"},
        {"P2002","Partikelfilterwirkung Bank 1 unter Grenzwert"},
        {"P2463","Partikelfilter durch Ruß eingeschränkt; Beladung prüfen"},
        {"U0100","Kommunikation mit Motorsteuerung unterbrochen"}
    };
    for (size_t i=0; i<sizeof(db)/sizeof(db[0]); ++i)
        if (!strcmp(c,db[i][0])) return db[i][1];
    if (!strncmp(c,"P030",4) && c[4]>='1' && c[4]<='8')
        return "Verbrennungsaussetzer; letzte Ziffer = Zylinder";
    return "Definition fahrzeugspezifisch nachschlagen";
}

typedef struct { char *buf; size_t len, cap; } writer;
static void line(writer *w, const char *fmt, ...)
{
    if (w->len >= w->cap) return;
    va_list ap;
    va_start(ap,fmt);
    int n = vsnprintf(w->buf+w->len, w->cap-w->len, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= w->cap-w->len) w->len = w->cap;
    else w->len += n;
}

size_t obd_text(const obd_scan *scan, char *out, size_t cap)
{
    writer w = {out,0,cap};
    unsigned stored=0, total=0, ecu=0;
    const char *names[] = {"Gespeichert","Ausstehend","Permanent","FIN","MIL","Standbild 0","Kühlmittel","Drehzahl","Tempo","PID 00","PID 20","PID 40","Live Kühlmittel","Live Drehzahl","Live Tempo"};
    for (int i=0;i<8;i++) {
        if (obd_valid(&scan->replies[STORED][i],STORED)) stored++;
        for (unsigned q=0;q<QUERIES;q++) {
            const obd_reply *r=&scan->replies[q][i];
            if (r->need || r->bad || r->nrc) ecu |= 1u<<i;
            if (q<=PERMANENT && obd_valid(r,q)) total+=r->bytes[1];
        }
    }
    line(&w,"CarCanJar " CC_FW_VERSION " | Profil W251 | OBD-II CAN 11 Bit 500 kbit/s\r\n");
    char stamp[88]="--.--.---- --:-- (Quelle unbekannt)";
#ifdef ESP_PLATFORM
    cc_time_text(stamp,sizeof stamp);
#endif
    line(&w,"Berichtszeit: %s\r\n",stamp);
    line(&w,"Steuergeräte-Karte (OBD-Antworten):\r\n");
    for (unsigned i=0;i<8;i++) {
        bool verified=false;
        for (unsigned q=0;q<scan->attempted && q<QUERIES;q++) {
            const obd_reply *r=&scan->replies[q][i];
            if (obd_valid(r,q) || r->nrc) verified=true;
        }
        if (verified) line(&w,"0x%03X | Funktion unbekannt\r\n",0x7e8+i);
    }
    line(&w,"Kilometerstände: unbekannt\r\nCodier-Snapshots: nicht verfügbar\r\n");
    if (scan->fault) line(&w,"ABBRUCH / TEILERGEBNIS: %s\r\n",scan->fault);
    if (!stored) line(&w,"Keine gültige Antwort auf Modus 03. Fehlerstatus unbekannt!\r\n");
    line(&w,"Modus 03: %u gültige Antworten | %u Code-Einträge über alle Statusgruppen\r\n",stored,total);
    if (!ecu) line(&w,"Keine OBD-Antwort. Zündung, Adapter und Protokoll prüfen.\r\n");
    for (unsigned i=0;i<8;i++) {
        if (!(ecu & (1u<<i))) continue;
        line(&w,"\r\nAntwort-ID 0x%03X\r\n",0x7e8+i);
        for (unsigned q=0;q<scan->attempted && q<QUERIES;q++) {
            if (scan->sent_mask && !(scan->sent_mask&(1u<<q))) continue;
            const obd_reply *r=&scan->replies[q][i];
            const uint8_t *p=r->bytes;
            line(&w,"%s [%02X]: ",names[q],queries[q][1]);
            if (!obd_valid(r,q)) {
                if (r->nrc) line(&w,"Negativantwort NRC %02X (%s)\r\n",r->nrc,diag_reason(r->nrc));
                else if (r->need || r->bad) {
                    line(&w,"unvollständig/ungültig (%u/%u Bytes)",r->used,r->need);
                    for (unsigned j=0;j<r->used && j<32;j++) line(&w," %02X",p[j]);
                    line(&w,"\r\n");
                } else line(&w,"keine Antwort\r\n");
                continue;
            }
            if (q <= PERMANENT) {
                line(&w,"%u\r\n",p[1]);
                for (unsigned k=2;k<r->used;k+=2) {
                    char c[6]; code(c,p+k);
                    line(&w,"  %s  [%02X %02X]  %s\r\n",c,p[k],p[k+1],hint(c));
                    line(&w,"  https://www.google.com/search?q=Mercedes+W251+%s\r\n",c);
                }
            } else if (q==VIN) line(&w,"%.17s\r\n",(const char *)p+3);
            else if (q==MIL) line(&w,"%s, gemeldete Anzahl %u, Rohwerte %02X %02X %02X %02X\r\n",
                p[2]&128?"an":"aus",p[2]&127,p[2],p[3],p[4],p[5]);
            else if (q==FREEZE) {
                char c[6]; code(c,p+3);
                line(&w,"%s\r\n",p[3]||p[4] ? c : "kein Auslöser");
            } else if (q==TEMP) line(&w,"%d Grad C (Standbild 0)\r\n",p[3]-40);
            else if (q==RPM) line(&w,"%d U/min (Standbild 0)\r\n",(p[3]*256+p[4])/4);
            else if (q==SPEED) line(&w,"%d km/h (Standbild 0)\r\n",p[3]);
            else if (q>=PID00 && q<=PID40) line(&w,"%02X%02X%02X%02X\r\n",p[2],p[3],p[4],p[5]);
            else if (q==LIVE_TEMP) line(&w,"%d Grad C (live)\r\n",p[2]-40);
            else if (q==LIVE_RPM) line(&w,"%u U/min (live)\r\n",(p[2]*256u+p[3])/4);
            else if (q==LIVE_SPEED) line(&w,"%u km/h (live)\r\n",p[2]);
        }
    }
    line(&w,"\r\nNur emissionsbezogene OBD-Daten. Keine Vollprüfung von ABS, SRS oder anderen Mercedes-Systemen.\r\n"
            "Codes können in mehreren Gruppen vorkommen. Hinweise und Suchlinks sind keine gesicherte Ursache.\r\n");
    return w.len < cap ? w.len : 0;
}
