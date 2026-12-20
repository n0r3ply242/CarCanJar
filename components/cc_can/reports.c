#include "diagnosis.h"
#include "esp_partition.h"
#include "esp_heap_caps.h"
#include "esp_rom_crc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SLOT 0x100000u
#define MAGIC 0x334A4343u
typedef struct { uint32_t magic, id, bytes, crc; } header;
static char *last;
static unsigned saved;
static const char *failure;
static const esp_partition_t *partition(void)
{
    const esp_partition_t *p=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,0x40,"reports");
    return p && p->size==8*SLOT ? p : NULL;
}
static char *buffer(size_t n)
{
    return heap_caps_malloc(n,MALLOC_CAP_8BIT|MALLOC_CAP_SPIRAM);
}
static bool read_header(const esp_partition_t *p,unsigned i,header *h)
{
    return p && esp_partition_read(p,i*SLOT,h,sizeof(*h))==ESP_OK &&
           h->magic==MAGIC && h->id && (h->id-1)%8==i && h->bytes && h->bytes<SLOT-sizeof(*h);
}

unsigned diag_ids(unsigned ids[8])
{
    const esp_partition_t *p=partition();
    unsigned n=0;
    for (unsigned i=0;i<8;i++) {
        header h;
        if (!read_header(p,i,&h)) continue;
        unsigned k=n++;
        while (k && ids[k-1]<h.id) {
            ids[k]=ids[k-1];
            k--;
        }
        ids[k]=h.id;
    }
    return n;
}

char *diag_load(unsigned id,size_t *len,uint32_t *crc)
{
    const esp_partition_t *p=partition();
    header h;
    unsigned slot=(id-1)%8;
    if (!id || !read_header(p,slot,&h) || h.id!=id) return NULL;
    char *data=buffer(h.bytes+1);
    if (!data) return NULL;
    if (esp_partition_read(p,slot*SLOT+sizeof(h),data,h.bytes)!=ESP_OK ||
        esp_rom_crc32_le(0,(const uint8_t *)data,h.bytes)!=h.crc) {
        free(data);
        return NULL;
    }
    data[h.bytes]=0;
    *len=h.bytes;
    *crc=h.crc;
    return data;
}

void diag_store(const obd_scan *scan)
{
    saved=0;
    free(last);
    last=buffer(SLOT);
    failure="Speicher zu klein. Kein Bericht.";
    if (!last) return;
    unsigned ids[8];
    unsigned id=diag_ids(ids) ? ids[0]+1 : 1;
    int pre=snprintf(last,80,"W251 | Scan #%u\r\n",id);
    size_t body=obd_text(scan,last+pre,SLOT-sizeof(header)-pre);
    if (!body) {
        free(last);
        last=NULL;
        failure="Bericht zu groß. Nicht gespeichert.";
        return;
    }
    size_t len=pre+body;
    const esp_partition_t *p=partition();
    if (!p || !id) return;
    header h={MAGIC,id,len,esp_rom_crc32_le(0,(const uint8_t *)last,len)};
    size_t at=((id-1)%8)*SLOT;
    size_t erase=(sizeof(h)+len+4095u)&~4095u;
    /* Commit the index only after the complete body has been written. */
    if (esp_partition_erase_range(p,at,erase)!=ESP_OK ||
        esp_partition_write(p,at+sizeof(h),last,len)!=ESP_OK ||
        esp_partition_write(p,at,&h,sizeof(h))!=ESP_OK) return;
    uint32_t crc;
    size_t actual;
    char *check=diag_load(id,&actual,&crc);
    if (check && actual==len && !memcmp(check,last,len)) saved=id;
    free(check);
}
const char *diag_result(void) { return last ? last : failure; }
unsigned diag_saved(void) { return saved; }
