#include "cc_console.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include "esp_console.h"
#include "esp_log.h"
#include "esp_chip_info.h"
#include "esp_heap_caps.h"
#include "esp_idf_version.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "cc_can.h"
#include "cc_storage.h"
#include "cc_version.h"

static volatile bool s_stream;
static cc_can_reader_t s_reader;

void cc_console_set_stream(bool on)
{
    if (on && !s_stream) {
        cc_can_reader_attach(&s_reader);
    }
    s_stream = on;
}

static void stream_task(void *arg)
{
    (void)arg;
    cc_frame_t buf[32];
    for (;;) {
        if (!s_stream) {
            vTaskDelay(pdMS_TO_TICKS(200));
            continue;
        }
        uint32_t n = cc_can_reader_read(&s_reader, buf, 32);
        for (uint32_t i = 0; i < n; i++) {
            const cc_frame_t *f = &buf[i];
            printf("CAN %" PRIu64 " %s %0*" PRIX32 " [%u]", f->ts_us, (f->flags & CC_FRAME_FLAG_EXT) ? "X" : "S",
                   (f->flags & CC_FRAME_FLAG_EXT) ? 8 : 3, f->id, f->dlc);
            for (int k = 0; k < f->dlc; k++) {
                printf(" %02X", f->data[k]);
            }
            printf("\n");
        }
        vTaskDelay(pdMS_TO_TICKS(n ? 5 : 50));
    }
}

