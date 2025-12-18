# BCC-500 Toolkit

A collection of tools for working with BCC-500 computer data and developing emulation support.

## Overview

The BCC-500 was a pioneering timesharing computer built by Berkeley Computer Corporation in the late 1960s. After BCC went bankrupt in 1971, the prototype was sold to the University of Hawaii where it ran until 1980 as an ARPANET host and the hub of the ALOHA network (which inspired Ethernet).

This toolkit provides:

1. **Python Tools** - Disassemblers, tape parsers, and analysis utilities
2. **SDL2 Frontend** - A visual terminal emulator and debugger interface
3. **Documentation** - Architecture notes and reverse engineering findings

## Architecture Quick Reference

- **Processors**: 6 independent microcoded processors with shared memory
  - 2 "Task Processors" (TP) for user code
  - 4 system processors for OS functions
- **Word size**: 24-bit
- **Address space**: 18-bit (256K words)
- **Instruction sets**:
  - Native BCC-500: 6-bit opcode + 18-bit address
  - SDS 940 compatible subset

## Project Structure

```
bcc500-toolkit/
├── python/
│   ├── bcc500/
│   │   ├── __init__.py
│   │   ├── disasm.py        # Disassembler for native instructions
│   │   ├── disasm_940.py    # Disassembler for 940 instructions  
│   │   ├── tape.py          # Tape image parser
│   │   ├── memory.py        # Memory/word utilities
│   │   └── microcode.py     # Microcode analysis tools
│   ├── tools/
│   │   ├── dump_tape.py     # Dump tape contents
│   │   ├── disassemble.py   # CLI disassembler
│   │   └── analyze.py       # File analysis tool
│   └── tests/
├── sdl2_frontend/
│   ├── src/
│   │   ├── main.c
│   │   ├── terminal.c       # Teletype emulation
│   │   ├── terminal.h
│   │   ├── display.c        # Panel/debug display
│   │   └── display.h
│   ├── Makefile
│   └── README.md
└── docs/
    ├── architecture.md
    ├── instruction_set.md
    └── resources.md
```

## Getting Started

### Python Tools

```bash
cd python
pip install -e .

# Disassemble a binary file
python tools/disassemble.py input.bin

# Parse tape image
python tools/dump_tape.py bcc500Proof.tap
```

### SDL2 Frontend

```bash
cd sdl2_frontend
make
./bcc500_frontend
```

## Resources

- [Original BCC-500 repo](https://github.com/larsbrinkhoff/bcc-500)
- [Bitsavers BCC documentation](http://bitsavers.org/pdf/bcc/)
- [Bitsavers Hawaii/Aloha docs](http://bitsavers.org/pdf/univOfHawaii/Aloha_BCC-500/)
- [Computer History Wiki](http://gunkies.org/wiki/BCC_500)
- [Butler Lampson's BCC-500 Notes](http://bwlampson.site/06a-BCC500Notes/06a-BCC500Notes.pdf)

## Contributing

This is a companion project to Lars Brinkhoff's BCC-500 work. Contributions welcome!

## License

MIT License - See LICENSE file
