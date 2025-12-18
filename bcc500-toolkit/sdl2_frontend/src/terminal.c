/*
 * BCC-500 Terminal Emulator Implementation
 */

#include "terminal.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Cursor blink rate in milliseconds */
#define CURSOR_BLINK_RATE 500

/* Built-in 8x16 bitmap font (simplified - just ASCII printable range) */
/* In a real implementation, you'd load a proper font file */
static const uint8_t builtin_font[128][16] = {
    /* This would contain bitmap data for each character */
    /* For now, we'll use SDL_ttf or generate procedurally */
};

/*
 * Convert BCC-500 character code to ASCII
 * BCC encoding: codes 000-137 map to ASCII 040-177 (space to DEL)
 *               codes 140-177 map to ASCII 000-037 (control chars)
 */
char bcc_to_ascii(uint8_t bcc)
{
    if (bcc <= 0137) {  /* 0-95 octal */
        return (char)(bcc + 040);  /* Add 32 */
    } else if (bcc <= 0177) {  /* 96-127 octal */
        return (char)(bcc - 0140);  /* Control characters */
    }
    return (char)bcc;  /* High bit set - pass through */
}

/*
 * Convert ASCII to BCC-500 character code
 */
uint8_t ascii_to_bcc(char ch)
{
    uint8_t code = (uint8_t)ch;
    if (code >= 040 && code <= 0177) {  /* Printable ASCII */
        return code - 040;
    } else if (code < 040) {  /* Control characters */
        return code + 0140;
    }
    return code;
}

/*
 * Create and initialize terminal
 */
Terminal *terminal_create(SDL_Renderer *renderer)
{
    Terminal *term = (Terminal *)calloc(1, sizeof(Terminal));
    if (!term) return NULL;
    
    /* Set default colors (green on black, classic terminal style) */
    term->fg_color = (SDL_Color){0, 255, 0, 255};      /* Green */
    term->bg_color = (SDL_Color){0, 0, 0, 255};        /* Black */
    
    term->cursor_visible = true;
    term->cursor_blink_state = true;
    term->local_echo = true;
    
    term->font_char_width = TERM_CHAR_WIDTH;
    term->font_char_height = TERM_CHAR_HEIGHT;
    
    /* Clear screen */
    terminal_clear(term);
    
    /* Create font texture (simplified - would normally load a font) */
    term->font_texture = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_RGBA8888,
        SDL_TEXTUREACCESS_TARGET,
        128 * TERM_CHAR_WIDTH,
        TERM_CHAR_HEIGHT
    );
    
    if (term->font_texture) {
        SDL_SetTextureBlendMode(term->font_texture, SDL_BLENDMODE_BLEND);
    }
    
    return term;
}

/*
 * Destroy terminal
 */
void terminal_destroy(Terminal *term)
{
    if (!term) return;
    
    if (term->font_texture) {
        SDL_DestroyTexture(term->font_texture);
    }
    
    free(term);
}

/*
 * Clear terminal screen
 */
void terminal_clear(Terminal *term)
{
    for (int y = 0; y < TERM_ROWS; y++) {
        for (int x = 0; x < TERM_COLS; x++) {
            term->screen[y][x].ch = ' ';
            term->screen[y][x].attr = ATTR_NORMAL;
        }
    }
    term->cursor_x = 0;
    term->cursor_y = 0;
}

/*
 * Scroll terminal up one line
 */
void terminal_scroll(Terminal *term)
{
    /* Move all lines up */
    for (int y = 0; y < TERM_ROWS - 1; y++) {
        memcpy(term->screen[y], term->screen[y + 1], sizeof(term->screen[0]));
    }
    
    /* Clear bottom line */
    for (int x = 0; x < TERM_COLS; x++) {
        term->screen[TERM_ROWS - 1][x].ch = ' ';
        term->screen[TERM_ROWS - 1][x].attr = ATTR_NORMAL;
    }
}

/*
 * Set cursor position
 */
void terminal_set_cursor(Terminal *term, int x, int y)
{
    if (x >= 0 && x < TERM_COLS) term->cursor_x = x;
    if (y >= 0 && y < TERM_ROWS) term->cursor_y = y;
}

/*
 * Write a character to terminal display
 */
void terminal_putchar(Terminal *term, uint8_t ch)
{
    char ascii = bcc_to_ascii(ch);
    
    switch (ascii) {
        case '\r':  /* Carriage return */
            term->cursor_x = 0;
            break;
            
        case '\n':  /* Line feed */
            term->cursor_y++;
            if (term->cursor_y >= TERM_ROWS) {
                terminal_scroll(term);
                term->cursor_y = TERM_ROWS - 1;
            }
            break;
            
        case '\b':  /* Backspace */
            if (term->cursor_x > 0) {
                term->cursor_x--;
            }
            break;
            
        case '\t':  /* Tab */
            term->cursor_x = (term->cursor_x + 8) & ~7;
            if (term->cursor_x >= TERM_COLS) {
                term->cursor_x = TERM_COLS - 1;
            }
            break;
            
        case '\007':  /* Bell */
            /* Could play a sound here */
            break;
            
        case '\014':  /* Form feed - clear screen */
            terminal_clear(term);
            break;
            
        default:
            if (isprint((unsigned char)ascii) || ascii == ' ') {
                term->screen[term->cursor_y][term->cursor_x].ch = ascii;
                term->screen[term->cursor_y][term->cursor_x].attr = ATTR_NORMAL;
                
                term->cursor_x++;
                if (term->cursor_x >= TERM_COLS) {
                    term->cursor_x = 0;
                    term->cursor_y++;
                    if (term->cursor_y >= TERM_ROWS) {
                        terminal_scroll(term);
                        term->cursor_y = TERM_ROWS - 1;
                    }
                }
            }
            break;
    }
}

