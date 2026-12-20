#include "diagnosis.h"
static int cmd_reports(int argc,char **argv)
{
    if (diag_busy()) { puts("@BUSY"); return 1; }
    cc_console_set_stream(false);
    unsigned ids[8];
    unsigned n=diag_ids(ids);
    if (argc==1) {
        printf("\n@LIST");
        for (unsigned i=0;i<n;i++) printf(" %u",ids[i]);
        puts(" END");
        return 0;
    }
    unsigned id=strtoul(argv[1],NULL,10);
    size_t len;
    uint32_t crc;
    char *data=diag_load(id,&len,&crc);
    if (!data) { puts("@ERROR"); return 1; }
    if (argc==2) {
        for (size_t i=0;i<len;i++) if (data[i]!='\r') putchar(data[i]);
    } else {
        /* Hex transport tolerates serial CRLF conversion and terminal echo. */
        static const char hex[]="0123456789abcdef";
        printf("\n@REPORT %u %u %08lx\n",id,(unsigned)len,(unsigned long)crc);
        for (size_t off=0;off<len;off+=64) {
            char line[129];
            size_t k=0;
            while (k<64 && off+k<len) {
                unsigned char b=data[off+k];
                line[2*k]=hex[b>>4];
                line[2*k+1]=hex[b&15];
                k++;
            }
            line[k*2]=0;
            printf("@D %s\n",line);
        }
        puts("@DONE");
    }
    free(data);
    return 0;
}
