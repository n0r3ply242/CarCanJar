/*
 * ToCa microSD über SPI2, CS über CH422G EXIO4.
 * Ablauf aus Waveshare examples/ESP-IDF/03_SD_Test/main/sd_card.c, angepasst:
 *  - format_if_mount_failed ist IMMER false (Projektregel: keine automatische Formatierung)
 *  - CS über Schattenregister statt Überschreiben des gesamten CH422G-Registers
 */
#include "toca_bsp.h"
#include "driver/sdspi_host.h"
#include "driver/spi_common.h"
#include "esp_vfs_fat.h"
#include "esp_log.h"

static const char *TAG = "toca_sd";
static sdmmc_card_t *s_card;
static bool s_bus_ok;
static sdmmc_host_t s_host = SDSPI_HOST_DEFAULT();

esp_err_t toca_bsp_sd_mount(sdmmc_card_t **out_card)
{
    if (s_card) {
        if (out_card) {
            *out_card = s_card;
        }
        return ESP_OK;
    }
    esp_err_t err = toca_bsp_i2c_init();
    if (err != ESP_OK) {
        return err;
    }
    /* Einziges Gerät am SPI-Bus: CS dauerhaft aktiv (low), wie im Waveshare-Beispiel */
    toca_exio_write(TOCA_EXIO_SD_CS, false);

    if (!s_bus_ok) {
        spi_bus_config_t bus = {
            .mosi_io_num = TOCA_SD_MOSI,
            .miso_io_num = TOCA_SD_MISO,
            .sclk_io_num = TOCA_SD_SCK,
            .quadwp_io_num = -1,
            .quadhd_io_num = -1,
            .max_transfer_sz = 4096,
        };
        err = spi_bus_initialize(s_host.slot, &bus, SDSPI_DEFAULT_DMA);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "SPI-Bus: %s", esp_err_to_name(err));
            return err;
        }
        s_bus_ok = true;
    }
    sdspi_device_config_t slot = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot.gpio_cs = GPIO_NUM_NC;
    slot.host_id = s_host.slot;
    esp_vfs_fat_sdmmc_mount_config_t mcfg = {
        .format_if_mount_failed = false,
        .max_files = 6,
        .allocation_unit_size = 16 * 1024,
    };
    err = esp_vfs_fat_sdspi_mount(TOCA_SD_MOUNT_POINT, &s_host, &slot, &mcfg, &s_card);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "SD nicht gemountet (%s) – Karte fehlt oder nicht FAT. Es wird NICHT formatiert.",
                 esp_err_to_name(err));
        s_card = NULL;
        return err;
    }
    ESP_LOGI(TAG, "SD gemountet: %s", s_card->cid.name);
    if (out_card) {
        *out_card = s_card;
    }
    return ESP_OK;
}

esp_err_t toca_bsp_sd_unmount(void)
{
    if (!s_card) {
        return ESP_OK;
    }
    esp_err_t err = esp_vfs_fat_sdcard_unmount(TOCA_SD_MOUNT_POINT, s_card);
    s_card = NULL;
    toca_exio_write(TOCA_EXIO_SD_CS, true);
    return err;
}

sdmmc_card_t *toca_bsp_sd_card(void)
{
    return s_card;
}
