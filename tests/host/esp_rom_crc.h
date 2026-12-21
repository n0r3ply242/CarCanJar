static uint32_t esp_rom_crc32_le(uint32_t c,const uint8_t *d,size_t n){
    c=~c;
    while(n--){
        c^=*d++;
        for(int i=0;i<8;i++)c=(c>>1)^((c&1)?0xedb88320u:0);
    }
    return ~c;
}
