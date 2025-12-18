/*
 * BCC-500 Debug/Status Display Implementation
 */

#include "display.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* LED size for panel lights */
#define LED_SIZE 8
#define LED_SPACING 12

/* Static buffers for formatting */
static char format_buffer[64];

/*
 * Create debug display
 */
DebugDisplay *display_create(void)
{
    DebugDisplay *disp = (DebugDisplay *)calloc(1, sizeof(DebugDisplay));
    if (!disp) return NULL;
    
    /* Initialize processors */
    for (int i = 0; i < NUM_PROCESSORS; i++) {
        disp->procs[i].id = i;
        disp->procs[i].type = (i < 2) ? PROC_TYPE_TASK : PROC_TYPE_SYSTEM;
        disp->procs[i].halted = true;
    }
    
    /* Memory view defaults */
    disp->mem_view.start_addr = 0;
    disp->mem_view.num_rows = 16;
    disp->mem_view.follow_pc = false;
    disp->mem_view.follow_proc = -1;
    
    disp->selected_proc = 0;
    disp->show_octal = true;  /* BCC-500 traditionally used octal */
    disp->show_disasm = true;
    
    /* Colors */
    disp->panel_bg = (SDL_Color){32, 32, 40, 255};
    disp->led_on = (SDL_Color){255, 64, 64, 255};    /* Red LEDs */
    disp->led_off = (SDL_Color){64, 32, 32, 255};
    disp->text_color = (SDL_Color){200, 200, 200, 255};
    
    return disp;
}

/*
 * Destroy debug display
 */
void display_destroy(DebugDisplay *disp)
{
    if (disp) {
        free(disp);
    }
}

/*
 * Update processor state
 */
void display_update_proc(DebugDisplay *disp, int proc_id, const ProcessorState *state)
{
    if (proc_id >= 0 && proc_id < NUM_PROCESSORS) {
        memcpy(&disp->procs[proc_id], state, sizeof(ProcessorState));
        disp->procs[proc_id].id = proc_id;  /* Preserve ID */
    }
}

/*
 * Set memory view starting address
 */
void display_set_mem_view(DebugDisplay *disp, uint32_t addr)
{
    disp->mem_view.start_addr = addr & 0777777;  /* 18-bit address */
}

/*
 * Add breakpoint
 */
bool display_add_breakpoint(DebugDisplay *disp, uint32_t addr)
{
    if (disp->num_breakpoints >= 32) return false;
    
    /* Check if already exists */
    for (int i = 0; i < disp->num_breakpoints; i++) {
        if (disp->breakpoints[i] == addr) return true;
    }
    
    disp->breakpoints[disp->num_breakpoints++] = addr;
    return true;
}

/*
 * Remove breakpoint
 */
bool display_remove_breakpoint(DebugDisplay *disp, uint32_t addr)
{
    for (int i = 0; i < disp->num_breakpoints; i++) {
        if (disp->breakpoints[i] == addr) {
            /* Shift remaining breakpoints */
            for (int j = i; j < disp->num_breakpoints - 1; j++) {
                disp->breakpoints[j] = disp->breakpoints[j + 1];
            }
            disp->num_breakpoints--;
            return true;
        }
    }
    return false;
}

/*
 * Check if address is a breakpoint
 */
bool display_is_breakpoint(DebugDisplay *disp, uint32_t addr)
{
    for (int i = 0; i < disp->num_breakpoints; i++) {
        if (disp->breakpoints[i] == addr) return true;
    }
    return false;
}

/*
 * Select processor for detailed view
 */
void display_select_proc(DebugDisplay *disp, int proc_id)
{
    if (proc_id >= 0 && proc_id < NUM_PROCESSORS) {
        disp->selected_proc = proc_id;
    }
}

/*
 * Format a 24-bit word for display
 */
const char *format_word(uint32_t word, bool octal)
{
    word &= 0xFFFFFF;  /* 24 bits */
    if (octal) {
        snprintf(format_buffer, sizeof(format_buffer), "%08o", word);
    } else {
        snprintf(format_buffer, sizeof(format_buffer), "%06X", word);
    }
    return format_buffer;
}

/*
 * Format an 18-bit address for display
 */
const char *format_addr(uint32_t addr, bool octal)
{
    addr &= 0x3FFFF;  /* 18 bits */
    if (octal) {
        snprintf(format_buffer, sizeof(format_buffer), "%06o", addr);
    } else {
        snprintf(format_buffer, sizeof(format_buffer), "%05X", addr);
    }
    return format_buffer;
}

/*
 * Draw a single LED
 */
static void draw_led(SDL_Renderer *renderer, int x, int y, bool on, SDL_Color *on_color, SDL_Color *off_color)
{
    SDL_Color *color = on ? on_color : off_color;
    SDL_SetRenderDrawColor(renderer, color->r, color->g, color->b, color->a);
    
    SDL_Rect rect = {x, y, LED_SIZE, LED_SIZE};
    SDL_RenderFillRect(renderer, &rect);
    
    /* LED border */
    SDL_SetRenderDrawColor(renderer, 80, 80, 80, 255);
    SDL_RenderDrawRect(renderer, &rect);
}

/*
 * Draw a row of LEDs representing a value
 */
