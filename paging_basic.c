#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "paging_basic.h"

void simulate_basic_paging() {
    int page_size = 0;
    int ram_size = 0;
    int total_frames = 0;
    int free_frames = 0;

    char line[256];
    while (fgets(line, sizeof(line), stdin)) {
        line[strcspn(line, "\r\n")] = 0;
        if (line[0] == '\0' || line[0] == '#') continue;

        if (strncmp(line, "PAGE_SIZE", 9) == 0) {
            sscanf(line, "PAGE_SIZE %d", &page_size);
            // TODO: Alumno - Configurar el tamaño de página y notificar al sistema
            printf("SYSTEM: Page Size set to %d bytes\n", page_size);
        } else if (strncmp(line, "RAM_SIZE", 8) == 0) {
            sscanf(line, "RAM_SIZE %d", &ram_size);
            total_frames = ram_size / page_size;    // ← total de frames
            free_frames  = total_frames;            // ← todos libres al inicio
            printf("SYSTEM: RAM Size set to %d bytes (%d frames)\n", ram_size, total_frames);

        } else if (strncmp(line, "PROCESS PID", 11) == 0) {
            int pid, size;
            if (sscanf(line, "PROCESS PID %d SIZE %d", &pid, &size) == 2) {
                int pages_needed = (size + page_size - 1) / page_size;  // ← redondeo hacia arriba

                if (free_frames >= pages_needed) {
                    free_frames -= pages_needed;
                    printf("PROCESS: PID %d (Size: %d) -> %d pages allocated. Frames left: %d\n",
                        pid, size, pages_needed, free_frames);
                } else {
                    printf("PROCESS: PID %d (Size: %d) -> %d pages needed. FAILED (Not enough memory, frames left: %d)\n",
                        pid, size, pages_needed, free_frames);
                }
            }
        }
    }
}
