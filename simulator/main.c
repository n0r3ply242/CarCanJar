/*
 * CarCanJar PC-Simulator.
 *  ohne Argumente:          SDL2-Fenster 480x800, Maus = Touch
 *  --screenshots <ordner>:  headless, rendert alle Seiten als PPM (für Doku/Review)
 * Alle CAN-Daten sind SIMULATIONSDATEN.
 */
#include "lvgl.h"
#include "cc_ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

void cc_sim_step(uint64_t now_us);
void cc_sim_settings_preset(int vehicle);
void cc_sim_set_event(bool on);
bool cc_hal_can_start(uint32_t bitrate);
bool cc_hal_log_start(void);

#define W 480
#define H 800

static uint32_t s_fb[W * H];
static uint64_t s_sim_us;

static void flush_cb(lv_display_t *d, const lv_area_t *a, uint8_t *px)
{
    int32_t w = lv_area_get_width(a);
    for (int32_t y = a->y1; y <= a->y2; y++) {
        memcpy(&s_fb[y * W + a->x1], px + (size_t)(y - a->y1) * w * 4, (size_t)w * 4);
    }
    lv_display_flush_ready(d);
}

static void save_ppm(const char *dir, const char *name)
{
    char p[512];
    snprintf(p, sizeof(p), "%s/%s.ppm", dir, name);
    FILE *f = fopen(p, "wb");
    if (!f) { perror(p); return; }
    fprintf(f, "P6\n%d %d\n255\n", W, H);
    for (int i = 0; i < W * H; i++) {
        uint32_t c = s_fb[i];
        unsigned char rgb[3] = { (unsigned char)(c >> 16), (unsigned char)(c >> 8), (unsigned char)c };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    printf("Screenshot: %s\n", p);
}

static void run_ms(uint32_t ms)
{
    for (uint32_t t = 0; t < ms; t += 5) {
        s_sim_us += 5000;
        cc_sim_step(s_sim_us);
        lv_tick_inc(5);
        lv_timer_handler();
    }
    lv_obj_invalidate(lv_screen_active());
    lv_refr_now(NULL);
}

static int screenshots(const char *dir)
{
    static uint32_t buf[W * H];
    lv_display_t *d = lv_display_create(W, H);
    lv_display_set_color_format(d, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_buffers(d, buf, NULL, sizeof(buf), LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(d, flush_cb);

    cc_ui_init();                     /* erster Start: Fahrzeugauswahl */
    run_ms(200);
    save_ppm(dir, "01_fahrzeugauswahl");

    cc_ui_select_vehicle(0);          /* W639 wählen (wie Tipp auf die Karte) */
    run_ms(200);
    save_ppm(dir, "02_hauptmenue");

    cc_hal_log_start();
    cc_ui_show(CC_PAGE_SNIFFER);
    run_ms(3500);
    save_ppm(dir, "03_can_sniffer");

    /* Signal-Labor-Durchlauf mit simuliertem Ereignis (Bedienung per Klick-Event) */
    cc_ui_show(CC_PAGE_LAB);
    lv_obj_t *content = lv_obj_get_child(lv_screen_active(), 1);
    lv_obj_t *lab_btn = lv_obj_get_child(lv_obj_get_child(content, 1), 1);
    run_ms(200);
    lv_obj_send_event(lab_btn, LV_EVENT_CLICKED, NULL);   /* Referenz starten */
    run_ms(3000);
    lv_obj_send_event(lab_btn, LV_EVENT_CLICKED, NULL);   /* Referenz beenden */
    run_ms(100);
    lv_obj_send_event(lab_btn, LV_EVENT_CLICKED, NULL);   /* Ereignis starten */
    cc_sim_set_event(true);
    run_ms(1500);
    lv_obj_send_event(lab_btn, LV_EVENT_CLICKED, NULL);   /* Ereignis beenden -> Analyse */
    cc_sim_set_event(false);
    run_ms(200);
    save_ppm(dir, "04_signal_labor");

    cc_ui_show(CC_PAGE_LOGGER);
    run_ms(300);
    save_ppm(dir, "05_datenlogger");

    static const struct { cc_page_t p; const char *n; } pages[] = {
        { CC_PAGE_SETTINGS, "06_einstellungen" }, { CC_PAGE_DASHBOARD, "07_dashboard" },
        { CC_PAGE_DTC, "08_fehlersuche" }, { CC_PAGE_ECU, "09_steuergeraete" },
        { CC_PAGE_CONTROL, "10_steuerung" }, { CC_PAGE_AI, "11_ki_diagnose" }, { CC_PAGE_SERVICE, "12_service" },
    };
    for (size_t i = 0; i < sizeof(pages) / sizeof(pages[0]); i++) {
        cc_ui_show(pages[i].p);
        run_ms(200);
        save_ppm(dir, pages[i].n);
        if(pages[i].p==CC_PAGE_DTC){
            extern void sim_scan_mode(unsigned);
            for(unsigned k=1;k<=2;k++){
                sim_scan_mode(k);cc_ui_show(CC_PAGE_DTC);run_ms(200);
                save_ppm(dir,k==1?"13_bitrate":"14_silent");
            }
            sim_scan_mode(0);
        }
    }
    return 0;
}

int main(int argc, char **argv)
{
    lv_init();
    if (argc > 2 && strcmp(argv[1], "--screenshots") == 0) {
        return screenshots(argv[2]);
    }
#if LV_USE_SDL
    lv_display_t *d = lv_sdl_window_create(W, H);
    lv_sdl_window_set_title(d, "CarCanJar Simulator – SIMULATIONSDATEN");
    lv_sdl_mouse_create();
    cc_ui_init();
    for (;;) {
        uint32_t idle = lv_timer_handler();
        if (idle > 20) idle = 20;
        struct timespec ts = { 0, (long)idle * 1000000L };
        nanosleep(&ts, NULL);
        s_sim_us += (uint64_t)idle * 1000;
        cc_sim_step(s_sim_us);
    }
#else
    fprintf(stderr, "SDL2 nicht gefunden – nur --screenshots <ordner> verfügbar\n");
    return 1;
#endif
}
