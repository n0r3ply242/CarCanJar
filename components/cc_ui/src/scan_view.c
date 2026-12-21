#include "scan_view.h"
#include "mb_scan.h"
#include <stdio.h>
static lv_obj_t *arc,*percent,*mode,*clock_text,*count,*stats,*txleft,*target,*txright,*rx,*live;
static lv_obj_t *center_label(lv_obj_t *p,const lv_font_t *font,lv_color_t col) {
    lv_obj_t *l=cc_label(p,font,col,"");
    lv_obj_set_style_text_align(l,LV_TEXT_ALIGN_CENTER,0);return l;
}
void scan_prompt(lv_obj_t *panel,lv_event_cb_t choose,lv_event_cb_t cancel) {
    lv_obj_clean(panel);
    lv_obj_scroll_to_y(panel,0,LV_ANIM_OFF);
    lv_obj_set_style_pad_row(panel,12,0);
    lv_label_set_text(center_label(panel,&cc_font_32,CC_COL_TEXT),"Kein Busverkehr");
    cc_label(panel,&cc_font_24,CC_COL_TEXT,"Zeit pausiert. Nur bei bekanntem CAN-Tempo und stehendem Fahrzeug bestätigen. Sonst passiv bleiben.");
    const char *names[]={"250 kbit/s bestätigt","500 kbit/s bestätigt","Nur passiv untersuchen","Abbrechen"};
    const uintptr_t values[]={250000,500000,0,0};
    for(unsigned i=0;i<4;i++){
        lv_obj_t *b=cc_button(panel,NULL,names[i],i==2,i==3?cancel:choose,(void *)values[i]);
        lv_obj_set_size(b,lv_pct(100),LV_SIZE_CONTENT);
        if(!choose)lv_obj_add_state(b,LV_STATE_DISABLED);
    }
}
void scan_view_create(lv_obj_t *panel) {
    lv_obj_set_style_pad_row(panel,5,0);
    lv_obj_t *ring=lv_obj_create(panel);
    lv_obj_set_size(ring,lv_pct(100),150);lv_obj_set_style_pad_all(ring,0,0);
    lv_obj_set_style_bg_opa(ring,LV_OPA_TRANSP,0);lv_obj_set_style_border_width(ring,0,0);
    lv_obj_remove_flag(ring,LV_OBJ_FLAG_SCROLLABLE);
    arc=lv_arc_create(ring);
    lv_obj_set_size(arc,150,150);
    lv_obj_center(arc);
    lv_obj_set_style_arc_color(arc,CC_COL_BORDER,LV_PART_MAIN);
    lv_obj_set_style_arc_color(arc,CC_COL_ACCENT,LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(arc,12,LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc,12,LV_PART_INDICATOR);
    lv_obj_remove_style(arc,NULL,LV_PART_KNOB);
    lv_obj_remove_flag(arc,LV_OBJ_FLAG_CLICKABLE);
    lv_arc_set_bg_angles(arc,0,360);lv_arc_set_rotation(arc,270);lv_arc_set_range(arc,0,100);
    percent=center_label(panel,&cc_font_48,CC_COL_TEXT);
    mode=center_label(panel,&cc_font_24,CC_COL_TEXT);
    clock_text=center_label(panel,&cc_font_24,CC_COL_TEXT);
    count=center_label(panel,&cc_font_24,CC_COL_TEXT);
    stats=center_label(panel,&cc_font_24,CC_COL_TEXT);
    lv_obj_t *line=lv_obj_create(panel);
    lv_obj_set_size(line,lv_pct(100),LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(line,LV_OPA_TRANSP,0);lv_obj_set_style_border_width(line,0,0);
    lv_obj_set_style_pad_all(line,0,0);lv_obj_set_style_pad_column(line,8,0);
    lv_obj_set_flex_flow(line,LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(line,LV_FLEX_ALIGN_CENTER,LV_FLEX_ALIGN_CENTER,LV_FLEX_ALIGN_CENTER);
    txleft=cc_label(line,&cc_font_24,CC_COL_TEXT,"");target=cc_label(line,&cc_font_32,CC_COL_ACCENT,"");txright=cc_label(line,&cc_font_24,CC_COL_TEXT,"");
    lv_obj_set_width(txleft,LV_SIZE_CONTENT);lv_obj_set_width(target,LV_SIZE_CONTENT);lv_obj_set_width(txright,LV_SIZE_CONTENT);
    lv_obj_remove_flag(line,LV_OBJ_FLAG_SCROLLABLE);
    rx=center_label(panel,&cc_font_24,CC_COL_TEXT);
    live=center_label(panel,&cc_font_24,CC_COL_TEXT2);
}
void scan_view_update(const diag_view *v) {
    unsigned pc=v->total?100*v->done/v->total:0;
    lv_arc_set_value(arc,pc);lv_label_set_text_fmt(percent,"%u %%",pc);
    const char *phase=v->phase==1?"Passiv":v->phase==2||v->phase==3?xxl_protocol_name(v->protocol):v->phase==4?"Speichern":"Start";
    if(v->phase==2||v->phase==3)lv_label_set_text_fmt(mode,"%s · %u kbit/s · %u Bit",phase,(unsigned)v->rate/1000,v->extended?29:11);
    else lv_label_set_text_fmt(mode,"%s · %u kbit/s",phase,(unsigned)v->rate/1000);
    unsigned e=v->elapsed_ms/1000,r=(v->remaining_ms+999)/1000;
    lv_label_set_text_fmt(clock_text,"Zeit %02u:%02u  |  Max. %02u:%02u",e/60,e%60,r/60,r%60);
    lv_label_set_text_fmt(count,"Schritte %u / %u",v->done,v->total);
    lv_label_set_text_fmt(stats,"+%u  -%u  Timeout %u\nÜbersprungen %u",v->positive,v->negative,v->timeouts,v->skipped);
    if(v->phase==1){
        lv_label_set_text_fmt(mode,"%s · %u kbit/s",v->window>1?"Bestätigung":"CAN prüfen",(unsigned)v->rate/1000);
        lv_label_set_text_fmt(stats,"Fenster %u/%u · %u Frames\n%u IDs · %u Fehler",v->window,MB_WINDOWS,v->valid,v->ids,v->errors);
        lv_label_set_text(txleft,"Nur Empfang");lv_label_set_text(target,"");lv_label_set_text(txright,"");
    }else if(v->tx&&v->extended){
        lv_label_set_text_fmt(txleft,"TX %02X %02X",(unsigned)(v->tx>>24),(unsigned)(v->tx>>16)&255);
        lv_label_set_text_fmt(target,"%02X",(unsigned)(v->tx>>8)&255);
        lv_label_set_text_fmt(txright,"%02X",(unsigned)v->tx&255);
    }else{
        lv_label_set_text(txleft,"TX");lv_label_set_text(txright,"");
        if(v->tx)lv_label_set_text_fmt(target,"%03X",(unsigned)v->tx);else lv_label_set_text(target,"-");
    }
    if(v->phase==1)lv_label_set_text(rx,"");
    else if(v->rx)lv_label_set_text_fmt(rx,v->extended?"RX erwartet: %08X":"RX erwartet: %03X",(unsigned)v->rx);
    else lv_label_set_text(rx,"RX erwartet: -");
    char d[25]={0};
    for(unsigned i=0;i<v->dlc&&i<8;i++)snprintf(d+3*i,sizeof(d)-3*i,"%02X ",v->bytes[i]);
    if(v->phase==1&&!v->valid)lv_label_set_text(live,"Noch keine Frames");
    else if(v->frames)lv_label_set_text_fmt(live,v->live_ext?"RX %08X · %u Frames\n%s":"RX %03X · %u Frames\n%s",(unsigned)v->live_id,v->frames,d);
    else lv_label_set_text(live,"Live: noch keine Frames");
}
