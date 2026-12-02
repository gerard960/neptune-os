#include "pmm.h"
#include <stdbool.h>

static uint8_t *bitmap = NULL;
static uint64_t bitmap_pages = 0;
static uint64_t bitmap_size = 0;
static uint64_t hhdm = 0;
static uint64_t total_mem = 0;
static uint64_t free_mem = 0;
static uint64_t last_index = 0;

static inline void bitmap_set(uint64_t page) {
    bitmap[page / 8] |= (1 << (page % 8));
}

static inline void bitmap_clear(uint64_t page) {
    bitmap[page / 8] &= ~(1 << (page % 8));
}

static inline bool bitmap_test(uint64_t page) {
    return (bitmap[page / 8] & (1 << (page % 8))) != 0;
}

void pmm_init(struct limine_memmap_response *memmap, uint64_t hhdm_offset) {
    hhdm = hhdm_offset;
    uint64_t highest_addr = 0;

    /* 1. Find the highest physical address to size our bitmap */
    for (uint64_t i = 0; i < memmap->entry_count; i++) {
        struct limine_memmap_entry *entry = memmap->entries[i];
        uint64_t top = entry->base + entry->length;
        if (top > highest_addr) {
            highest_addr = top;
        }
        if (entry->type == LIMINE_MEMMAP_USABLE ||
            entry->type == LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE ||
            entry->type == LIMINE_MEMMAP_KERNEL_AND_MODULES) {
            total_mem += entry->length;
        }
    }

    bitmap_pages = highest_addr / PAGE_SIZE;
    bitmap_size = (bitmap_pages + 7) / 8;

    /* 2. Find a usable region large enough to hold the bitmap itself */
    for (uint64_t i = 0; i < memmap->entry_count; i++) {
        struct limine_memmap_entry *entry = memmap->entries[i];
        if (entry->type == LIMINE_MEMMAP_USABLE && entry->length >= bitmap_size) {
            bitmap = (uint8_t *)(entry->base + hhdm);
            break;
        }
    }

    /* 3. Mark all pages as used (1) initially */
    for (uint64_t i = 0; i < bitmap_size; i++) {
        bitmap[i] = 0xFF;
    }

    /* 4. Free only the pages marked LIMINE_MEMMAP_USABLE */
    for (uint64_t i = 0; i < memmap->entry_count; i++) {
        struct limine_memmap_entry *entry = memmap->entries[i];
        if (entry->type == LIMINE_MEMMAP_USABLE) {
            for (uint64_t addr = entry->base; addr < entry->base + entry->length; addr += PAGE_SIZE) {
                bitmap_clear(addr / PAGE_SIZE);
                free_mem += PAGE_SIZE;
            }
        }
    }

    /* 5. Re-lock the frames occupied by the bitmap and page 0 (NULL guard) */
    bitmap_set(0);
    if (free_mem >= PAGE_SIZE) free_mem -= PAGE_SIZE;

    uint64_t bitmap_phys_start = (uint64_t)bitmap - hhdm;
    uint64_t bitmap_phys_end = bitmap_phys_start + bitmap_size;
    for (uint64_t addr = bitmap_phys_start; addr < bitmap_phys_end; addr += PAGE_SIZE) {
        uint64_t page = addr / PAGE_SIZE;
        if (!bitmap_test(page)) {
            bitmap_set(page);
            free_mem -= PAGE_SIZE;
        }
    }
}

void *pmm_alloc(void) {
    for (uint64_t i = last_index; i < bitmap_pages; i++) {
        if (!bitmap_test(i)) {
            bitmap_set(i);
            last_index = i + 1;
            free_mem -= PAGE_SIZE;
            return (void *)(i * PAGE_SIZE);
        }
    }
    for (uint64_t i = 1; i < last_index; i++) {
        if (!bitmap_test(i)) {
            bitmap_set(i);
            last_index = i + 1;
            free_mem -= PAGE_SIZE;
            return (void *)(i * PAGE_SIZE);
        }
    }
    return NULL; /* Out of physical memory */
}

void pmm_free(void *ptr) {
    if (!ptr) return;
    uint64_t page = (uint64_t)ptr / PAGE_SIZE;
    if (page < bitmap_pages && bitmap_test(page)) {
        bitmap_clear(page);
        free_mem += PAGE_SIZE;
        if (page < last_index) last_index = page;
    }
}

uint64_t pmm_get_free_memory(void) {
    return free_mem;
}

uint64_t pmm_get_total_memory(void) {
    return total_mem;
}

uint64_t pmm_get_hhdm_offset(void) {
    return hhdm;
}
