#ifdef ESP_PLATFORM
#include "cc_ui_priv.h"
#include "diagnosis.h"
#include "scan_view.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static lv_obj_t *panel, *info, *body, *large;
static lv_timer_t *scan_timer;
static const char *report;
static char *archive;
static unsigned offset, next;
static bool active, prompting;
static unsigned deleting;

static lv_obj_t *button(const char *text, lv_event_cb_t event, bool primary)
{
    lv_obj_t *b=cc_button(panel,NULL,text,primary,event,NULL);
    lv_obj_set_size(b,lv_pct(100),LV_SIZE_CONTENT);

    return b;
}

static void home(lv_event_t *e) { (void)e; cc_ui_show(CC_PAGE_DTC); }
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
    char codes[180]={0};
    unsigned used=0;
    for (const char *r=buf; *r; r++) {
        if ((r==buf || r[-1]=='\n') && r[0]==' ' && r[1]==' ' && r[2] && strchr("PCBU",r[2]) &&
            strlen(r)>=10 && r[7]==' ' && r[9]=='[' && used+7<sizeof codes) {
            memcpy(codes+used,r+2,5);
            used+=5;
            codes[used++]=' ';
        }
    }
    lv_label_set_text(large,codes);
    if (used) lv_obj_remove_flag(large,LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(large,LV_OBJ_FLAG_HIDDEN);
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
    lv_obj_scroll_to_y(panel,0,LV_ANIM_OFF);
    button("Übersicht",home,false);
    lv_obj_t *status=cc_label(panel,&cc_body,id?CC_COL_TEXT:CC_COL_WARN,"");
    (void)status;
    if (id) lv_label_set_text_fmt(status,"Intern gespeichert #%u   |   USB: reports %u",id,id);
    else lv_label_set_text(status,"Speicherung nicht bestätigt!");
    if (chunk(0) && report[chunk(0)]) {
        button("Vorige",previous,false);
        button("Weiter",forward,false);
    }
    lv_obj_t *box=lv_obj_create(panel);
    lv_obj_set_size(box,lv_pct(100),380);
    (void)box;
    lv_obj_set_style_bg_color(box,CC_COL_SURFACE,0);
    lv_obj_set_scroll_dir(box,LV_DIR_VER);
    lv_obj_set_flex_flow(box,LV_FLEX_FLOW_COLUMN);
    large=cc_label(box,&cc_font_48,CC_COL_WARN,"");
    body=cc_label(box,&cc_body,CC_COL_TEXT,"");
    lv_obj_set_width(body,lv_pct(100));
    lv_label_set_long_mode(body,LV_LABEL_LONG_MODE_WRAP);
    offset=0;
    render();
}

static void choose(lv_event_t *e)
{
    diag_choose_rate((uintptr_t)lv_event_get_user_data(e));
}
static void cancel_prompt(lv_event_t *e) { (void)e;diag_cancel(); }
static void progress_page(void)
{
    prompting=false;
    lv_obj_clean(panel);
    lv_obj_scroll_to_y(panel,0,LV_ANIM_OFF);
    scan_view_create(panel);
    info=cc_label(panel,&cc_font_24,CC_COL_TEXT,"");
    button("Scan abbrechen",stop,true);
}
static void check(lv_timer_t *t)
{
    if (diag_busy()) {
        diag_view v;diag_snapshot(&v);
        if(v.paused){
            if(!prompting){prompting=true;scan_prompt(panel,choose,cancel_prompt);}
            return;
        }
        if(prompting)progress_page();
        scan_view_update(&v);
        if(v.phase==2||v.phase==3)
            lv_label_set_text_fmt(info,"%s · %s",v.decision==RATE_MANUAL?"Manuell":"Automatisch",
                v.no_obd?"PID 00 ohne Antwort":v.tx==0x7df||v.tx==0x18db33f1?"OBD-Anfrage":"Diagnose läuft");
        return;
    }
    lv_timer_delete(t);
    scan_timer=NULL;
    report=diag_result();
    show_report(diag_saved());
    diag_view v;diag_snapshot(&v);
    static const char *const result[]={"","Kein Busverkehr","Zu wenig Daten","Bitrate nicht eindeutig","CAN-Messfehler","Bitrate ungeeignet","Automatisch erkannt","Manuell bestätigt","Nur Empfang"};
    if(v.decision<sizeof(result)/sizeof(*result)){
        if(v.failure)lv_label_set_text(large,v.failure);
        else if(v.decision==RATE_AUTO||v.decision==RATE_MANUAL)
            lv_label_set_text_fmt(large,"%s · %u kbit/s",result[v.decision],(unsigned)v.rate/1000);
        else lv_label_set_text(large,result[v.decision]);
        lv_obj_set_style_text_font(large,&cc_font_24,0);
        lv_obj_remove_flag(large,LV_OBJ_FLAG_HIDDEN);
    }
}

