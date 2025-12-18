/*
 * BCC-500 Frontend - Main Application
 * 
 * A visual interface for the BCC-500 emulator featuring:
 * - Terminal emulation (teletype)
 * - Processor status display
 * - Memory viewer/debugger
 * - Front panel simulation
 * 
 * Build: make
 * Run: ./bcc500_frontend
 */

#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "terminal.h"
#include "display.h"

/* Window dimensions */
#define WINDOW_WIDTH  1024
#define WINDOW_HEIGHT 768

/* Layout regions */
#define TERMINAL_X      10
#define TERMINAL_Y      10
#define TERMINAL_WIDTH  (TERM_COLS * TERM_CHAR_WIDTH)
#define TERMINAL_HEIGHT (TERM_ROWS * TERM_CHAR_HEIGHT)

#define DEBUG_X         10
#define DEBUG_Y         (TERMINAL_Y + TERMINAL_HEIGHT + 20)
#define DEBUG_WIDTH     (WINDOW_WIDTH - 20)
#define DEBUG_HEIGHT    (WINDOW_HEIGHT - DEBUG_Y - 10)

/* Application state */
typedef struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    Terminal *terminal;
    DebugDisplay *debug;
    
    bool running;
    bool paused;
    
    /* Emulator connection (placeholder for future) */
    int emu_socket;
    bool emu_connected;
    
    /* Simulated memory for testing */
    uint8_t *test_memory;
    size_t test_memory_size;
} App;

/*
 * Initialize application
 */
static App *app_create(void)
{
    App *app = (App *)calloc(1, sizeof(App));
    if (!app) {
        fprintf(stderr, "Failed to allocate app state\n");
        return NULL;
    }
    
    /* Initialize SDL */
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) < 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        free(app);
        return NULL;
    }
    
    /* Create window */
    app->window = SDL_CreateWindow(
        "BCC-500 Frontend",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
    );
    
    if (!app->window) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        free(app);
        return NULL;
    }
    
    /* Create renderer */
    app->renderer = SDL_CreateRenderer(
        app->window,
        -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );
    
    if (!app->renderer) {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(app->window);
        SDL_Quit();
        free(app);
        return NULL;
    }
    
    /* Create terminal */
    app->terminal = terminal_create(app->renderer);
    if (!app->terminal) {
        fprintf(stderr, "Failed to create terminal\n");
        SDL_DestroyRenderer(app->renderer);
        SDL_DestroyWindow(app->window);
        SDL_Quit();
        free(app);
        return NULL;
    }
    
    /* Create debug display */
    app->debug = display_create();
    if (!app->debug) {
        fprintf(stderr, "Failed to create debug display\n");
        terminal_destroy(app->terminal);
        SDL_DestroyRenderer(app->renderer);
        SDL_DestroyWindow(app->window);
        SDL_Quit();
        free(app);
        return NULL;
    }
    
    /* Allocate test memory (64K words = 192KB) */
    app->test_memory_size = 64 * 1024 * 3;
    app->test_memory = (uint8_t *)calloc(1, app->test_memory_size);
    
    app->running = true;
    app->paused = false;
    app->emu_socket = -1;
    app->emu_connected = false;
    
    /* Enable text input for terminal */
    SDL_StartTextInput();
    
    return app;
}

/*
 * Destroy application
 */
static void app_destroy(App *app)
{
    if (!app) return;
    
    SDL_StopTextInput();
    
    if (app->test_memory) free(app->test_memory);
    if (app->debug) display_destroy(app->debug);
    if (app->terminal) terminal_destroy(app->terminal);
    if (app->renderer) SDL_DestroyRenderer(app->renderer);
    if (app->window) SDL_DestroyWindow(app->window);
    
    SDL_Quit();
    free(app);
}

/*
 * Handle SDL events
 */
static void app_handle_events(App *app)
{
    SDL_Event event;
    
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_QUIT:
                app->running = false;
                break;
                
            case SDL_KEYDOWN:
                /* Global key handling */
                if (event.key.keysym.sym == SDLK_F1) {
                    /* Toggle pause */
                    app->paused = !app->paused;
                } else if (event.key.keysym.sym == SDLK_F2) {
                    /* Step (when paused) */
                    /* Would send step command to emulator */
                } else if (event.key.keysym.sym == SDLK_F5) {
                    /* Run/Continue */
                    app->paused = false;
                } else if (event.key.keysym.sym == SDLK_F10) {
                    /* Toggle octal/hex display */
                    app->debug->show_octal = !app->debug->show_octal;
                } else {
                    /* Pass to terminal */
                    terminal_handle_key(app->terminal, 
                                       event.key.keysym.sym,
                                       event.key.keysym.mod);
                }
                break;
                
            case SDL_TEXTINPUT:
                terminal_handle_text(app->terminal, event.text.text);
                break;
                
            case SDL_MOUSEBUTTONDOWN:
                if (event.button.button == SDL_BUTTON_LEFT) {
                    int x = event.button.x;
                    int y = event.button.y;
                    
                    /* Check if click is in debug area */
                    if (y >= DEBUG_Y) {
                        display_handle_click(app->debug, 
                                            x - DEBUG_X, 
                                            y - DEBUG_Y);
                    }
                }
                break;
                
            case SDL_WINDOWEVENT:
                if (event.window.event == SDL_WINDOWEVENT_RESIZED) {
                    /* Handle window resize */
                }
                break;
        }
    }
}

