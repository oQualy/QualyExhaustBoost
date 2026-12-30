#pragma once
#include <cstdint>
#include <cstddef>
// Conservative x64 instruction length: only position-independent integer prologue
// instructions. Unknown opcodes, RIP-relative operands and control flow are refused.
inline size_t safe_len(const uint8_t* p,size_t n) {
    size_t i=0; if(!n)return 0; uint8_t rex=0;
    if((p[i]&0xf0)==0x40){rex=p[i++];if(i==n)return 0;}
    uint8_t op=p[i++]; if(op>=0x50&&op<=0x57)return i;
    if(op==0x90&&!rex)return i;
    if(op!=0x89&&op!=0x8b&&op!=0x8d&&op!=0x83&&op!=0x81&&op!=0x85&&op!=0x31&&op!=0x33)return 0;
    if(i>=n)return 0;uint8_t m=p[i++],mode=m>>6,rm=m&7;
    if((op==0x83||op==0x81) && ((m>>3)&7)!=5 && ((m>>3)&7)!=7)return 0;
    if(mode!=3){
        if(rm==5&&mode==0)return 0;
        if(rm==4){if(i>=n)return 0;uint8_t sib=p[i++];if(mode==0&&(sib&7)==5)return 0;}
        if(mode==1)i++;if(mode==2)i+=4;
    }
    if(op==0x83)i++;if(op==0x81)i+=4;
    return i<=n?i:0;
}
