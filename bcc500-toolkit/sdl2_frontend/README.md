# BCC-500 SDL2 Frontend

A visual interface for the BCC-500 emulator, providing:

- **Terminal Emulation**: Teletype-style terminal with BCC-500 character encoding
- **Processor Status**: Real-time display of all 6 processor states
- **Debug Panel**: Memory viewer, breakpoints, single-stepping
- **Front Panel**: Simulated panel lights showing registers and status

## Building

### Dependencies

Ubuntu/Debian:
```bash
sudo apt-get install libsdl2-dev libsdl2-ttf-dev
```

Fedora:
```bash
sudo dnf install SDL2-devel SDL2_ttf-devel
```

macOS (Homebrew):
```bash
brew install sdl2 sdl2_ttf
```

### Compile

```bash
make
```

### Run

```bash
./bcc500_frontend
```

Or:
```bash
make run
```

## Usage

### Keyboard Shortcuts

| Key | Function |
|-----|----------|
| F1 | Pause/Resume emulation |
| F2 | Single step (when paused) |
| F5 | Run/Continue |
| F10 | Toggle octal/hexadecimal display |
| Ctrl+C | Send interrupt to emulator |
| Ctrl+D | Send EOF to emulator |
| Ctrl+L | Clear terminal screen |

### Terminal

The terminal emulates an ASR-33 Teletype with:
- 80 columns x 24 rows
- BCC-500 character encoding (shifted ASCII)
- Local echo (toggleable)
- Cursor blinking

### Debug Display

The debug panel shows:
- All 6 processors (2 Task Processors + 4 System Processors)
- Running/halted/waiting status for each
- Register contents (A, B, X, PC, SP)
- Front panel lights (24-bit data, 18-bit address)

## Architecture Notes

The BCC-500 had an unusual architecture:
- **6 processors** sharing memory
- **Task Processors (TP0, TP1)**: Run user code
- **System Processors (SP0-SP3)**: Handle OS functions
  - File system
  - Memory management  
  - I/O
  - Scheduling

Each processor is microcoded and can run either:
- Native BCC-500 instructions (optimized for SPL language)
- SDS 940 compatible instructions (for Berkeley TSS compatibility)

## Future Enhancements

- [ ] Socket connection to SIMH-based emulator
- [ ] Memory editing
- [ ] Disassembly view
- [ ] Breakpoint management UI
- [ ] Tape loading interface
- [ ] Full font rendering with SDL2_ttf
- [ ] Configuration file support
- [ ] Multiple terminal windows

## Files

```
sdl2_frontend/
├── Makefile
├── README.md
└── src/
    ├── main.c          # Application entry point and main loop
    ├── terminal.c      # Terminal emulation
    ├── terminal.h
    ├── display.c       # Debug/status display
    └── display.h
```

## License

MIT License