/*
 * Update application state
 */
static void app_update(App *app)
{
    uint32_t ticks = SDL_GetTicks();
    
    /* Update terminal (cursor blink, etc) */
    terminal_update(app->terminal, ticks);
    
    /* Process any pending terminal input */
    while (terminal_input_available(app->terminal)) {
        int ch = terminal_getchar(app->terminal);
        if (ch >= 0) {
            /* Would send to emulator here */
            /* For now, just echo back */
            if (!app->terminal->local_echo) {
                terminal_putchar(app->terminal, (uint8_t)ch);
            }
        }
    }
    
    /* Update debug display with emulator state */
    /* For now, just simulate some activity */
    static uint32_t last_update = 0;
    if (ticks - last_update > 100) {
        /* Simulate processor activity */
        for (int i = 0; i < NUM_PROCESSORS; i++) {
            app->debug->procs[i].pc = (app->debug->procs[i].pc + 1) & 0x3FFFF;
            app->debug->procs[i].running = (i < 2) && !app->paused;
        }
        
        /* Update panel lights */
        app->debug->data_lights = app->debug->procs[0].pc;
        app->debug->addr_lights = app->debug->procs[0].pc;
        
        last_update = ticks;
    }
}

/*
 * Render application
 */
static void app_render(App *app)
{
    /* Clear screen */
    SDL_SetRenderDrawColor(app->renderer, 16, 16, 24, 255);
    SDL_RenderClear(app->renderer);
    
    /* Render terminal */
    terminal_render(app->terminal, app->renderer, TERMINAL_X, TERMINAL_Y);
    
    /* Render debug display */
    display_render(app->debug, app->renderer, 
                  DEBUG_X, DEBUG_Y, DEBUG_WIDTH, DEBUG_HEIGHT);
    
    /* Render status bar */
    SDL_Rect status_bar = {0, WINDOW_HEIGHT - 25, WINDOW_WIDTH, 25};
    SDL_SetRenderDrawColor(app->renderer, 32, 32, 48, 255);
    SDL_RenderFillRect(app->renderer, &status_bar);
    
    /* Status indicator */
    SDL_Rect status_led = {10, WINDOW_HEIGHT - 18, 10, 10};
    if (app->paused) {
        SDL_SetRenderDrawColor(app->renderer, 255, 255, 0, 255);  /* Yellow - paused */
    } else if (app->emu_connected) {
        SDL_SetRenderDrawColor(app->renderer, 0, 255, 0, 255);    /* Green - running */
    } else {
        SDL_SetRenderDrawColor(app->renderer, 255, 0, 0, 255);    /* Red - disconnected */
    }
    SDL_RenderFillRect(app->renderer, &status_led);
    
    /* Present */
    SDL_RenderPresent(app->renderer);
}

/*
 * Print startup banner to terminal
 */
static void app_print_banner(App *app)
{
    terminal_puts(app->terminal, "\r\n");
    terminal_puts(app->terminal, "  ____   ____ ____      ____   ___   ___  \r\n");
    terminal_puts(app->terminal, " | __ ) / ___/ ___|    | ___| / _ \\ / _ \\ \r\n");
    terminal_puts(app->terminal, " |  _ \\| |  | |   _____| |_  | | | | | | |\r\n");
    terminal_puts(app->terminal, " | |_) | |__| |__|_____|  _| | |_| | |_| |\r\n");
    terminal_puts(app->terminal, " |____/ \\____\\____|    |_|    \\___/ \\___/ \r\n");
    terminal_puts(app->terminal, "\r\n");
    terminal_puts(app->terminal, " BCC-500 Frontend v0.1\r\n");
    terminal_puts(app->terminal, " Berkeley Computer Corporation Emulator\r\n");
    terminal_puts(app->terminal, "\r\n");
    terminal_puts(app->terminal, " F1=Pause  F5=Run  F10=Oct/Hex\r\n");
    terminal_puts(app->terminal, "\r\n");
    terminal_puts(app->terminal, " [No emulator connected - standalone mode]\r\n");
    terminal_puts(app->terminal, "\r\n> ");
}

/*
 * Main entry point
 */
int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;
    
    printf("BCC-500 Frontend starting...\n");
    
    App *app = app_create();
    if (!app) {
        return 1;
    }
    
    /* Print welcome banner */
    app_print_banner(app);
    
    /* Main loop */
    while (app->running) {
        app_handle_events(app);
        app_update(app);
        app_render(app);
        
        /* Cap frame rate */
        SDL_Delay(16);  /* ~60 FPS */
    }
    
    printf("BCC-500 Frontend shutting down...\n");
    app_destroy(app);
    
    return 0;
}
