#ifdef ESP_PLATFORM
#include "cc_ui_priv.h"
#include "toca_bsp.h"
#include <dirent.h>
#include <sys/stat.h>
#include <stdio.h>
#include <string.h>

static lv_obj_t *ssid, *password, *vin, *message, *keyboard;

void extra_open(lv_event_t *e)
{
    cc_ui_show((cc_page_t)(intptr_t)lv_event_get_user_data(e));
}

static void focus(lv_event_t *e)
{
    lv_obj_t *field=lv_event_get_target_obj(e);
    lv_keyboard_set_textarea(keyboard,field);
    lv_obj_move_to_index(keyboard,lv_obj_get_index(field)+1);
    lv_obj_scroll_to_view(field,LV_ANIM_OFF);
}

static lv_obj_t *input(lv_obj_t *c, const char *hint, int limit)
{
    lv_obj_t *t = lv_textarea_create(c);
    lv_textarea_set_one_line(t, true);
    lv_textarea_set_max_length(t, limit);
    lv_textarea_set_placeholder_text(t, hint);
    lv_obj_set_size(t,lv_pct(100),68);

    lv_obj_add_event_cb(t, focus, LV_EVENT_CLICKED, NULL);
    return t;
}

static void keys(lv_obj_t *c, lv_obj_t *t, const char *help)
{
    message = cc_label(c, &cc_font_24, CC_COL_TEXT2, help);
    lv_obj_set_width(message,lv_pct(100));
    (void)message;
    keyboard = lv_keyboard_create(c);
    lv_obj_set_size(keyboard,lv_pct(100),310);
    (void)keyboard;
    lv_keyboard_set_textarea(keyboard, t);
    lv_obj_move_to_index(keyboard,lv_obj_get_index(t)+1);
    lv_obj_set_style_text_font(keyboard, &lv_font_montserrat_24, LV_PART_ITEMS);
}

static void connect_cb(lv_event_t *e)
{
    if (lv_event_get_user_data(e)) {
        wifi_off();
        lv_label_set_text(message, "WLAN aus");
    } else {
        bool ok = wifi_join(lv_textarea_get_text(ssid), lv_textarea_get_text(password));
        lv_label_set_text(message, ok ? "Status oben: Nur IP = Internet nicht bestätigt. Internet = Test erfolgreich."
                                      : "SSID (1-32 Byte) und Passwort (8-63 Byte) prüfen. Ggf. neu starten.");
    }
    lv_textarea_set_text(password, "");
}

static lv_timer_t *search_timer;
static lv_obj_t *networks;
static void select_ssid(lv_event_t *e)
{
    int db;
    lv_textarea_set_text(ssid,wifi_found((uintptr_t)lv_event_get_user_data(e),&db));
    lv_textarea_set_text(password,"");
    lv_keyboard_set_textarea(keyboard,password);
    lv_obj_move_to_index(keyboard,lv_obj_get_index(password)+1);
    lv_obj_scroll_to_view(password,LV_ANIM_OFF);
}
static void collect(lv_timer_t *timer)
{
    int count=wifi_collect();
    if (count==-1) return;
    lv_timer_delete(timer);
    search_timer=NULL;
    lv_obj_clean(networks);
    if (count<=0) cc_label(networks,&cc_font_24,CC_COL_WARN,"Keine Netze gefunden");
    for (int i=0;i<count;i++) {
        char label[80];
        int db;
        const char *name=wifi_found(i,&db);
        if (!*name) continue;
        snprintf(label,sizeof label,"%s (%d dBm)",name,db);
        cc_button(networks,NULL,label,false,select_ssid,(void *)(uintptr_t)i);
    }
}
void wifi_close_page(void)
{
    if (search_timer) { lv_timer_delete(search_timer); search_timer=NULL; }
}
static void search_cb(lv_event_t *e)
{
    if (search_timer) return;
    lv_obj_clean(networks);
    int prior=wifi_collect();
    if (prior!=-1 && !wifi_search()) {
        cc_label(networks,&cc_font_24,CC_COL_WARN,"Suche derzeit nicht möglich. Erneut versuchen.");
        return;
    }
    cc_label(networks,&cc_font_24,CC_COL_TEXT,"Suche …");
    search_timer=lv_timer_create(collect,250,NULL);
}
static void saved_cb(lv_event_t *e)
{
    uintptr_t action=(uintptr_t)lv_event_get_user_data(e);
    bool ok=action<4?wifi_recall(action):wifi_forget(action-4);
    if (ok) cc_ui_show(CC_PAGE_WIFI);
    else lv_label_set_text(message,"Netz konnte nicht geändert werden.");
}
void page_wifi(lv_obj_t *c)
{
    cc_button(c,NULL,"Netze suchen",true,search_cb,NULL);
    networks=cc_scroll_col(c);
    ssid=input(c,"Netzname (SSID)",32);
    password=input(c,"Passwort",63);
    lv_textarea_set_password_mode(password,true);
    cc_button(c,NULL,"Speichern und verbinden",true,connect_cb,NULL);
    cc_button(c,NULL,"Bis Neustart ausschalten",false,connect_cb,(void *)1);
    keys(c,password,"WPA2 · Letzte vier Netze im Gerätespeicher. Internettest über Google alle 60 s.");
    for (unsigned i=0;i<4 && *wifi_known(i);i++) {
        lv_obj_t *box=cc_card(c,0,0);
        cc_button(box,NULL,wifi_known(i),false,saved_cb,(void *)(uintptr_t)i);
        cc_button(box,NULL,"Netz vergessen",false,saved_cb,(void *)(uintptr_t)(i+4));
    }
}

