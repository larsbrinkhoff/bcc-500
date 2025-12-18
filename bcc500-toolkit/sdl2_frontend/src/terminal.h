/*
 * BCC-500 Terminal Emulator
 * 
 * Emulates a teletype terminal as used with the BCC-500.
 * The BCC-500 used ASR-33 Teletypes and similar terminals.
 */

#ifndef TERMINAL_H
#define TERMINAL_H

#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdint.h>

/* Terminal dimensions */
#define TERM_COLS 80
#define TERM_ROWS 24
#define TERM_CHAR_WIDTH 8
#define TERM_CHAR_HEIGHT 16

/* Character attributes */
#define ATTR_NORMAL    0x00
#define ATTR_BOLD      0x01
#define ATTR_UNDERLINE 0x02
#define ATTR_REVERSE   0x04
#define ATTR_BLINK     0x08

/* Terminal character cell */
typedef struct {
    uint8_t ch;         /* Character code (BCC encoding) */
    uint8_t attr;       /* Display attributes */
} TermCell;

/* Terminal state */
typedef struct {
    TermCell screen[TERM_ROWS][TERM_COLS];
    int cursor_x;
    int cursor_y;
    bool cursor_visible;
    bool cursor_blink_state;
    uint32_t cursor_blink_time;
    
    /* Input buffer for characters to send to emulator */
    uint8_t input_buffer[256];
    int input_head;
    int input_tail;
    
    /* Output buffer for characters from emulator */
    uint8_t output_buffer[4096];
    int output_head;
    int output_tail;
    
    /* Display settings */
    SDL_Color fg_color;
    SDL_Color bg_color;
    bool local_echo;
    
    /* Font rendering */
    SDL_Texture *font_texture;
    int font_char_width;
    int font_char_height;
} Terminal;

/* Initialize terminal */
Terminal *terminal_create(SDL_Renderer *renderer);

/* Destroy terminal */
void terminal_destroy(Terminal *term);

/* Clear screen */
void terminal_clear(Terminal *term);

/* Write a character to the terminal (from emulator) */
void terminal_putchar(Terminal *term, uint8_t ch);

/* Write a string to the terminal */
void terminal_puts(Terminal *term, const char *str);

/* Read a character from input buffer (for emulator) */
int terminal_getchar(Terminal *term);

/* Check if input is available */
bool terminal_input_available(Terminal *term);

/* Handle keyboard input */
void terminal_handle_key(Terminal *term, SDL_Keycode key, uint16_t mod);

/* Handle text input */
void terminal_handle_text(Terminal *term, const char *text);

/* Render terminal to screen */
void terminal_render(Terminal *term, SDL_Renderer *renderer, int x, int y);

/* Update terminal state (cursor blink, etc) */
void terminal_update(Terminal *term, uint32_t ticks);

/* Scroll terminal up one line */
void terminal_scroll(Terminal *term);

/* Move cursor */
void terminal_set_cursor(Terminal *term, int x, int y);

/* Convert BCC character code to displayable character */
char bcc_to_ascii(uint8_t bcc);

/* Convert ASCII to BCC character code */
uint8_t ascii_to_bcc(char ch);

#endif /* TERMINAL_H */
