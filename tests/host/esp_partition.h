#pragma once
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
typedef struct { size_t size; } esp_partition_t;
enum {ESP_OK=0,ESP_PARTITION_TYPE_DATA=1};
static uint8_t flash[8*1024*1024];
static bool interrupt_write;
static const esp_partition_t *esp_partition_find_first(int t,int sub,const char *name){
    static const esp_partition_t part={sizeof flash};
    return t==1&&sub==0x40&&!strcmp(name,"reports")?&part:NULL;
}
static int esp_partition_read(const esp_partition_t *p,size_t off,void *dst,size_t n){
    if(off+n>p->size)return 1;
    memcpy(dst,flash+off,n);return 0;
}
static int esp_partition_write(const esp_partition_t *p,size_t off,const void *src,size_t n){
    if(off+n>p->size||interrupt_write)return 1;
    memcpy(flash+off,src,n);return 0;
}
static int esp_partition_erase_range(const esp_partition_t *p,size_t off,size_t n){
    if(off+n>p->size||off%4096||n%4096)return 1;
    memset(flash+off,255,n);return 0;
}
