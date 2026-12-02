#include "limine.h"
#include "serial.h"
#include "fb.h"
#include "gdt.h"
#include "idt.h"
#include "pmm.h"
#include "shell.h"
#include <stddef.h>

__attribute__((used, section(".limine_requests_start")))
static volatile LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests")))
static volatile LIMINE_BASE_REVISION(2);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request fb_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST,
    .revision = 0,
    .response = NULL
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST,
    .revision = 0,
    .response = NULL
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST,
    .revision = 0,
    .response = NULL
};

__attribute__((used, section(".limine_requests_end")))
static volatile LIMINE_REQUESTS_END_MARKER;

static void klog(const char *msg) {
    serial_print(msg);
    fb_print(msg);
}

void kmain(void) {
    serial_init();

    if (fb_request.response != NULL && fb_request.response->framebuffer_count > 0) {
        fb_init(fb_request.response->framebuffers[0]);
        fb_clear(0x0B132B);
        fb_set_colors(0x3A86FF, 0x0B132B);
        fb_print("NEPTUNE OS // x86_64 HYBRID KERNEL\n");
        fb_set_colors(0xE0E1DD, 0x0B132B);
        fb_print("------------------------------------\n");
    }

    klog("[ok] Limine 64-bit boot protocol initialized\n");
    klog("[ok] COM1 serial & framebuffer console ready\n");

    gdt_init();
    klog("[ok] GDT loaded (Ring 0 & Ring 3 segments)\n");

    idt_init();
    klog("[ok] IDT & PIC initialized (PS/2 keyboard active)\n");

    if (memmap_request.response != NULL && hhdm_request.response != NULL) {
        pmm_init(memmap_request.response, hhdm_request.response->offset);
        klog("[ok] PMM bitmap allocator online\n\n");
    } else {
        klog("[err] Missing Limine memmap/HHDM response\n\n");
    }

    shell_init();

    for (;;) {
        __asm__ volatile ("hlt");
    }
}