static void start(lv_event_t *e)
{
    cc_log_status_t log;
    cc_hal_log_get_status(&log);
    cc_can_stats_t can;
    cc_hal_can_get_stats(&can);
    if (log.active || !can.listen_only) {
        lv_label_set_text(info,"Erst Logger stoppen. Passiver CAN erforderlich.");
        return;
    }
    scan_timer=lv_timer_create(check,200,NULL);
    if (!scan_timer || !diag_start(active)) {
        if (scan_timer) lv_timer_delete(scan_timer);
        scan_timer=NULL;
        lv_label_set_text(info,"Start nicht möglich. CAN prüfen oder gespeicherten Bericht löschen (max. 8).");
        return;
    }
    progress_page();
    diag_view v;diag_snapshot(&v);scan_view_update(&v);
}

static void confirm(lv_event_t *e)
{
    uintptr_t mode=(uintptr_t)lv_event_get_user_data(e);
    active=mode!=0;
    lv_obj_clean(panel);
    lv_obj_scroll_to_y(panel,0,LV_ANIM_OFF);
    button("Abbrechen",home,false);
    info=cc_label(panel,&cc_body,CC_COL_WARN,active?"XXL-Diagnose nur lesen":"Nur passiv");
    lv_obj_t *note=cc_notice(panel,CC_ICON_SHIELD,
        active?"Gesichertes stehendes Fahrzeug, Zündung ein, Motor aus, kein anderer Tester. Nur bestätigte 250/500 kbit/s. OBD, UDS, KWP; kein Schreiben.":
        "Nur Empfang, kein ACK und keine Sendung. Auch stille Bitraten werden dokumentiert.",true);
    lv_obj_set_width(note,lv_pct(100));
    unsigned n;uint32_t ms=diag_estimate(active,&n);
    lv_obj_t *plan=cc_label(panel,&cc_font_24,CC_COL_TEXT,"");
    lv_label_set_text_fmt(plan,"Max. %u Abfragen · %02u:%02u min",n,(unsigned)(ms/60000),(unsigned)((ms/1000)%60));
    button("Bestätigen und starten",start,true);
}
static void erase_saved(lv_event_t *e)
{
    (void)e;
    if (diag_delete(deleting)) cc_ui_show(CC_PAGE_DTC);
    else lv_label_set_text(info,"Löschen fehlgeschlagen.");
}
static void ask_delete(lv_event_t *e)
{
    deleting=(unsigned)(uintptr_t)lv_event_get_user_data(e);
    lv_obj_clean(panel);
    button("Abbrechen",home,false);
    info=cc_label(panel,&cc_body,CC_COL_WARN,"Bericht dauerhaft löschen?");
    lv_label_set_text_fmt(info,"Scan #%u dauerhaft löschen?",deleting);
    button("Ja, löschen",erase_saved,true);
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
    panel=c;lv_obj_set_style_pad_row(panel,14,0);
    cc_button(panel,NULL,"Passiver Flächenscan",true,confirm,(void *)0);
    cc_button(panel,NULL,"Mercedes Universal XXL",false,confirm,(void *)1);
    info=cc_label(panel,&cc_body,CC_COL_TEXT,"Mercedes Universal · JSON intern");
    lv_obj_t *note=cc_notice(panel,CC_ICON_INFO,
        "XXL: OBD, UDS und KWP über CAN. Keine Schreibdienste. USB: ToCa-Export.html. Max. 8 Berichte; kein automatisches Überschreiben.",false);
    lv_obj_set_width(note,lv_pct(100));
    unsigned ids[8];
    unsigned n=diag_ids(ids);
    lv_obj_t *label=cc_label(panel,&cc_body,CC_COL_TEXT2,n?"Interne Berichte, neuester zuerst":"Noch keine internen Berichte");
    lv_label_set_text_fmt(label,"Interne Berichte: %u/8 belegt",n);
    for (unsigned i=0;i<n;i++) {
        char name[32];
        snprintf(name,sizeof(name),"Scan #%u",ids[i]);
        lv_obj_t *b=cc_button(panel,CC_ICON_FILE,name,false,open_saved,(void *)(uintptr_t)ids[i]);
        lv_obj_set_size(b,lv_pct(100),LV_SIZE_CONTENT);
        (void)b;
        cc_button(panel,NULL,"Löschen",false,ask_delete,(void *)(uintptr_t)ids[i]);
    }
}
#endif
