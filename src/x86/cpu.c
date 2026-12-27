#include "../debug/debug_print.h"
#include "../lib/string.h"

static inline void cpuid_raw(uint32_t leaf,
                             uint32_t *a, uint32_t *b,
                             uint32_t *c, uint32_t *d)
{
    asm volatile (
        "cpuid"
        : "=a"(*a), "=b"(*b), "=c"(*c), "=d"(*d)
        : "a"(leaf)
    );
}
/*
    mov    eax,DWORD PTR [ebp+0x8]
    cpuid
    mov    esi,eax
    mov    eax,DWORD PTR [ebp+0xc]
    mov    DWORD PTR [eax],esi
    mov    eax,DWORD PTR [ebp+0x10]
    mov    DWORD PTR [eax],ebx
    mov    eax,DWORD PTR [ebp+0x14]
    mov    DWORD PTR [eax],ecx
    mov    eax,DWORD PTR [ebp+0x18]
    mov    DWORD PTR [eax],edx
*/

/*
 * CPU名を取得する関数
 * char* buf(32ビット) は取得したCPU名を格納するバッファの先頭アドレス
 * 呼出側でchar xxxxx[48];のバッファを用意する必要がある
*/
void get_cpu_name(char* buf)
{
    uint32_t a, b, c, d;

    // 実行中のCPUIDが対応している最大leafを調べる
    cpuid_raw(0x80000000, &a, &b, &c, &d);
    if (a < 0x80000004){ // CPU名称に対応していない場合は抜ける
        strcpy(buf, "CPU unknown (<=486?)");
        return;
    }          

    cpuid_raw(0x80000002, &a,&b,&c,&d);
    ((uint32_t *)buf)[0] = a; // 32ビットずつ書き込む、キャストが無いと8bitより上が切り捨てられる
    ((uint32_t *)buf)[1] = b;
    ((uint32_t *)buf)[2] = c;
    ((uint32_t *)buf)[3] = d;

    cpuid_raw(0x80000003, &a,&b,&c,&d);
    ((uint32_t *)buf)[4] = a;
    ((uint32_t *)buf)[5] = b;
    ((uint32_t *)buf)[6] = c;
    ((uint32_t *)buf)[7] = d;

    cpuid_raw(0x80000004, &a,&b,&c,&d);
    ((uint32_t *)buf)[8] = a;
    ((uint32_t *)buf)[9] = b;
    ((uint32_t *)buf)[10]= c;
    ((uint32_t *)buf)[11]= d;

    buf[47] = '\0';
    return;    
}

void cpu_cache_disable(void)
{
    asm volatile (
        "wbinvd\n"                   // キャッシュを空に
        "movl %%cr0, %%eax\n"
        "andl $0xDFFFFFFF, %%eax\n"  // ② NW (bit29) = 0
        "orl  $0x40000000, %%eax\n"  // ③ CD (bit30) = 1
        "movl %%eax, %%cr0\n"
        : : : "eax", "memory"
    );
}

/*
    push   ebp
    mov    ebp,esp
    wbinvd
    mov    eax,cr0
    and    eax,0xdfffffff
    or     eax,0x40000000
    mov    cr0,eax
    nop
    pop    ebp
    ret
*/