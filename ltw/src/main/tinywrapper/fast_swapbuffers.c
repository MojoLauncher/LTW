//
// Created by maks on 21.12.2026.
//

#include <stdint.h>
#include <sys/mman.h>
#include <sys/sysconf.h>
#include <stdlib.h>

#if defined(__aarch64__)

#define TRAMP_DATA64

__asm__(".section .tramp.text, \"ax\", @progbits\n"
        ".align 2\n"
        ".global eglSwapBuffers\n"
        "eglSwapBuffers:\n"
        "    ldr x16, host_eglSwapBuffers\n"
        "    br  x16\n"
        "\n"
        );

#elif defined(__x86_64__)

#define TRAMP_DATA64

__asm__(".section .tramp.text, \"ax\", @progbits\n"
        ".align 2\n"
        ".global eglSwapBuffers\n"
        "eglSwapBuffers:\n"
        "    jmp *host_eglSwapBuffers(%rip)\n"
        "\n"
        );

#elif defined(__arm__)

#define PAGE_PATCH_REQUIRED

__asm__(".section .tramp.text, \"ax\", %progbits\n"
        ".align 4\n"
        ".global eglSwapBuffers\n"
        ".type eglSwapBuffers, %function\n"
        "eglSwapBuffers:\n"
        "    ldr ip, host_eglSwapBuffers\n"
        "    bx  ip\n"
        "    nop\n"
        ".global host_eglSwapBuffers\n"
        ".hidden host_eglSwapBuffers\n"
        "host_eglSwapBuffers:\n"
        "    .word 0x00000000");

#elif defined(__i386__)

#define PAGE_PATCH_REQUIRED
#define PAGE_PATCH_IMM32

__asm__(".section .tramp.text, \"ax\", @progbits\n"
        ".align 16\n"
        ".globl eglSwapBuffers\n"
        ".type eglSwapBuffers, @function\n"
        "eglSwapBuffers:\n"
        "    .byte 0xE9 # jmp rel32 \n"
        ".globl host_eglSwapBuffers\n"
        ".hidden host_eglSwapBuffers\n"
        "host_eglSwapBuffers:\n"
        "    .long 0x00000000");

#endif

#ifdef TRAMP_DATA64
__asm__(
        ".section .tramp.data, \"aw\", @progbits\n"
        ".p2align 3\n"
        ".global host_eglSwapBuffers\n"
        ".hidden host_eglSwapBuffers\n"
        "host_eglSwapBuffers:\n"
        "    .quad 0x0000000000000000"
        );
#endif

#ifdef PAGE_PATCH_IMM32
extern int32_t host_eglSwapBuffers;
#else
extern void* host_eglSwapBuffers;
#endif

#ifndef PAGE_PATCH_REQUIRED
void config_host_swapbuffers(void* ptr) {
    host_eglSwapBuffers = ptr;
}
#else
void config_host_swapbuffers(void* ptr) {
    size_t page_size = (size_t)sysconf(_SC_PAGESIZE);

    void* page_start = (void*)((uintptr_t)&host_eglSwapBuffers & ~(page_size - 1));

    if (mprotect(page_start, page_size, PROT_READ | PROT_WRITE) != 0) {
        printf("fast_swapbuffers failed to remap rw\n");
        abort();
    }

#ifdef PAGE_PATCH_IMM32
    // calculate address for jmp rel32
    uintptr_t next_inst = (uintptr_t)&host_eglSwapBuffers + sizeof(int32_t);
    int32_t rel32 = (int32_t)((uintptr_t)ptr - next_inst);
    __atomic_store_n(&host_eglSwapBuffers, rel32, __ATOMIC_RELEASE);
#else
    __atomic_store_n(&host_eglSwapBuffers, ptr, __ATOMIC_RELEASE);
#endif

    __builtin___clear_cache((char*)&host_eglSwapBuffers, (char*)&host_eglSwapBuffers + sizeof(void*));

    if (mprotect(page_start, page_size, PROT_READ | PROT_EXEC) != 0) {
        printf("fast_swapbuffers failed to remap rx\n");
        abort();
    }
}
#endif

