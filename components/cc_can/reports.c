#include "diagnosis.h"
#include "esp_partition.h"
#include "esp_heap_caps.h"
#include "esp_rom_crc.h"
#include <stdlib.h>
#include <string.h>

#define SLOT 0x100000u
#define BANK (SLOT/2)
#define OLD_MAGIC 0x334A4343u
#define MAGIC 0x314D4343u
typedef struct { uint32_t magic,id,bytes,crc,generation; } header;
static char *last;
static unsigned saved;
static const char *failure="Noch kein Scan.";
static const esp_partition_t *partition(void)
{
    const esp_partition_t *p=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,0x40,"reports");
    return p && p->size==8*SLOT ? p : NULL;
}
static char *buffer(size_t n) { return heap_caps_malloc(n,MALLOC_CAP_8BIT|MALLOC_CAP_SPIRAM); }
static bool read_header(const esp_partition_t *p,unsigned slot,unsigned bank,header *h)
{
    if (!p || esp_partition_read(p,slot*SLOT+bank*BANK,h,sizeof(*h))!=ESP_OK ||
        !h->id || (h->id-1)%8!=slot || !h->bytes) return false;
    if (h->magic==OLD_MAGIC && !bank && h->bytes<SLOT-16) { h->generation=0; return true; }
    return h->magic==MAGIC && h->generation && h->bytes<BANK-sizeof(*h);
}
static unsigned latest(const esp_partition_t *p,unsigned slot,header *h)
{
    header a,b;
    bool ok0=read_header(p,slot,0,&a),ok1=read_header(p,slot,1,&b);
    if (ok1 && (!ok0 || (a.magic!=OLD_MAGIC && b.generation>a.generation))) {
        *h=b; return 1;
    }
    if (ok0) { *h=a; return 0; }
    memset(h,0,sizeof(*h)); return 0;
}
unsigned diag_ids(unsigned ids[8])
{
    unsigned n=0;
    const esp_partition_t *p=partition();
    for (unsigned i=0;i<8;i++) {
        header h; latest(p,i,&h);
        if (!h.id) continue;
        unsigned k=n++; while(k && ids[k-1]<h.id) { ids[k]=ids[k-1]; k--; }
        ids[k]=h.id;
    }
    return n;
}
unsigned diag_reserve(void)
{
    const esp_partition_t *p=partition();
    unsigned ids[8], n=diag_ids(ids);
    if (!p || n==8) return 0;
    unsigned id=n?ids[0]+1:1;
    for (unsigned i=0;i<8 && id;i++,id++) {
        header h; latest(p,(id-1)%8,&h);
        if (!h.id) return id;
    }
    return 0;
}
char *diag_load(unsigned id,size_t *len,uint32_t *crc)
{
    if (!id) return NULL;
    const esp_partition_t *p=partition();
    unsigned slot=(id-1)%8;
    header h; unsigned b=latest(p,slot,&h);
    if (h.id!=id) return NULL;
    for (unsigned attempt=0;attempt<2;attempt++,b=1-b) {
        if (attempt && (!read_header(p,slot,b,&h) || h.id!=id || h.magic!=MAGIC)) break;
        char *data=buffer(h.bytes+1);
        if (!data) return NULL;
        size_t off=slot*SLOT+b*BANK+(h.magic==OLD_MAGIC?16:sizeof(h));
        if (esp_partition_read(p,off,data,h.bytes)==ESP_OK &&
            esp_rom_crc32_le(0,(const uint8_t *)data,h.bytes)==h.crc) {
            data[h.bytes]=0; *len=h.bytes; *crc=h.crc; return data;
        }
        free(data);
    }
    return NULL;
}
/* Alternate banks. Write the header last so the prior checkpoint survives a
 * reset during erase/write. Never overwrite another report, including v0.4 TXT. */
bool diag_store(const mb_scan *scan)
{
    saved=0;
    if (!last) last=buffer(MB_REPORT_CAP);
    failure="Bericht konnte nicht gespeichert werden.";
    if (!last) return false;
    size_t len=mb_json(scan,last,MB_REPORT_CAP);
    if (!len) { last[0]=0; return false; }
    const esp_partition_t *p=partition();
    if (!p || !scan->id || len>=BANK-sizeof(header)) return false;
    unsigned slot=(scan->id-1)%8;
    header old; unsigned b=latest(p,slot,&old);
    if (old.id && (old.id!=scan->id || old.magic!=MAGIC)) return false;
    unsigned target=old.id?1-b:0;
    header h={MAGIC,scan->id,(uint32_t)len,esp_rom_crc32_le(0,(const uint8_t *)last,len),old.generation+1};
    size_t off=slot*SLOT+target*BANK, erase=(sizeof(h)+len+4095u)&~4095u;
    if (esp_partition_erase_range(p,off,erase)!=ESP_OK ||
        esp_partition_write(p,off+sizeof(h),last,len)!=ESP_OK ||
        esp_partition_write(p,off,&h,sizeof(h))!=ESP_OK) return false;
    uint32_t crc; size_t actual;
    char *check=diag_load(h.id,&actual,&crc);
    if (check && actual==len && !memcmp(check,last,len)) saved=h.id;
    free(check);
    return saved!=0;
}
bool diag_delete(unsigned id)
{
    if (!id || diag_busy()) return false;
    const esp_partition_t *p=partition();
    unsigned slot=(id-1)%8;
    header h; latest(p,slot,&h);
    if (h.id!=id) return false;
    bool ok=esp_partition_erase_range(p,slot*SLOT,SLOT)==ESP_OK;
    if (ok && saved==id) { saved=0; free(last); last=NULL; }
    return ok;
}
const char *diag_result(void) { return last && *last ? last : failure; }
unsigned diag_saved(void) { return saved; }
