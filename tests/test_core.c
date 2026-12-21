/*
 * Host-Tests für cc_core (plattformunabhängige Logik).
 * Bau/Ausführung: siehe simulator/CMakeLists.txt (Ziel carcanjar_tests) bzw. docs/DEVELOPMENT.md
 */
#include <stdio.h>
#include <string.h>
#include "cc_savvycan.h"
#include "cc_sniffer.h"
#include "cc_lab.h"
#include "cc_vehicle.h"
#include "obd.h"
#include "portrait.h"
#include "cc_diag.h"

static int s_fail;
#define CHECK(c) do { if (!(c)) { printf("FEHLER %s:%d: %s\n", __FILE__, __LINE__, #c); s_fail++; } } while (0)

static cc_sniffer_table_t T;
static cc_sniff_entry_t A[CC_SNIFFER_MAX_IDS], B[CC_SNIFFER_MAX_IDS];

static void obd_tests(void)
{
    static obd_scan s;
    static char txt[1048576];
    uint8_t d[8];
    const unsigned services[]={3,7,10,9,1,2,2,2,2,1,1,1,1,1,1};
    for (unsigned q=0;q<QUERIES;q++) {
        CHECK(obd_request(q,d) && d[1]==services[q]);
        CHECK(d[0]<=3 && d[3]==0);
    }
    CHECK(!obd_request(QUERIES,d));
    CHECK(obd_text(&s,txt,sizeof txt) && strstr(txt,"unbekannt"));
    obd_reply *r=&s.replies[STORED][0];
    CHECK(obd_feed(r,STORED,(uint8_t[]){16,8,67,3,3,1,0xC1,0},8));
    CHECK(!obd_valid(r,STORED));
    obd_feed(r,STORED,(uint8_t[]){0x21,0x02,0x99},3);
    CHECK(obd_valid(r,STORED));
    s.attempted=QUERIES;
    r=&s.replies[PENDING][1];
    obd_feed(r,PENDING,(uint8_t[]){2,0x47,0},3);
    CHECK(obd_valid(r,PENDING));
    r=&s.replies[PERMANENT][1];
    obd_feed(r,PERMANENT,(uint8_t[]){3,0x7f,10,0x11},4);
    CHECK(!obd_valid(r,PERMANENT) && r->nrc==17);
    r=&s.replies[VIN][0];
    CHECK(obd_feed(r,VIN,(uint8_t[]){16,20,0x49,2,1,'W','D','C'},8));
    obd_feed(r,VIN,(uint8_t[]){33,'2','5','1','1','2','3','4'},8);
    obd_feed(r,VIN,(uint8_t[]){34,'5','6','7','8','9','0','1'},8);
    CHECK(obd_valid(r,VIN));
    r=&s.replies[RPM][0];
    obd_feed(r,RPM,(uint8_t[]){5,66,12,0,0x0f,0xa0},6);
    CHECK(obd_text(&s,txt,sizeof txt)>0);
    CHECK(strstr(txt,"P0301") && strstr(txt,"U0100") && strstr(txt,"P0299"));
    CHECK(strstr(txt,"WDC25112345678901") && strstr(txt,"1000 U/min"));
    CHECK(strstr(txt,"0x7E9") && strstr(txt,"NRC 11"));
    CHECK(!obd_text(&s,txt,24));
    obd_reply bad={0};
    CHECK(obd_feed(&bad,STORED,(uint8_t[]){16,8,67,3,3,1,3,2},8));
    obd_feed(&bad,STORED,(uint8_t[]){34,3,3},3);
    CHECK(bad.bad && !obd_valid(&bad,STORED));
    bad=(obd_reply){0};
    CHECK(!obd_feed(&bad,STORED,(uint8_t[]){16,255,67,3,3,1,3,2},8));
    CHECK(!obd_valid(&bad,STORED));
    memset(&s,0,sizeof s);
    s.attempted=3;
    for (unsigned q=0;q<3;q++) for (unsigned i=0;i<8;i++) {
        r=&s.replies[q][i];
        uint8_t first[]={18,0,64+services[q],255,0,0x87,0,0x87};
        CHECK(obd_feed(r,q,first,8));
        for (unsigned k=0;k<73;k++) {
            uint8_t cf[8]={32+((k+1)%16)};
            for (unsigned j=1;j<8;j++) cf[j]=(7*k+j)%2 ? 0 : 0x87;
            obd_feed(r,q,cf,8);
        }
        CHECK(obd_valid(r,q));
    }
    CHECK(obd_text(&s,txt,sizeof(txt)-128)>0 && strstr(txt,"6120 Code"));
}
int main(void)
{
    obd_tests();
    for (int x=0;x<480;x++) for (int y=0;y<800;y++) {
        int i=portrait_index(x,y);
        CHECK(i>=0 && i<384000 && portrait_x(i/800)==x && portrait_y(i%800)==y);
    }
    char status[256];
    diag_status_text(12,status,sizeof status);
    CHECK(strstr(status,"Ausstehend") && strstr(status,"Bestätigt"));
    CHECK(!strcmp(diag_reason(0x11),"Dienst nicht unterstützt"));
    CHECK(!strcmp(diag_reason(0xfe),"Unbekannt"));
    static obd_scan map;
    map.attempted=1;
    static char summary[4096];
    for (int i=0;i<4;i++) obd_feed(&map.replies[0][i],0,(uint8_t[]){2,0x43,0},3);
    obd_feed(&map.replies[0][5],0,(uint8_t[]){2,0x45,0},3);
    CHECK(obd_text(&map,summary,sizeof summary)>0);
    CHECK(strstr(summary,"0x7E8 |") && strstr(summary,"0x7E9 |") && strstr(summary,"0x7EA |") && strstr(summary,"0x7EB |"));
    CHECK(!strstr(summary,"0x7ED") && strstr(summary,"Quelle unbekannt"));

    /* SavvyCAN-Zeile: exakt wie SavvyCAN nativeCSVRow (8 Datenspalten, abschließendes Komma) */
    char row[CC_SAVVYCAN_ROW_MAX];
    cc_frame_t f = { .ts_us = 123456, .id = 0x7E8, .dlc = 3, .flags = 0, .data = { 0x03, 0x41, 0x0C } };
    cc_savvycan_format_row(row, sizeof(row), &f, 0);
    CHECK(strcmp(row, "123456,000007E8,false,Rx,0,3,03,41,0C,00,00,00,00,00,\n") == 0);
    cc_frame_t fx = { .ts_us = 1, .id = 0x18DAF110, .dlc = 8, .flags = CC_FRAME_FLAG_EXT, .data = { 1, 2, 3, 4, 5, 6, 7, 0xFF } };
    cc_savvycan_format_row(row, sizeof(row), &fx, 0);
    CHECK(strcmp(row, "1,18DAF110,true,Rx,0,8,01,02,03,04,05,06,07,FF,\n") == 0);

    /* ID-Filter */
    CHECK(cc_id_matches_filter(0x7E8, ""));
    CHECK(cc_id_matches_filter(0x7E8, "7E"));
    CHECK(cc_id_matches_filter(0x7E8, "0x7e8"));
    CHECK(!cc_id_matches_filter(0x7E8, "7F"));
    CHECK(cc_id_matches_filter(0x18DAF110, "18DA"));

    /* Bitanzahl (ohne Stuffing) */
    CHECK(cc_frame_bits(&f) == 47 + 24);
    CHECK(cc_frame_bits(&fx) == 67 + 64);

    /* Sniffer-Tabelle: Änderungsmaske */
    cc_sniffer_reset(&T);
    cc_frame_t a = { .ts_us = 1000, .id = 0x100, .dlc = 2, .data = { 1, 2 } };
    cc_sniffer_update(&T, &a);
    a.ts_us = 2000; a.data[1] = 3;
    cc_sniff_entry_t *e = cc_sniffer_update(&T, &a);
    CHECK(T.n == 1 && e->changed_mask == 0x02 && e->count == 2 && e->period_us == 1000);

    /* Signal-Labor: Byte 0 rauscht in Referenz, Byte 1 ändert sich nur im Ereignis */
    cc_sniffer_reset(&T);
    uint64_t t = 0;
    for (int i = 0; i < 100; i++) {   /* Referenz 0..1 s */
        cc_frame_t x = { .ts_us = t += 10000, .id = 0x200, .dlc = 2, .data = { (uint8_t)i, 0 } };
        cc_sniffer_update(&T, &x);
    }
    static cc_lab_t lab;
    lab.ref_start_us = 0;
    lab.ref_end_us = t;
    lab.ref_n = T.n;
    memcpy(A, T.e, sizeof(cc_sniff_entry_t) * T.n);
    lab.ref = A;
    lab.evt_start_us = t;
    for (int i = 0; i < 100; i++) {   /* Ereignis */
        cc_frame_t x = { .ts_us = t += 10000, .id = 0x200, .dlc = 2, .data = { (uint8_t)(i + 100), 1 } };
        cc_sniffer_update(&T, &x);
    }
    cc_frame_t n = { .ts_us = t, .id = 0x555, .dlc = 1, .data = { 9 } };
    cc_sniffer_update(&T, &n);
    memcpy(B, T.e, sizeof(cc_sniff_entry_t) * T.n);
    cc_lab_analyze(&lab, B, T.n);
    CHECK(lab.res_n == 2);
    CHECK(lab.res[0].id == 0x200 && lab.res[0].byte_mask == 0x02 && !lab.res[0].new_id);
    CHECK(lab.res[1].id == 0x555 && lab.res[1].new_id);

    char folder[32];
    CHECK(cc_vehicle_folder(CC_VEHICLE_W639, "wdf63912345678901", folder));
    CHECK(strcmp(folder, "W639_WDF63912345678901") == 0);
    CHECK(cc_vehicle_folder(CC_VEHICLE_W251, "ABC12345678901234", folder));
    CHECK(strcmp(folder, "W251_ABC12345678901234") == 0);
    CHECK(!cc_vehicle_folder(CC_VEHICLE_W639, "123", folder));
    CHECK(!cc_vehicle_folder(CC_VEHICLE_W639, "ABC1234567890123/", folder));
    CHECK(!cc_vehicle_folder(CC_VEHICLE_W639, "ABC1234567890123I", folder));
    /* Fahrzeugprofile: keine erfundenen Signale */
    for (int i = 0; i < CC_VEHICLE_COUNT; i++) {
        CHECK(cc_vehicle_get((cc_vehicle_id_t)i)->signal_count == 0);
    }
    CHECK(cc_vehicle_by_key("w639") == cc_vehicle_get(CC_VEHICLE_W639));

    printf(s_fail ? "%d Test(s) FEHLGESCHLAGEN\n" : "Alle Tests bestanden\n", s_fail);
    return s_fail ? 1 : 0;
}
