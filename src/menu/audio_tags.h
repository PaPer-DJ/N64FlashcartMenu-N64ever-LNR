#ifndef LNR_AUDIO_TAGS_H
#define LNR_AUDIO_TAGS_H
#include <stdio.h>
#include <string.h>
#include "utils/utf_converter.h"
/* Based on the text decoding and frame IDs in n64brew V0.3.10.
   Bound I/O and skip artwork without allocating the tag. */
#define ID3_FIELD_MAX 80
typedef struct { char title[ID3_FIELD_MAX],artist[ID3_FIELD_MAX],album[ID3_FIELD_MAX]; } id3_metadata_t;
static void trim_copy(char *dst, const uint8_t *src, size_t len, size_t dst_size) {
    if (dst_size == 0) return;
    while (len > 0 && (*src == ' ' || *src == '\0')) { src++; len--; }
    if (len >= dst_size) len = dst_size - 1;
    memcpy(dst, src, len);
    dst[len] = '\0';
    for (int i = (int)len - 1; i >= 0 && (dst[i] == ' ' || dst[i] == '\0'); i--) {
        dst[i] = '\0';
    }
}


static size_t read_syncsafe(const uint8_t *b) {
    return ((size_t)(b[0] & 0x7F) << 21) |
           ((size_t)(b[1] & 0x7F) << 14) |
           ((size_t)(b[2] & 0x7F) << 7)  |
            (size_t)(b[3] & 0x7F);
}

/** Read a plain big-endian 32-bit integer. */
static size_t read_be32(const uint8_t *b) {
    return ((size_t)b[0] << 24) | ((size_t)b[1] << 16) |
           ((size_t)b[2] << 8)  |  (size_t)b[3];
}

/** Read a plain big-endian 24-bit integer (ID3v2.2 frame size). */
static size_t read_be24(const uint8_t *b) {
    return ((size_t)b[0] << 16) | ((size_t)b[1] << 8) | (size_t)b[2];
}

/**
 * @brief Decode a text frame payload into a destination string.
 *
 * Handles all four ID3v2 text encodings:
 *   0x00 = ISO-8859-1, 0x01 = UTF-16 with BOM,
 *   0x02 = UTF-16BE, 0x03 = UTF-8.
 */
static void decode_text_frame(const uint8_t *data, size_t data_len,
                              char *dst, size_t dst_size) {
    if (data_len < 1) return;

    uint8_t encoding = data[0];
    const uint8_t *text = data + 1;
    size_t text_len = data_len - 1;

    if (encoding == 0x01 || encoding == 0x02) {
        utf16_to_utf8(text, text_len, dst, dst_size, encoding == 0x02);
    } else if (encoding == 0x00) {
        latin1_to_utf8(text, text_len, dst, dst_size);
    } else {
        /* UTF-8 (0x03), usable as-is */
        trim_copy(dst, text, text_len, dst_size);
    }
}

/**
 * @brief Match a frame ID to a metadata field, handling both
 *        ID3v2.2 (3-char) and ID3v2.3/v2.4 (4-char) frame IDs.
 *
 * @return Pointer to the target field in meta, or NULL if not a field we care about.
 */
static char *match_frame_id(const uint8_t *id, int id_len, id3_metadata_t *meta) {
    if (id_len == 4) {
        if (memcmp(id, "TIT2", 4) == 0) return meta->title;
        if (memcmp(id, "TPE1", 4) == 0) return meta->artist;
        if (memcmp(id, "TALB", 4) == 0) return meta->album;
    } else if (id_len == 3) {
        if (memcmp(id, "TT2", 3) == 0) return meta->title;
        if (memcmp(id, "TP1", 3) == 0) return meta->artist;
        if (memcmp(id, "TAL", 3) == 0) return meta->album;
    }
    return NULL;
}
static void audio_tags(FILE *f,id3_metadata_t *tags) {
    unsigned char h[10],data[160];
    memset(tags,0,sizeof(*tags));
    if(!f || fseek(f,0,SEEK_END)) return;
    long size=ftell(f);
    if(size<10 || fseek(f,0,SEEK_SET) || fread(h,1,10,f)!=10) return;
    if(!memcmp(h,"ID3",3) && h[3]>=2 && h[3]<=4 && !(h[5]&0xc0)) {
        int ver=h[3],head=ver==2?6:10;
        size_t end=10+read_syncsafe(h+6),pos=10;
        for(int i=0;i<48 && pos+head<=end && end<=(size_t)size;i++) {
            if(fseek(f,pos,SEEK_SET) || fread(h,1,head,f)!=(size_t)head || !h[0]) break;
            pos+=head;
            size_t n=ver==2?read_be24(h+3):ver==3?read_be32(h+4):read_syncsafe(h+4);
            if(!n || n>end-pos) break;
            char *field=match_frame_id(h,ver==2?3:4,tags);
            if(field && (ver==2 || !h[9])) {
                size_t len=n<sizeof(data)?n:sizeof(data);
                if(fread(data,1,len,f)!=len) break;
                decode_text_frame(data,len,field,ID3_FIELD_MAX);
            }
            pos+=n;
            if(*tags->title && *tags->artist && *tags->album) break;
        }
    }
    if(size>=128 && !(*tags->title && *tags->artist && *tags->album) &&
       !fseek(f,size-128,SEEK_SET) && fread(data,1,128,f)==128 && !memcmp(data,"TAG",3)) {
        char *fields[]={tags->title,tags->artist,tags->album};
        for(int i=0;i<3;i++) if(!*fields[i]) {
            const uint8_t *s=data+3+i*30;
            size_t n=30;
            while(n && (s[n-1]==' ' || !s[n-1])) --n;
            latin1_to_utf8(s,n,fields[i],ID3_FIELD_MAX);
        }
    }
}
#endif
