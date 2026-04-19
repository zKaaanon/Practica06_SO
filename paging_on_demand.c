#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "paging_on_demand.h"

#define MAX_FRAMES 128
#define MAX_PROCESSES 10
#define MAX_PAGES 64

typedef struct {
    int pid;
    int v_page;
    int is_page_table;
    int last_use;
} frame_info_t;

frame_info_t ram_frames[MAX_FRAMES];
int total_ram_frames = 0;
int demand_paging_timer = 0;

typedef struct {
    int pid;
    int page_table[MAX_PAGES]; // Maps v_page to frame index (-1 if not in RAM)
    int total_pages;
} process_demand_t;

process_demand_t demand_processes[MAX_PROCESSES];
int demand_process_count = 0;

void init_demand_system(int frames) {
    total_ram_frames = (frames > MAX_FRAMES) ? MAX_FRAMES : frames;
    for (int i = 0; i < MAX_FRAMES; i++) {
        ram_frames[i].pid = -1;
        ram_frames[i].is_page_table = 0;
        ram_frames[i].last_use = 0;
    }
    demand_process_count = 0;
    printf("SYSTEM: Demand Paging initialized with %d frames\n", total_ram_frames);
}

int find_free_frame() {
    for (int i = 0; i < total_ram_frames; i++) {
        if (ram_frames[i].pid == -1)
            return i;
    }
    return -1;
}

int evict_frame() {
    int victim = -1;
    int min_use = __INT_MAX__;

    for (int i = 0; i < total_ram_frames; i++) {
        // No desalojar tablas de páginas (pinned)
        if (!ram_frames[i].is_page_table && ram_frames[i].pid != -1) {
            if (ram_frames[i].last_use < min_use) {
                min_use = ram_frames[i].last_use;
                victim  = i;
            }
        }
    }

    if (victim != -1) {
        printf("EVICT: Frame %d (PID %d, Page %d) removed from RAM\n",
               victim, ram_frames[victim].pid, ram_frames[victim].v_page);

        // Actualizar tabla de páginas del proceso que pierde el frame
        for (int i = 0; i < demand_process_count; i++) {
            if (demand_processes[i].pid == ram_frames[victim].pid) {
                demand_processes[i].page_table[ram_frames[victim].v_page] = -1;
                break;
            }
        }
        ram_frames[victim].pid          = -1;
        ram_frames[victim].v_page       = -1;
        ram_frames[victim].is_page_table = 0;
        ram_frames[victim].last_use     = 0;
    }
    return victim;
}

void load_process(int pid, int pages) {
    if (demand_process_count >= MAX_PROCESSES) return;

    int pt_frame = find_free_frame();
    if (pt_frame == -1) pt_frame = evict_frame();

    if (pt_frame != -1) {
        // Reservar frame para la tabla de páginas (pinned)
        ram_frames[pt_frame].pid          = pid;
        ram_frames[pt_frame].v_page       = -1;
        ram_frames[pt_frame].is_page_table = 1;
        ram_frames[pt_frame].last_use     = demand_paging_timer;

        demand_processes[demand_process_count].pid         = pid;
        demand_processes[demand_process_count].total_pages = pages;
        for (int i = 0; i < MAX_PAGES; i++)
            demand_processes[demand_process_count].page_table[i] = -1;

        printf("LOAD: PID %d loaded. Page Table pinned at Frame %d\n", pid, pt_frame);
        demand_process_count++;
    }
}

void access_page(int pid, int v_page) {
    demand_paging_timer++;

    // Buscar proceso
    int proc_idx = -1;
    for (int i = 0; i < demand_process_count; i++) {
        if (demand_processes[i].pid == pid) { proc_idx = i; break; }
    }
    if (proc_idx == -1) { printf("ERROR: PID %d not found\n", pid); return; }

    int frame = demand_processes[proc_idx].page_table[v_page];

    if (frame != -1) {
        // HIT — solo actualizar last_use
        ram_frames[frame].last_use = demand_paging_timer;
        printf("ACCESS: PID %d, Page %d -> Hit at Frame %d\n", pid, v_page, frame);
    } else {
        // PAGE FAULT
        printf("PAGE FAULT: PID %d, Page %d not in RAM\n", pid, v_page);

        int new_frame = find_free_frame();
        if (new_frame == -1) new_frame = evict_frame();

        if (new_frame != -1) {
            ram_frames[new_frame].pid          = pid;
            ram_frames[new_frame].v_page       = v_page;
            ram_frames[new_frame].is_page_table = 0;
            ram_frames[new_frame].last_use     = demand_paging_timer;
            demand_processes[proc_idx].page_table[v_page] = new_frame;

            printf("PAGE IN: PID %d, Page %d loaded into Frame %d\n",
                   pid, v_page, new_frame);
        }
    }
}

void simulate_demand_paging() {
    char line[256];
    while (fgets(line, sizeof(line), stdin)) {
        line[strcspn(line, "\r\n")] = 0;
        if (line[0] == '\0' || line[0] == '#') continue;

        int val, pid, pages, v_page;
        if (sscanf(line, "RAM_CONFIG FRAMES %d", &val) == 1) {
            init_demand_system(val);
        } else if (sscanf(line, "LOAD PID %d PAGES %d", &pid, &pages) == 2) {
            load_process(pid, pages);
        } else if (sscanf(line, "ACCESS PID %d V_PAGE %d", &pid, &v_page) == 2) {
            access_page(pid, v_page);
        }
    }
}
