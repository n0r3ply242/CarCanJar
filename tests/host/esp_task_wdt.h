#pragma once
static unsigned feeds;
#define esp_task_wdt_add(task) 0
#define esp_task_wdt_reset() (++feeds)
#define esp_task_wdt_delete(task) ((void)0)