#include "reports.inc"
static int cmd_info(int argc, char **argv)
{
    (void)argc; (void)argv;
    esp_chip_info_t ci;
    esp_chip_info(&ci);
    printf("%s v%s  HW %s (%s)\n", CC_FW_NAME, CC_FW_VERSION, CC_HW_CODENAME, CC_HW_NAME);
    printf("ESP-IDF %s, Kerne %d, Rev %d\n", esp_get_idf_version(), ci.cores, ci.revision);
    printf("Heap frei %u, min %u, PSRAM frei %u\n", (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
           (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL),
           (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    return 0;
}

static int cmd_can(int argc, char **argv)
{
    (void)argc; (void)argv;
    cc_can_stats_t s;
    cc_can_get_stats(&s);
    printf("CAN %s, %" PRIu32 " bit/s\n", s.state_text, s.bitrate);
    printf("Frames %" PRIu64 " (Std %" PRIu64 ", Ext %" PRIu64 "), %" PRIu32 "/s, Last ~%.1f %%\n",
           s.rx_frames, s.rx_std, s.rx_ext, s.frames_per_s, (double)s.bus_load_pct);
    printf("IDs %" PRIu32 ", verloren HW %" PRIu32 ", Puffer %" PRIu32 ", Busfehler %" PRIu32 ", REC %" PRIu32 "\n",
           s.unique_ids, s.lost_hw, s.lost_queue, s.bus_errors, s.rx_error_counter);
    return 0;
}

static int cmd_can_start(int argc, char **argv)
{
    uint32_t br = argc > 1 ? (uint32_t)strtoul(argv[1], NULL, 10) : 500000;
    esp_err_t e = cc_can_start(br);
    printf("can_start %" PRIu32 ": %s\n", br, esp_err_to_name(e));
    return e == ESP_OK ? 0 : 1;
}

static int cmd_can_stop(int argc, char **argv)
{
    (void)argc; (void)argv;
    cc_can_stop();
    return 0;
}

static int cmd_can_table(int argc, char **argv)
{
    (void)argc; (void)argv;
    cc_sniff_entry_t *t = heap_caps_malloc(sizeof(cc_sniff_entry_t) * CC_SNIFFER_MAX_IDS, MALLOC_CAP_SPIRAM);
    if (!t) return 1;
    uint32_t n = cc_can_copy_table(t, CC_SNIFFER_MAX_IDS);
    for (uint32_t i = 0; i < n; i++) {
        printf("%0*" PRIX32 " %s dlc%u %5" PRIu32 " Hz  n=%-8" PRIu32 " ", (t[i].flags & CC_FRAME_FLAG_EXT) ? 8 : 3, t[i].id,
               (t[i].flags & CC_FRAME_FLAG_EXT) ? "X" : "S", t[i].dlc, t[i].rate_hz, t[i].count);
        for (int k = 0; k < t[i].dlc; k++) printf(" %02X", t[i].data[k]);
        printf("\n");
    }
    free(t);
    return 0;
}

static int cmd_stream(int argc, char **argv)
{
    bool on = argc > 1 && strcmp(argv[1], "on") == 0;
    cc_console_set_stream(on);
    printf("Stream %s\n", on ? "ein" : "aus");
    return 0;
}

static int cmd_sd(int argc, char **argv)
{
    (void)argc; (void)argv;
    cc_sd_info_t i;
    cc_storage_get_info(&i);
    printf("SD %s %s, gesamt %" PRIu64 ", frei %" PRIu64 "\n", i.mounted ? "eingebunden" : "nicht eingebunden",
           i.card_name, i.total_bytes, i.free_bytes);
    return 0;
}

static int cmd_log_start(int argc, char **argv) { (void)argc; (void)argv; return !diag_busy() && cc_logger_start() ? 0 : 1; }
static int cmd_log_stop(int argc, char **argv) { (void)argc; (void)argv; cc_logger_stop(); return 0; }
static int cmd_marker(int argc, char **argv) { return cc_logger_marker(argc > 1 ? argv[1] : "Marker") ? 0 : 1; }

static int cmd_ls(int argc, char **argv)
{
    (void)argc; (void)argv;
    static char names[64][32];
    static uint64_t sizes[64];
    int n = cc_logger_list(names, sizes, 64);
    for (int i = 0; i < n; i++) printf("%-28s %" PRIu64 "\n", names[i], sizes[i]);
    return 0;
}

esp_err_t cc_console_start(void)
{
    esp_console_repl_t *repl = NULL;
    esp_console_repl_config_t rc = ESP_CONSOLE_REPL_CONFIG_DEFAULT();
    rc.task_stack_size = 8192;
    rc.prompt = "carcanjar>";
    rc.max_cmdline_length = 128;
    esp_console_dev_usb_serial_jtag_config_t dc = ESP_CONSOLE_DEV_USB_SERIAL_JTAG_CONFIG_DEFAULT();
    esp_err_t err = esp_console_new_repl_usb_serial_jtag(&dc, &rc, &repl);
    if (err != ESP_OK) return err;
    esp_console_register_help_command();
    const esp_console_cmd_t cmds[] = {
        { .command = "reports", .help = "Interne TXT-Berichte: reports [Nummer]", .func = cmd_reports },
        { .command = "info", .help = "Firmware- und Systeminfo", .func = cmd_info },
        { .command = "can", .help = "CAN-Status und Statistik", .func = cmd_can },
        { .command = "can_start", .help = "CAN starten (Listen-only): can_start <bit/s>", .func = cmd_can_start },
        { .command = "can_stop", .help = "CAN stoppen", .func = cmd_can_stop },
        { .command = "can_table", .help = "Sniffer-Tabelle ausgeben", .func = cmd_can_table },
        { .command = "stream", .help = "Frames ausgeben: stream on|off", .func = cmd_stream },
        { .command = "sd", .help = "SD-Karten-Info", .func = cmd_sd },
        { .command = "log_start", .help = "Aufzeichnung auf SD starten", .func = cmd_log_start },
        { .command = "log_stop", .help = "Aufzeichnung beenden", .func = cmd_log_stop },
        { .command = "marker", .help = "Ereignismarker setzen: marker <text>", .func = cmd_marker },
        { .command = "ls", .help = "Aufzeichnungen auflisten", .func = cmd_ls },
    };
    for (size_t i = 0; i < sizeof(cmds) / sizeof(cmds[0]); i++) {
        esp_console_cmd_register(&cmds[i]);
    }
    xTaskCreatePinnedToCore(stream_task, "usb_stream", 4096, NULL, 3, NULL, 0);
    return esp_console_start_repl(repl);
}
