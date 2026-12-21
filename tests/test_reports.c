#include <assert.h>
#include "../components/cc_can/reports.c"
bool diag_busy(void){return false;}
int main(void){
    static mb_scan s;
    memset(flash,255,sizeof flash);
    const char legacy[]="Legacy report";
    uint32_t h[]={OLD_MAGIC,1,sizeof legacy,esp_rom_crc32_le(0,(const uint8_t *)legacy,sizeof legacy)};
    memcpy(flash,h,sizeof h);memcpy(flash+16,legacy,sizeof legacy);
    size_t n;uint32_t crc;
    char *data=diag_load(1,&n,&crc);assert(data&&!strcmp(data,legacy));free(data);
    s.id=diag_reserve();assert(s.id==2&&diag_store(&s));
    s.complete=true;interrupt_write=true;assert(!diag_store(&s));interrupt_write=false;
    data=diag_load(2,&n,&crc);assert(data&&strstr(data,"in_progress"));free(data);
    assert(diag_store(&s));
    data=diag_load(2,&n,&crc);assert(data&&strstr(data,"complete"));free(data);
    flash[SLOT+BANK+sizeof(header)]^=1;
    data=diag_load(2,&n,&crc);assert(data&&strstr(data,"in_progress"));free(data);
    for(unsigned i=3;i<=8;i++){s.id=diag_reserve();assert(s.id==i&&diag_store(&s));}
    assert(!diag_reserve());
    data=diag_load(1,&n,&crc);assert(data&&!strcmp(data,legacy));free(data);
}
