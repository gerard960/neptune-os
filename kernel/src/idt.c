#include "idt.h"
#include "io.h"
#include "fb.h"
#include "serial.h"
#include "shell.h"
#include <stdint.h>
#include <stdbool.h>

struct idt_entry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t  ist;
    uint8_t  type_attr;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t zero;
} __attribute__((packed));

struct idt_ptr {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

struct interrupt_frame {
    uint64_t rip;
    uint64_t cs;
    uint64_t rflags;
    uint64_t rsp;
    uint64_t ss;
};

static struct idt_entry idt[256];
static struct idt_ptr idtr;
static bool shift_pressed = false;

static const char scancode_normal[128] = {
    0,  27, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0,  'a','s','d','f','g','h','j','k','l',';','\'','`',
    0,  '\\','z','x','c','v','b','n','m',',','.','/', 0,
    '*', 0, ' '
};

static const char scancode_shift[128] = {
    0,  27, '!','@','#','$','%','^','&','*','(',')','_','+','\b',
    '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
    0,  'A','S','D','F','G','H','J','K','L',':','"','~',
    0,  '|','Z','X','C','V','B','N','M','<','>','?', 0,
    '*', 0, ' '
};

static void idt_set_gate(uint8_t vec, void *handler) {
    uint64_t addr = (uint64_t)handler;
    idt[vec].offset_low  = addr & 0xFFFF;
    idt[vec].selector    = 0x08;
    idt[vec].ist         = 0;
    idt[vec].type_attr   = 0x8E;
    idt[vec].offset_mid  = (addr >> 16) & 0xFFFF;
    idt[vec].offset_high = (addr >> 32) & 0xFFFFFFFF;
    idt[vec].zero        = 0;
}

__attribute__((interrupt))
static void default_exception_handler(struct interrupt_frame *frame) {
    (void)frame;
    fb_set_colors(0xFF4D6D, 0x0B132B);
    fb_print("\n[PANIC] CPU Exception triggered!\n");
    serial_print("\n[PANIC] CPU Exception triggered!\n");
    __asm__ volatile ("cli");
    for (;;) __asm__ volatile ("hlt");
}

__attribute__((interrupt))
static void default_irq_handler(struct interrupt_frame *frame) {
    (void)frame;
    outb(0x20, 0x20);
}

__attribute__((interrupt))
static void keyboard_irq_handler(struct interrupt_frame *frame) {
    (void)frame;
    uint8_t sc = inb(0x60);

    if (sc == 0x2A || sc == 0x36) {
        shift_pressed = true;
    } else if (sc == 0xAA || sc == 0xB6) {
        shift_pressed = false;
    } else if (!(sc & 0x80) && sc < 128) {
        char c = shift_pressed ? scancode_shift[sc] : scancode_normal[sc];
        if (c != 0) {
            shell_handle_char(c);
        }
    }

    outb(0x20, 0x20);
}

static void pic_remap(void) {
    outb(0x20, 0x11); io_wait();
    outb(0xA0, 0x11); io_wait();
    outb(0x21, 0x20); io_wait();
    outb(0xA1, 0x28); io_wait();
    outb(0x21, 0x04); io_wait();
    outb(0xA1, 0x02); io_wait();
    outb(0x21, 0x01); io_wait();
    outb(0xA1, 0x01); io_wait();
    outb(0x21, 0xFD);
    outb(0xA1, 0xFF);
}

void idt_init(void) {
    for (int i = 0; i < 32; i++) idt_set_gate((uint8_t)i, default_exception_handler);
    for (int i = 32; i < 48; i++) idt_set_gate((uint8_t)i, default_irq_handler);
    idt_set_gate(33, keyboard_irq_handler);
    pic_remap();

    idtr.limit = sizeof(idt) - 1;
    idtr.base  = (uint64_t)&idt;
    __asm__ volatile ("lidt %0" : : "m"(idtr));
    __asm__ volatile ("sti");
}
