#ifndef LNR_MARKET_H
#define LNR_MARKET_H
/* Cartridge destination, independent of artwork and forced TV output. */
static inline const char *market_code(char c) {
    switch (c) {
        case 'E': return "USA";
        case 'J': return "JAP";
        case 'P': case 'X': case 'Y': case 'D': case 'F': case 'I':
        case 'S': case 'W': case 'H': return "EUR";
        case 'U': return "AUS";
        case 'K': return "KOR";
        case 'N': return "CAN";
        case 'B': return "BRA";
        case 'C': return "CHN";
        case 'G': case 'L': return "GW64";
        case 'A': return "ALL";
        default: return "";
    }
}
#endif
