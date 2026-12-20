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
    lv_keyboard_set_textarea(keyboard, lv_event_get_target(e));
}

static lv_obj_t *input(lv_obj_t *c, int x, int w, const char *hint, int limit)
{
    lv_obj_t *t = lv_textarea_create(c);
    lv_textarea_set_one_line(t, true);
    lv_textarea_set_max_length(t, limit);
    lv_textarea_set_placeholder_text(t, hint);
    lv_obj_set_size(t, w, 56);
    lv_obj_set_pos(t, x, 12);
    lv_obj_add_event_cb(t, focus, LV_EVENT_CLICKED, NULL);
    return t;
}

static void keys(lv_obj_t *c, lv_obj_t *t, const char *help)
{
    message = cc_label(c, &cc_font_14, CC_COL_TEXT2, help);
    lv_obj_set_width(message, 766);
    lv_obj_set_pos(message, 16, 82);
    keyboard = lv_keyboard_create(c);
    lv_obj_set_size(keyboard, 800, 276);
    lv_obj_align(keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_keyboard_set_textarea(keyboard, t);
    lv_obj_set_style_text_font(keyboard, &lv_font_montserrat_14, LV_PART_ITEMS);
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

void page_wifi(lv_obj_t *c)
{
    ssid = input(c, 12, 240, "Netzname (SSID)", 32);
    password = input(c, 260, 240, "Passwort", 63);
    lv_textarea_set_password_mode(password, true);
    lv_obj_set_pos(cc_button(c, NULL, "Verbinden", true, connect_cb, NULL), 512, 12);
    lv_obj_set_pos(cc_button(c, NULL, "Aus", false, connect_cb, (void *)1), 686, 12);
    keys(c, ssid, "WPA2 | Nur bis Neustart. Internettest alle 60 s über Google (HTTP 204). Keine Fahrzeugdaten.");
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
    vin = input(c, 12, 480, "FIN / VIN (17 Zeichen)", 17);
    const char *old = strchr(cc_folder_name(), '_');
    if (old) lv_textarea_set_text(vin, old+1);
    lv_obj_set_pos(cc_button(c, CC_ICON_SD, "Ordner öffnen", true, save_cb, NULL), 510, 12);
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
    lv_obj_set_pos(cc_button(c, NULL, "Hoch", false, browse, (void *)-1), 12, 6);
    message = cc_label(c, &cc_font_14, CC_COL_TEXT, cwd);
    lv_obj_set_width(message, 408);
    lv_label_set_long_mode(message, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_pos(message, 136, 24);
    if (offset > 0) lv_obj_set_pos(cc_button(c, NULL, "Vorige", false, browse, (void *)-2), 550, 6);
    DIR *d = toca_bsp_sd_card() ? opendir(cwd) : NULL;
    if (!d) {
        lv_label_set_text(message, "Ordner nicht verfügbar. FAT32-Karte prüfen.");
        return;
    }
    lv_obj_t *list = lv_obj_create(c);
    lv_obj_set_size(list, 776, 338);
    lv_obj_set_pos(list, 12, 70);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    struct dirent *entry;
    int seen = 0, n = 0;
    while ((entry = readdir(d))) {
        if (entry->d_name[0] == '.' || seen++ < offset) continue;
        if (n == 8) {
            lv_obj_set_pos(cc_button(c, NULL, "Weiter", false, browse, (void *)-3), 676, 6);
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
            lv_label_set_long_mode(lv_obj_get_child(b, 0), LV_LABEL_LONG_MODE_DOTS);
        } else {
            cc_format_bytes(size, sizeof(size), st.st_size);
            lv_obj_t *l = cc_label(list, &cc_font_18, CC_COL_TEXT, "");
            lv_obj_set_width(l, lv_pct(100));
            lv_label_set_text_fmt(l, "%s    %s", size, names[n]);
        }
        n++;
    }
    closedir(d);
    if (!n) cc_label(list, &cc_font_18, CC_COL_TEXT2, "Keine sichtbaren Dateien.");
}
#endif
