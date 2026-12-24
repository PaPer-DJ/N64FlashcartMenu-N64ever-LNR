#!/usr/bin/env bash
set -euo pipefail
export ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
tr -d '\r' < src/boot/hook/hook.c |sed -n '/^static inline void digital_apply(/,/^}/p' >"$tmp/digital.inc"
cat > "$tmp/test.c" <<'CODE'
#include <assert.h>
#include <stdint.h>
#include "digital.inc"
int main(void){
   for(unsigned b=0;b<=65535;b++){
       uint8_t pad[]={9,b>>8,b,23,(uint8_t)-29,95};
       digital_apply(pad+1);
       int d=(b>>8)&15,x=(d&1?1:0)-(d&2?1:0),y=(d&8?1:0)-(d&4?1:0);
       int n=x && y ? 56 : 80;
       assert(pad[0]==9 && pad[1]==((b>>8)&0xf0) && pad[2]==(uint8_t)b);
       assert((int8_t)pad[3]==(d?x*n:23) && (int8_t)pad[4]==(d?y*n:-29) && pad[5]==95);
   }
}
CODE
cc -std=gnu11 -Wall -Wextra -Werror -I "$tmp" -O1 -g -fsanitize=address,undefined -no-pie "$tmp/test.c" -o "$tmp/digital"
"$tmp/digital"
echo 'Resident input conversion: 65536 combinations OK.'
