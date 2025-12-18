# BCC-500 Architecture Notes

This document summarizes the BCC-500 architecture based on available documentation.

## Overview

The BCC-500 was designed by Berkeley Computer Corporation (1969-1971) as an
advanced timesharing system capable of supporting 500 simultaneous users.
The design evolved from Project Genie at UC Berkeley.

## Processor Organization

The system contains **6 independent microcoded processors** sharing memory:

### Task Processors (TP0, TP1)
- Execute user programs
- Have expanded hardware capabilities
- Can run both native BCC-500 and SDS 940 instruction sets

### System Processors (SP0-SP3)
Each handles a specific OS function:
- **SP0**: File system operations
- **SP1**: Memory management
- **SP2**: I/O handling
- **SP3**: Process scheduling

## Word Format

- **Word size**: 24 bits
- **Address space**: 18 bits (256K words)
- **Character size**: 8 bits (3 characters per word)

### Native Instruction Format
```
+--------+------------------+
| Opcode |     Address      |
+--------+------------------+
  6 bits      18 bits
```

### Character Encoding
BCC-500 uses a shifted ASCII encoding:
- Codes 000-137 (octal) → ASCII 040-177 (printable)
- Codes 140-177 (octal) → ASCII 000-037 (control chars)

This means:
- Space (ASCII 32) = BCC 0
- 'A' (ASCII 65) = BCC 33
- etc.

## Memory Organization

- Shared memory accessible by all 6 processors
- Memory protection via capability system
- Virtual memory support

## Instruction Sets

### Native BCC-500
Optimized for the SPL (System Programming Language):
- Register-based operations (A, B, X registers)
- Stack operations
- System calls (SYSPOP)

### SDS 940 Compatible
Subset for running Berkeley TSS software:
- Similar register model
- Compatible addressing modes
- SYSPOP interface for system services

## I/O System

- Front-end processor (originally IBM 360/30, later HP 2100A)
- ARPANET connection via PDP-11/10
- ALOHA network hub (wireless packet radio)

## Key Documents

1. "The BCC 500 Computing System: An Introduction and Overview"
2. "Design Features of the BCC 500 CPU" (R-1, Rev Mar74)
3. Butler Lampson's "Some Remarks on a Large New Time-Sharing System"
4. "Dynamic Protection Structures"

## Resources

- Bitsavers: http://bitsavers.org/pdf/bcc/
- University of Hawaii docs: http://bitsavers.org/pdf/univOfHawaii/Aloha_BCC-500/
- Computer History Wiki: http://gunkies.org/wiki/BCC_500

## Preservation Status

- One tape image from 1979 preserved (bcc500Proof.tap)
- Contains OS, compilers, utilities
- Source code for many components
- Microcode assembler source available

## Emulation Challenges

1. **Multi-processor**: Need to simulate 6 concurrent processors
2. **Microcode**: Native instructions implemented in microcode
3. **Dual instruction sets**: Both BCC and 940 modes
4. **Shared memory**: Synchronization between processors
5. **Limited documentation**: Some details must be reverse-engineered

## Related Systems

- **SDS 930**: Base hardware for Project Genie
- **SDS 940**: Commercial version of Genie modifications
- **TENEX**: PDP-10 OS heavily influenced by 940/BCC designs
- **TOPS-20**: Evolution of TENEX
