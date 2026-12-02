#include "shell.h"
#include "fb.h"
#include "serial.h"
#include "io.h"
#include "pmm.h"
#include "neptune_logo.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#define CMD_BUF_SIZE 128

static char cmd_buf[CMD_BUF_SIZE];
static size_t cmd_len = 0;

static bool streq(const char *a, const char *b) {
    while (*a && *b) {
        if (*a != *b) return false;
        a++;
        b++;
    }
    return *a == *b;
}

static void out_str(const char *s) {
    fb_print(s);
    serial_print(s);
}

static void out_char(char c) {
    fb_putc(c);
    if (c == '\n') serial_putc('\r');
    serial_putc(c);
}

static void out_u64(uint64_t val) {
    char buf[21];
    int i = 0;
    if (val == 0) {
        out_char('0');
        return;
    }
    while (val > 0) {
        buf[i++] = (char)('0' + (val % 10));
        val /= 10;
    }
    while (i > 0) {
        out_char(buf[--i]);
    }
}

static void out_hex64(uint64_t val) {
    const char *hex = "0123456789ABCDEF";
    for (int shift = 60; shift >= 0; shift -= 4) {
        out_char(hex[(val >> shift) & 0xF]);
    }
}

static void get_cpu_vendor(char out[13]) {
    uint32_t eax, ebx, ecx, edx;
    __asm__ volatile ("cpuid" : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx) : "a"(0));
    *(uint32_t *)&out[0] = ebx;
    *(uint32_t *)&out[4] = edx;
    *(uint32_t *)&out[8] = ecx;
    out[12] = '\0';
}

static void cmd_fastfetch(void) {
    char vendor[13];
    get_cpu_vendor(vendor);

    static const char *keys[] = {
        "OS",
        "Host",
        "Kernel",
        "Uptime",
        "Packages",
        "Shell",
        "Resolution",
        "DE / WM",
        "Terminal",
        "CPU",
        "Memory",
        "Bootloader",
        "Palette"
    };

    const char *vals[13] = {
        "Neptune OS x86_64",
        "QEMU Standard PC (i440FX)",
        "Neptune 0.1.0-alpha (Hybrid)",
        "0 mins",
        "0 (trident)",
        "nsh (kernel built-in)",
        "1024x768 @ 32bpp",
        "Linear Framebuffer Console",
        "COM1 Serial + FB",
        vendor,
        "256 MiB (PMM active)",
        "Limine v2 (64-bit)",
        "Deep Navy (#0B132B) / White"
    };

    out_str("\n");
    for (int i = 0; i < NEPTUNE_LOGO_ROWS; i++) {
        fb_set_colors(0xFFFFFF, 0x0B132B);
        out_str(neptune_logo[i]);
        fb_set_colors(0xE0E1DD, 0x0B132B);
        out_str("   ");

        if (i == 0) {
            fb_set_colors(0x3A86FF, 0x0B132B);
            out_str("gerard");
            fb_set_colors(0xE0E1DD, 0x0B132B);
            out_str("@");
            fb_set_colors(0x3A86FF, 0x0B132B);
            out_str("neptune");
        } else if (i == 1) {
            fb_set_colors(0xE0E1DD, 0x0B132B);
            out_str("--------------");
        } else if (i >= 2 && i < 15) {
            int idx = i - 2;
            fb_set_colors(0x3A86FF, 0x0B132B);
            out_str(keys[idx]);
            fb_set_colors(0xE0E1DD, 0x0B132B);
            out_str(": ");
            out_str(vals[idx]);
        } else if (i == 16) {
            static const uint32_t swatches[6] = {
                0x0B132B, 0x1C2541, 0x3A506B, 0x3A86FF, 0x80FFDB, 0xFFFFFF
            };
            for (int c = 0; c < 6; c++) {
                fb_set_colors(swatches[c], 0x0B132B);
                out_str("███");
            }
            fb_set_colors(0xE0E1DD, 0x0B132B);
        }
        out_str("\n");
    }
    out_str("\n");
}

static void prompt(void) {
    fb_set_colors(0x80FFDB, 0x0B132B);
    out_str("neptune> ");
    fb_set_colors(0xE0E1DD, 0x0B132B);
}

static void execute_command(const char *line) {
    if (line[0] == '\0') return;

    if (streq(line, "help")) {
        out_str("Built-in kernel commands:\n"
                "  help       Show this command list\n"
                "  fastfetch  Display Neptune system info & logo\n"
                "  mem        Show physical RAM & test pmm_alloc()\n"
                "  clear      Clear the framebuffer screen\n"
                "  uname      Print kernel architecture & version\n"
                "  reboot     Reset CPU via 8042 keyboard controller\n"
                "  panic      Trigger a test CPU exception (#UD)\n");
    } else if (streq(line, "fastfetch")) {
        cmd_fastfetch();
    } else if (streq(line, "mem")) {
        uint64_t free_kb = pmm_get_free_memory() / 1024;
        uint64_t total_kb = pmm_get_total_memory() / 1024;
        out_str("Physical Memory: ");
        out_u64(free_kb);
        out_str(" KiB free / ");
        out_u64(total_kb);
        out_str(" KiB total\n");

        void *test_page = pmm_alloc();
        out_str("Test pmm_alloc() -> phys 0x");
        out_hex64((uint64_t)test_page);
        out_str("\n");
        pmm_free(test_page);
    } else if (streq(line, "clear")) {
        fb_clear(0x0B132B);
    } else if (streq(line, "uname")) {
        out_str("Neptune 0.1.0-alpha x86_64 (Hybrid Kernel / Limine)\n");
    } else if (streq(line, "reboot")) {
        out_str("Rebooting...\n");
        while (inb(0x64) & 0x02) {}
        outb(0x64, 0xFE);
    } else if (streq(line, "panic")) {
        __asm__ volatile ("ud2");
    } else {
        out_str("Unknown command: ");
        out_str(line);
        out_str(" (type 'help')\n");
    }
}

void shell_init(void) {
    cmd_len = 0;
    cmd_fastfetch();
    prompt();
}

void shell_handle_char(char c) {
    if (c == '\n') {
        out_char('\n');
        cmd_buf[cmd_len] = '\0';
        execute_command(cmd_buf);
        cmd_len = 0;
        prompt();
    } else if (c == '\b') {
        if (cmd_len > 0) {
            cmd_len--;
            fb_putc('\b');
            serial_print("\b \b");
        }
    } else if (c >= 32 && c <= 126) {
        if (cmd_len + 1 < CMD_BUF_SIZE) {
            cmd_buf[cmd_len++] = c;
            out_char(c);
        }
    }
}