static void save_cb(lv_event_t *e)
{
    char folder[32];
    const char *value = lv_textarea_get_text(vin);
    if (!cc_vehicle_folder(g_cc.vehicle->id, value, folder)) {
        lv_label_set_text(message, "FIN: 17 Buchstaben oder Ziffern, ohne I, O und Q.");
    } else if (!cc_folder_select(g_cc.vehicle->id, value)) {
        lv_label_set_text(message, "Aufnahme stoppen und FAT32-Karte prüfen. Ordner konnte nicht geöffnet werden.");
    } else {
        cc_ui_show(CC_PAGE_LOGGER);
    }
}

void page_fin(lv_obj_t *c)
{
    vin = input(c,"FIN / VIN (17 Zeichen)", 17);
    const char *old = strchr(cc_folder_name(), '_');
    if (old) lv_textarea_set_text(vin, old+1);
    cc_button(c, CC_ICON_SD, "Ordner öffnen", true, save_cb, NULL);
    keys(c, vin, "");
    lv_label_set_text_fmt(message, "%s | FIN für diese Sitzung bestätigen. Danach Aufnahme im Datenlogger starten.", g_cc.vehicle->title);
    lv_keyboard_set_mode(keyboard, LV_KEYBOARD_MODE_TEXT_UPPER);
}

#define ROOT TOCA_SD_MOUNT_POINT
static char cwd[192], names[8][256];
static int offset;

static void browse(lv_event_t *e)
{
    int action = (int)(intptr_t)lv_event_get_user_data(e);
    if (action == -1) {
        if (strcmp(cwd, ROOT)) *strrchr(cwd, '/') = 0;
        offset = 0;
    } else if (action < 0) {
        offset += action == -2 ? -8 : 8;
    } else {
        size_t used = strlen(cwd);
        const char *name = names[action];
        if (used + strlen(name) + 2 > sizeof(cwd)) {
            lv_label_set_text(message, "Pfad zu lang");
            return;
        }
        cwd[used] = '/';
        strcpy(cwd+used+1, name);
        offset = 0;
    }
    cc_ui_show(CC_PAGE_FILES);
}

void files_begin(lv_event_t *e)
{
    strcpy(cwd, ROOT);
    offset = 0;
    cc_ui_show(CC_PAGE_FILES);
}

void page_files(lv_obj_t *c)
{
    cc_button(c, NULL, "Hoch", false, browse, (void *)-1);
    message = cc_label(c, &cc_font_24, CC_COL_TEXT, cwd);
    lv_obj_set_width(message,lv_pct(100));
    lv_label_set_long_mode(message, LV_LABEL_LONG_MODE_WRAP);
    (void)message;
    if (offset > 0) cc_button(c, NULL, "Vorige", false, browse, (void *)-2);
    DIR *d = toca_bsp_sd_card() ? opendir(cwd) : NULL;
    if (!d) {
        lv_label_set_text(message, "Ordner nicht verfügbar. FAT32-Karte prüfen.");
        return;
    }
    lv_obj_t *list = lv_obj_create(c);
    lv_obj_set_size(list,lv_pct(100),LV_SIZE_CONTENT);
    (void)list;
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    struct dirent *entry;
    int seen = 0, n = 0;
    while ((entry = readdir(d))) {
        if (entry->d_name[0] == '.' || seen++ < offset) continue;
        if (n == 8) {
            cc_button(c, NULL, "Weiter", false, browse, (void *)-3);
            break;
        }
        strlcpy(names[n], entry->d_name, sizeof(names[n]));
        char path[460], size[32];
        snprintf(path, sizeof(path), "%s/%s", cwd, names[n]);
        struct stat st;
        if (stat(path, &st)) continue;
        if (S_ISDIR(st.st_mode)) {
            lv_obj_t *b = cc_button(list, CC_ICON_RIGHT, names[n], false, browse, (void *)(intptr_t)n);
            lv_obj_set_width(b, lv_pct(100));
            lv_obj_set_width(lv_obj_get_child(b, 0), lv_pct(100));
            lv_label_set_long_mode(lv_obj_get_child(b, 0), LV_LABEL_LONG_MODE_WRAP);
        } else {
            cc_format_bytes(size, sizeof(size), st.st_size);
            lv_obj_t *l = cc_label(list, &cc_body, CC_COL_TEXT, "");
            lv_obj_set_width(l, lv_pct(100));
            lv_label_set_text_fmt(l, "%s    %s", size, names[n]);
        }
        n++;
    }
    closedir(d);
    if (!n) cc_label(list, &cc_body, CC_COL_TEXT2, "Keine sichtbaren Dateien.");
}
#endif
