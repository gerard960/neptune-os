#ifndef NEPTUNE_PMM_H
#define NEPTUNE_PMM_H

#include "limine.h"
#include <stdint.h>
#include <stddef.h>

#define PAGE_SIZE 4096

void pmm_init(struct limine_memmap_response *memmap, uint64_t hhdm_offset);
void *pmm_alloc(void);
void pmm_free(void *ptr);
uint64_t pmm_get_free_memory(void);
uint64_t pmm_get_total_memory(void);
uint64_t pmm_get_hhdm_offset(void);

#endif
