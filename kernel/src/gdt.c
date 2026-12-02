#include "gdt.h"
#include <stdint.h>

struct gdt_entry {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t  base_mid;
    uint8_t  access;
    uint8_t  granularity;
    uint8_t  base_high;
} __attribute__((packed));

struct gdt_ptr {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

/* Null, Kernel Code (0x08), Kernel Data (0x10), User Data (0x18), User Code (0x20) */
static struct gdt_entry gdt[5];
static struct gdt_ptr gdtr;

static void gdt_set_gate(int idx, uint8_t access, uint8_t gran) {
    gdt[idx].limit_low   = 0xFFFF;
    gdt[idx].base_low    = 0;
    gdt[idx].base_mid    = 0;
    gdt[idx].access      = access;
    gdt[idx].granularity = gran;
    gdt[idx].base_high   = 0;
}

void gdt_init(void) {
    gdt_set_gate(0, 0x00, 0x00); /* Null descriptor */
    gdt_set_gate(1, 0x9A, 0x20); /* Ring 0 64-bit code */
    gdt_set_gate(2, 0x92, 0x00); /* Ring 0 data */
    gdt_set_gate(3, 0xF2, 0x00); /* Ring 3 data (for future servers) */
    gdt_set_gate(4, 0xFA, 0x20); /* Ring 3 64-bit code */

    gdtr.limit = sizeof(gdt) - 1;
    gdtr.base  = (uint64_t)&gdt;

    __asm__ volatile (
        "lgdt %0\n\t"
        "pushq $0x08\n\t"
        "leaq 1f(%%rip), %%rax\n\t"
        "pushq %%rax\n\t"
        "lretq\n\t"
        "1:\n\t"
        "movw $0x10, %%ax\n\t"
        "movw %%ax, %%ds\n\t"
        "movw %%ax, %%es\n\t"
        "movw %%ax, %%fs\n\t"
        "movw %%ax, %%gs\n\t"
        "movw %%ax, %%ss\n\t"
        :
        : "m"(gdtr)
        : "rax", "memory"
    );
}
