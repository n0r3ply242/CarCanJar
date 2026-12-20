#include "cc_diag.h"
#include <stdio.h>
const char *diag_reason(uint8_t nrc)
{
    switch(nrc) {
    case 0x10: return "Allgemeine Ablehnung";
    case 0x11: return "Dienst nicht unterstützt";
    case 0x12: return "Unterfunktion nicht unterstützt";
    case 0x13: return "Nachrichtenformat oder Länge ungültig";
    case 0x21: return "Steuergerät beschäftigt";
    case 0x22: return "Bedingungen nicht erfüllt";
    case 0x24: return "Reihenfolge ungültig";
    case 0x31: return "Anfrage außerhalb des gültigen Bereichs";
    case 0x33: return "Zugriff verweigert";
    case 0x78: return "Antwort steht aus";
    default: return "Unbekannt";
    }
}
void diag_status_text(uint8_t flags,char *out,size_t cap)
{
    static const char *const descriptions[]={
        "Test fehlgeschlagen","In diesem Zyklus fehlgeschlagen","Ausstehend","Bestätigt",
        "Seit Löschen ungeprüft","Seit Löschen fehlgeschlagen","In diesem Zyklus ungeprüft","Warnanzeige angefordert"};
    size_t used=0;
    if (!cap) return;
    out[0]=0;
    for (unsigned i=0;i<8;i++) {
        if (!(flags&(1u<<i))) continue;
        int n=snprintf(out+used,cap-used,"%s%s",used?", ":"",descriptions[i]);
        if (n<0 || (size_t)n>=cap-used) break;
        used+=(size_t)n;
    }
}