static void draw_led_row(SDL_Renderer *renderer, int x, int y, uint32_t value, int bits,
                        SDL_Color *on_color, SDL_Color *off_color)
{
    for (int i = bits - 1; i >= 0; i--) {
        bool on = (value >> i) & 1;
        draw_led(renderer, x + (bits - 1 - i) * LED_SPACING, y, on, on_color, off_color);
    }
}

/*
 * Render front panel lights
 */
void display_render_panel_lights(DebugDisplay *disp, SDL_Renderer *renderer, int x, int y)
{
    /* Background panel */
    SDL_Rect panel = {x, y, 24 * LED_SPACING + 20, 80};
    SDL_SetRenderDrawColor(renderer, disp->panel_bg.r, disp->panel_bg.g, 
                          disp->panel_bg.b, disp->panel_bg.a);
    SDL_RenderFillRect(renderer, &panel);
    
    /* Data register (24 bits) */
    draw_led_row(renderer, x + 10, y + 10, disp->data_lights, 24,
                &disp->led_on, &disp->led_off);
    
    /* Address register (18 bits) */
    draw_led_row(renderer, x + 10 + 6 * LED_SPACING, y + 30, disp->addr_lights, 18,
                &disp->led_on, &disp->led_off);
    
    /* Status lights (8 bits) */
    draw_led_row(renderer, x + 10 + 16 * LED_SPACING, y + 50, disp->status_lights, 8,
                &disp->led_on, &disp->led_off);
    
    /* Panel border */
    SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
    SDL_RenderDrawRect(renderer, &panel);
}

/*
 * Render processor status panel
 */
void display_render_proc_panel(DebugDisplay *disp, SDL_Renderer *renderer,
                               int x, int y, int proc_id)
{
    if (proc_id < 0 || proc_id >= NUM_PROCESSORS) return;
    
    ProcessorState *proc = &disp->procs[proc_id];
    
    /* Panel background */
    SDL_Rect panel = {x, y, 150, 120};
    SDL_Color bg = (proc_id == disp->selected_proc) 
                   ? (SDL_Color){48, 48, 64, 255}
                   : (SDL_Color){32, 32, 40, 255};
    SDL_SetRenderDrawColor(renderer, bg.r, bg.g, bg.b, bg.a);
    SDL_RenderFillRect(renderer, &panel);
    
    /* Status indicator */
    SDL_Color status_color;
    if (proc->running) {
        status_color = (SDL_Color){0, 255, 0, 255};  /* Green - running */
    } else if (proc->halted) {
        status_color = (SDL_Color){255, 0, 0, 255};  /* Red - halted */
    } else if (proc->waiting) {
        status_color = (SDL_Color){255, 255, 0, 255};  /* Yellow - waiting */
    } else {
        status_color = (SDL_Color){128, 128, 128, 255};  /* Gray - idle */
    }
    
    SDL_Rect status = {x + 5, y + 5, 10, 10};
    SDL_SetRenderDrawColor(renderer, status_color.r, status_color.g, 
                          status_color.b, status_color.a);
    SDL_RenderFillRect(renderer, &status);
    
    /* Panel border */
    SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
    SDL_RenderDrawRect(renderer, &panel);
    
    /* Would render text labels here with SDL_ttf:
     * - Processor ID and type (TP0, TP1, SP0-SP3)
     * - Register values (A, B, X, PC)
     * - Status flags
     */
}

/*
 * Render memory view
 */
void display_render_memory(DebugDisplay *disp, SDL_Renderer *renderer,
                          int x, int y, int width, int height,
                          const uint8_t *memory, size_t mem_size)
{
    /* Background */
    SDL_Rect bg = {x, y, width, height};
    SDL_SetRenderDrawColor(renderer, 24, 24, 32, 255);
    SDL_RenderFillRect(renderer, &bg);
    
    /* Would render memory dump here with SDL_ttf:
     * Format: ADDR: WORD WORD WORD WORD | ASCII |
     * Highlight breakpoints
     * Highlight current PC
     */
    
    /* Border */
    SDL_SetRenderDrawColor(renderer, 80, 80, 80, 255);
    SDL_RenderDrawRect(renderer, &bg);
}

/*
 * Render complete debug display
 */
void display_render(DebugDisplay *disp, SDL_Renderer *renderer, 
                   int x, int y, int width, int height)
{
    /* Background */
    SDL_Rect bg = {x, y, width, height};
    SDL_SetRenderDrawColor(renderer, 20, 20, 28, 255);
    SDL_RenderFillRect(renderer, &bg);
    
    /* Processor panels (2 task + 4 system) */
    int panel_x = x + 10;
    int panel_y = y + 10;
    
    for (int i = 0; i < NUM_PROCESSORS; i++) {
        display_render_proc_panel(disp, renderer, panel_x, panel_y, i);
        panel_x += 160;
        if (i == 2) {  /* Wrap after 3 panels */
            panel_x = x + 10;
            panel_y += 130;
        }
    }
    
    /* Front panel lights */
    display_render_panel_lights(disp, renderer, x + width - 320, y + 10);
    
    /* Border */
    SDL_SetRenderDrawColor(renderer, 60, 60, 80, 255);
    SDL_RenderDrawRect(renderer, &bg);
}

/*
 * Handle mouse click on display
 */
void display_handle_click(DebugDisplay *disp, int x, int y)
{
    /* Check if click is on a processor panel */
    /* Would implement panel selection here */
}