/*
 * Write a string to terminal
 */
void terminal_puts(Terminal *term, const char *str)
{
    while (*str) {
        terminal_putchar(term, ascii_to_bcc(*str));
        str++;
    }
}

/*
 * Get character from input buffer
 */
int terminal_getchar(Terminal *term)
{
    if (term->input_head == term->input_tail) {
        return -1;  /* No input available */
    }
    
    uint8_t ch = term->input_buffer[term->input_tail];
    term->input_tail = (term->input_tail + 1) % sizeof(term->input_buffer);
    return ch;
}

/*
 * Check if input is available
 */
bool terminal_input_available(Terminal *term)
{
    return term->input_head != term->input_tail;
}

/*
 * Add character to input buffer
 */
static void terminal_add_input(Terminal *term, uint8_t ch)
{
    int next = (term->input_head + 1) % sizeof(term->input_buffer);
    if (next != term->input_tail) {  /* Buffer not full */
        term->input_buffer[term->input_head] = ch;
        term->input_head = next;
    }
    
    /* Local echo */
    if (term->local_echo) {
        terminal_putchar(term, ch);
    }
}

/*
 * Handle keyboard input
 */
void terminal_handle_key(Terminal *term, SDL_Keycode key, uint16_t mod)
{
    uint8_t ch = 0;
    
    switch (key) {
        case SDLK_RETURN:
        case SDLK_KP_ENTER:
            terminal_add_input(term, ascii_to_bcc('\r'));
            terminal_add_input(term, ascii_to_bcc('\n'));
            break;
            
        case SDLK_BACKSPACE:
            terminal_add_input(term, ascii_to_bcc('\b'));
            break;
            
        case SDLK_TAB:
            terminal_add_input(term, ascii_to_bcc('\t'));
            break;
            
        case SDLK_ESCAPE:
            terminal_add_input(term, ascii_to_bcc('\033'));
            break;
            
        /* Control key combinations */
        case SDLK_c:
            if (mod & KMOD_CTRL) {
                terminal_add_input(term, ascii_to_bcc('\003'));  /* Ctrl-C */
            }
            break;
            
        case SDLK_d:
            if (mod & KMOD_CTRL) {
                terminal_add_input(term, ascii_to_bcc('\004'));  /* Ctrl-D (EOF) */
            }
            break;
            
        case SDLK_l:
            if (mod & KMOD_CTRL) {
                terminal_clear(term);  /* Ctrl-L clear screen */
            }
            break;
            
        default:
            /* Regular keys handled by text input */
            break;
    }
}

/*
 * Handle text input (from SDL_TEXTINPUT events)
 */
void terminal_handle_text(Terminal *term, const char *text)
{
    while (*text) {
        terminal_add_input(term, ascii_to_bcc(*text));
        text++;
    }
}

/*
 * Update terminal state
 */
void terminal_update(Terminal *term, uint32_t ticks)
{
    /* Cursor blink */
    if (ticks - term->cursor_blink_time >= CURSOR_BLINK_RATE) {
        term->cursor_blink_state = !term->cursor_blink_state;
        term->cursor_blink_time = ticks;
    }
}

/*
 * Render terminal to screen
 */
void terminal_render(Terminal *term, SDL_Renderer *renderer, int x, int y)
{
    /* Background */
    SDL_Rect bg_rect = {
        x, y,
        TERM_COLS * term->font_char_width,
        TERM_ROWS * term->font_char_height
    };
    SDL_SetRenderDrawColor(renderer, 
        term->bg_color.r, term->bg_color.g, 
        term->bg_color.b, term->bg_color.a);
    SDL_RenderFillRect(renderer, &bg_rect);
    
    /* Render each character */
    SDL_SetRenderDrawColor(renderer,
        term->fg_color.r, term->fg_color.g,
        term->fg_color.b, term->fg_color.a);
    
    for (int row = 0; row < TERM_ROWS; row++) {
        for (int col = 0; col < TERM_COLS; col++) {
            char ch = term->screen[row][col].ch;
            
            if (ch > ' ' && ch < 127) {
                /* Draw character */
                /* In a real implementation, this would use the font texture */
                /* For now, we'll just draw a simple representation */
                SDL_Rect char_rect = {
                    x + col * term->font_char_width + 1,
                    y + row * term->font_char_height + 2,
                    term->font_char_width - 2,
                    term->font_char_height - 4
                };
                
                /* Simple placeholder - would normally blit from font texture */
                if (ch != ' ') {
                    /* Draw a small rectangle as placeholder for character */
                    SDL_RenderDrawRect(renderer, &char_rect);
                }
            }
        }
    }
    
    /* Draw cursor */
    if (term->cursor_visible && term->cursor_blink_state) {
        SDL_Rect cursor_rect = {
            x + term->cursor_x * term->font_char_width,
            y + term->cursor_y * term->font_char_height,
            term->font_char_width,
            term->font_char_height
        };
        
        /* Invert colors for cursor */
        SDL_SetRenderDrawColor(renderer,
            term->fg_color.r, term->fg_color.g,
            term->fg_color.b, 128);
        SDL_RenderFillRect(renderer, &cursor_rect);
    }
    
    /* Border */
    SDL_SetRenderDrawColor(renderer, 64, 64, 64, 255);
    SDL_RenderDrawRect(renderer, &bg_rect);
}
