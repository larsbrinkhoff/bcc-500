/*
 * BCC-500 Debug/Status Display
 * 
 * Shows processor state, memory contents, and panel controls
 * similar to the original front panel.
 */

#ifndef DISPLAY_H
#define DISPLAY_H

#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdint.h>

/* Display panel dimensions */
#define PANEL_WIDTH 800
#define PANEL_HEIGHT 200

/* Number of processors in BCC-500 */
#define NUM_PROCESSORS 6

/* Processor types */
typedef enum {
    PROC_TYPE_TASK = 0,     /* Task processors (run user code) */
    PROC_TYPE_SYSTEM = 1    /* System processors (OS functions) */
} ProcessorType;

/* Register set for one processor */
typedef struct {
    uint32_t a;         /* A register (accumulator) */
    uint32_t b;         /* B register */
    uint32_t x;         /* X register (index) */
    uint32_t pc;        /* Program counter */
    uint32_t sp;        /* Stack pointer */
    uint32_t ir;        /* Instruction register */
    uint32_t mar;       /* Memory address register */
    uint32_t mdr;       /* Memory data register */
    
    bool running;       /* Processor running */
    bool halted;        /* Processor halted */
    bool waiting;       /* Waiting for I/O or interrupt */
    
    ProcessorType type;
    int id;
} ProcessorState;

/* Memory view window */
typedef struct {
    uint32_t start_addr;    /* Starting address to display */
    int num_rows;           /* Number of rows to show */
    bool follow_pc;         /* Auto-follow program counter */
    int follow_proc;        /* Which processor to follow (-1 = none) */
} MemoryView;

/* Debug display state */
typedef struct {
    ProcessorState procs[NUM_PROCESSORS];
    MemoryView mem_view;
    
    /* Selected processor for detailed view */
    int selected_proc;
    
    /* Breakpoints */
    uint32_t breakpoints[32];
    int num_breakpoints;
    
    /* Display settings */
    bool show_octal;        /* Show values in octal (true) or hex (false) */
    bool show_disasm;       /* Show disassembly in memory view */
    
    /* Panel lights simulation */
    uint32_t data_lights;   /* Data display register */
    uint32_t addr_lights;   /* Address display register */
    uint8_t status_lights;  /* Status indicators */
    
    /* Fonts and colors */
    SDL_Color panel_bg;
    SDL_Color led_on;
    SDL_Color led_off;
    SDL_Color text_color;
} DebugDisplay;

/* Initialize debug display */
DebugDisplay *display_create(void);

/* Destroy debug display */
void display_destroy(DebugDisplay *disp);

/* Update processor state */
void display_update_proc(DebugDisplay *disp, int proc_id, const ProcessorState *state);

/* Set memory view address */
void display_set_mem_view(DebugDisplay *disp, uint32_t addr);

/* Add/remove breakpoint */
bool display_add_breakpoint(DebugDisplay *disp, uint32_t addr);
bool display_remove_breakpoint(DebugDisplay *disp, uint32_t addr);
bool display_is_breakpoint(DebugDisplay *disp, uint32_t addr);

/* Select processor for detailed view */
void display_select_proc(DebugDisplay *disp, int proc_id);

/* Render debug display */
void display_render(DebugDisplay *disp, SDL_Renderer *renderer, 
                   int x, int y, int width, int height);

/* Render processor status panel */
void display_render_proc_panel(DebugDisplay *disp, SDL_Renderer *renderer,
                               int x, int y, int proc_id);

/* Render memory view */
void display_render_memory(DebugDisplay *disp, SDL_Renderer *renderer,
                          int x, int y, int width, int height,
                          const uint8_t *memory, size_t mem_size);

/* Render front panel lights */
void display_render_panel_lights(DebugDisplay *disp, SDL_Renderer *renderer,
                                 int x, int y);

/* Handle mouse click on display */
void display_handle_click(DebugDisplay *disp, int x, int y);

/* Format a 24-bit word for display */
const char *format_word(uint32_t word, bool octal);

/* Format an 18-bit address for display */
const char *format_addr(uint32_t addr, bool octal);

#endif /* DISPLAY_H */
