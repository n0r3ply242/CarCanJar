#ifdef ESP_PLATFORM
#include "cc_ui_priv.h"
#include "diagnosis.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static lv_obj_t *panel, *info, *body;
static lv_timer_t *scan_timer;
static const char *report;
static char *archive;
static unsigned offset, next;

static lv_obj_t *button(const char *text, int x, int w, lv_event_cb_t event, bool primary)
{
    lv_obj_t *b=cc_button(panel,NULL,text,primary,event,NULL);
    lv_obj_set_size(b,w,54);
    lv_obj_set_pos(b,x,8);
    return b;
}

static void home(lv_event_t *e) { cc_ui_show(CC_PAGE_DTC); }
static void stop(lv_event_t *e)
{
    diag_cancel();
    lv_label_set_text(info,"Abbruch angefordert. Bitte warten.");
}

static unsigned chunk(unsigned pos)
{
    unsigned n=0;
    while (n<1200 && report[pos+n]) n++;
    while (n && ((unsigned char)report[pos+n]&0xc0)==0x80) n--;
    return pos+n;
}

static void render(void)
{
    char buf[1201];
    next=chunk(offset);
    memcpy(buf,report+offset,next-offset);
    buf[next-offset]=0;
    lv_label_set_text(body,buf);
    lv_obj_scroll_to_y(lv_obj_get_parent(body),0,LV_ANIM_OFF);
}

static void forward(lv_event_t *e)
{
    if (report[next]) { offset=next; render(); }
}
static void previous(lv_event_t *e)
{
    unsigned pos=0;
    while (chunk(pos)<offset) pos=chunk(pos);
    offset=pos;
    render();
}

static void show_report(unsigned id)
{
    lv_obj_clean(panel);
    button("Übersicht",12,142,home,false);
    lv_obj_t *status=cc_label(panel,&cc_font_18,id?CC_COL_TEXT:CC_COL_WARN,"");
    lv_obj_set_pos(status,168,24);
    if (id) lv_label_set_text_fmt(status,"Intern gespeichert #%u   |   USB: reports %u",id,id);
    else lv_label_set_text(status,"Speicherung nicht bestätigt!");
    if (chunk(0) && report[chunk(0)]) {
        button("Vorige",556,105,previous,false);
        button("Weiter",668,115,forward,false);
    }
    lv_obj_t *box=lv_obj_create(panel);
    lv_obj_set_size(box,776,335);
    lv_obj_set_pos(box,12,70);
    lv_obj_set_style_bg_color(box,CC_COL_SURFACE,0);
    lv_obj_set_scroll_dir(box,LV_DIR_VER);
    body=cc_label(box,&cc_font_18,CC_COL_TEXT,"");
    lv_obj_set_width(body,lv_pct(100));
    lv_label_set_long_mode(body,LV_LABEL_LONG_MODE_WRAP);
    offset=0;
    render();
}

static void check(lv_timer_t *t)
{
    if (diag_busy()) return;
    lv_timer_delete(t);
    scan_timer=NULL;
    report=diag_result();
    show_report(diag_saved());
}

static void start(lv_event_t *e)
{
    cc_log_status_t log;
    cc_hal_log_get_status(&log);
    cc_can_stats_t can;
    cc_hal_can_get_stats(&can);
    if (log.active || !can.running || can.bitrate!=500000 || !can.listen_only) {
        lv_label_set_text(info,"Erst Logger stoppen und passiven CAN mit 500 kbit/s starten.");
        return;
    }
    scan_timer=lv_timer_create(check,200,NULL);
    if (!scan_timer || !diag_start()) {
        if (scan_timer) lv_timer_delete(scan_timer);
        scan_timer=NULL;
        lv_label_set_text(info,"Start nicht möglich. CAN und Speicher prüfen.");
        return;
    }
    lv_obj_clean(panel);
    button("Abbrechen",12,168,stop,true);
    info=cc_label(panel,&cc_font_18,CC_COL_WARN,"Aktive OBD-Leseabfrage. Bitte warten.");
    lv_obj_set_pos(info,198,23);
    lv_obj_t *note=cc_notice(panel,CC_ICON_INFO,
        "ToCa liest Fehler und verfügbare Standbilddaten aus. Nach Abschluss wird der Bericht intern gespeichert.",false);
    lv_obj_set_width(note,760);
    lv_obj_set_pos(note,18,102);
}

static void confirm(lv_event_t *e)
{
    lv_obj_clean(panel);
    button("Abbrechen",12,170,home,false);
    button("Jetzt auslesen",540,244,start,true);
    info=cc_label(panel,&cc_font_18,CC_COL_WARN,"W251   |   OBD-II über CAN");
    lv_obj_set_pos(info,196,24);
    lv_obj_t *note=cc_notice(panel,CC_ICON_SHIELD,
        "Nur im Stand bei gesichertem Fahrzeug. Zündung ein, Motor aus. Geprüfter Adapter, 11 Bit und 500 kbit/s erforderlich. "
        "Kein zweiter Tester. Nur lesende Anfragen, kein Löschen und keine Codierung. "
        "Auch ein erfolgloser Scan belegt einen der acht Speicherplätze.",true);
    lv_obj_set_width(note,760);
    lv_obj_set_pos(note,18,92);
}

static void open_saved(lv_event_t *e)
{
    unsigned id=(unsigned)(uintptr_t)lv_event_get_user_data(e);
    size_t len;
    uint32_t crc;
    archive=diag_load(id,&len,&crc);
    if (!archive) {
        lv_label_set_text(info,"Lesefehler: Bericht nicht verfügbar.");
        return;
    }
    report=archive;
    show_report(id);
}

void scan_destroy(void)
{
    if (scan_timer) lv_timer_delete(scan_timer);
    scan_timer=NULL;
    free(archive);
    archive=NULL;
}

void page_dtc_create(lv_obj_t *c)
{
    panel=c;
    if (!g_cc.vehicle || g_cc.vehicle->id!=CC_VEHICLE_W251) {
        cc_notice(c,CC_ICON_INFO,"Aktive OBD-Lesediagnose ist nur im Profil W251 verfügbar.",false);
        return;
    }
    button("W251 auslesen",12,222,confirm,true);
    info=cc_label(panel,&cc_font_18,CC_COL_TEXT,"OBD-II   |   Fehlerspeicher und Standbild");
    lv_obj_set_pos(info,250,24);
    lv_obj_t *note=cc_notice(panel,CC_ICON_INFO,
        "Nur abgasrelevante OBD-Daten. Kein ABS- oder Airbag-Scan. Die letzten acht Berichte bleiben ohne SD gespeichert. "
        "USB-Export am PC über ToCa-Export.html.",false);
    lv_obj_set_width(note,776);
    lv_obj_set_pos(note,12,78);
    unsigned ids[8];
    unsigned n=diag_ids(ids);
    lv_obj_t *label=cc_label(panel,&cc_font_18,CC_COL_TEXT2,n?"Interne Berichte, neuester zuerst":"Noch keine internen Berichte");
    lv_obj_set_pos(label,16,197);
    for (unsigned i=0;i<n;i++) {
        char name[32];
        snprintf(name,sizeof(name),"Scan #%u",ids[i]);
        lv_obj_t *b=cc_button(panel,CC_ICON_FILE,name,false,open_saved,(void *)(uintptr_t)ids[i]);
        lv_obj_set_size(b,185,63);
        lv_obj_set_pos(b,12+(i%4)*196,232+(i/4)*78);
    }
}
#endif
