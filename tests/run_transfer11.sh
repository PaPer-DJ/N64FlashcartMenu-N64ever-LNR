#!/usr/bin/env bash
# Run the two regular RSP transfers on synthetic memory. Replace the bus addresses
# only. This exercises the 4096-byte copy loops and the normal error exits.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cat > "$tmp/x.c" <<'C'
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
typedef volatile uint32_t vu32;
#define SC64SS_CARD_DIRECT 0
#define CD_UNUSED
static uint32_t scratch[2048],cartdata[2048],count,fail;
static int pi_dma(uintptr_t target,unsigned off,unsigned bytes,int write);
#define dcache_writeback_all() ((void)0)
C
tr -d '\r' < src/boot/hook/hook.c | sed -n '/^#define IG_TRANSFER_BYTES /,/^#define rsp_stub_dmem_save /p; /^static uint32_t CD_UNUSED rsp_mem_save(/,/^}/p; /^static uint32_t CD_UNUSED rsp_mem_load(/,/^}/p' |
  sed -e 's/0xA4000000u/(uintptr_t)scratch/g' \
      -e 's/(uint32_t)(uintptr_t)bounce/(uintptr_t)bounce/g' \
      -e 's/0xA0000000u | ((uintptr_t)bounce \& 0x1FFFFFFFu)/(uintptr_t)bounce/' >>"$tmp/x.c"
cat >> "$tmp/x.c" <<'C'
static int pi_dma(uintptr_t target,unsigned off,unsigned bytes,int write) {
    assert(off==(count%2)*4096 && target==(uintptr_t)bounce && bytes==4096);
    if(++count==fail)return 0;
    if(write)memcpy(cartdata+off/4,bounce,bytes);
    else memcpy(bounce,cartdata+off/4,bytes);
    return 1;
}
int main(void){
    uint32_t original[2048];
    assert(rsp_stub_dmem_save+32==st_spmem+sizeof(st_spmem)/4);
    for(unsigned i=0;i<2048;i++)original[i]=i*1234657u+0x100u;
    memset(st_spmem,0x33,sizeof(st_spmem));
    for(fail=0;fail<=4;fail++){
        memcpy(scratch,original,sizeof(scratch));
        count=0;
        if(!rsp_mem_save(0)){assert(count==fail);continue;}
        assert(!memcmp(cartdata,original,sizeof(original)));
        memset(bounce,0,sizeof(bounce));memset(scratch,0,sizeof(scratch));
        if(!rsp_mem_load(0)){assert(count==fail);continue;}
        assert(count==4 && !fail && !memcmp(scratch,original,sizeof(original)));
    }
    for(unsigned i=0;i<sizeof(st_spmem)/4;i++)assert(st_spmem[i]==0x33333333);
    puts("RSP transfer: 8192 bytes identical, 4 DMA faults detected, staging intact.");
}
C
cc -std=gnu11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie "$tmp/x.c" -o "$tmp/x"
"$tmp/x"
