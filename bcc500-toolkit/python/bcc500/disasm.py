"""
BCC-500 Native Instruction Set Disassembler

The BCC-500 native instruction format:
- Bits 23-18: 6-bit opcode
- Bits 17-0: 18-bit address/operand field

Note: This is based on available documentation and may need refinement
as more details are discovered from the preserved software.
"""

from typing import Optional, Tuple, Dict
from dataclasses import dataclass
from enum import IntEnum

from .memory import Word, ADDRESS_MASK


class AddrMode(IntEnum):
    """Addressing modes."""
    DIRECT = 0
    INDIRECT = 1
    INDEXED = 2
    INDIRECT_INDEXED = 3


@dataclass
class Instruction:
    """Decoded instruction."""
    word: Word
    mnemonic: str
    operand: int
    addr_mode: AddrMode
    comment: str = ""
    
    def __str__(self) -> str:
        # Format operand based on addressing mode
        if self.addr_mode == AddrMode.INDIRECT:
            operand_str = f"@{self.operand:06o}"
        elif self.addr_mode == AddrMode.INDEXED:
            operand_str = f"{self.operand:06o},X"
        elif self.addr_mode == AddrMode.INDIRECT_INDEXED:
            operand_str = f"@{self.operand:06o},X"
        else:
            operand_str = f"{self.operand:06o}"
        
        result = f"{self.mnemonic:6s} {operand_str}"
        if self.comment:
            result += f"  ; {self.comment}"
        return result


# BCC-500 Native Instruction Set
# Opcode -> (mnemonic, description, has_address)
# Based on "The BCC 500 Computing System: An Introduction and Overview"
OPCODES: Dict[int, Tuple[str, str, bool]] = {
    # Load/Store operations
    0o00: ("LDA",  "Load A register", True),
    0o01: ("LDB",  "Load B register", True),
    0o02: ("LDX",  "Load X register", True),
    0o03: ("STA",  "Store A register", True),
    0o04: ("STB",  "Store B register", True),
    0o05: ("STX",  "Store X register", True),
    
    # Arithmetic operations
    0o06: ("ADD",  "Add to A", True),
    0o07: ("SUB",  "Subtract from A", True),
    0o10: ("MUL",  "Multiply", True),
    0o11: ("DIV",  "Divide", True),
    0o12: ("AND",  "Logical AND", True),
    0o13: ("OR",   "Logical OR", True),
    0o14: ("XOR",  "Logical XOR", True),
    
    # Compare operations
    0o15: ("CMP",  "Compare A", True),
    0o16: ("CPB",  "Compare B", True),
    
    # Jump operations
    0o20: ("JMP",  "Unconditional jump", True),
    0o21: ("JSR",  "Jump to subroutine", True),
    0o22: ("RET",  "Return from subroutine", False),
    0o23: ("JEQ",  "Jump if equal", True),
    0o24: ("JNE",  "Jump if not equal", True),
    0o25: ("JLT",  "Jump if less than", True),
    0o26: ("JGE",  "Jump if greater or equal", True),
    0o27: ("JGT",  "Jump if greater than", True),
    0o30: ("JLE",  "Jump if less or equal", True),
    0o31: ("JOV",  "Jump on overflow", True),
    0o32: ("JNO",  "Jump no overflow", True),
    
    # Shift operations
    0o33: ("SHL",  "Shift left", True),
    0o34: ("SHR",  "Shift right", True),
    0o35: ("ROL",  "Rotate left", True),
    0o36: ("ROR",  "Rotate right", True),
    
    # Stack operations
    0o40: ("PSH",  "Push to stack", True),
    0o41: ("POP",  "Pop from stack", True),
    
    # I/O operations
    0o50: ("INP",  "Input", True),
    0o51: ("OUT",  "Output", True),
    0o52: ("IOC",  "I/O control", True),
    
    # System operations
    0o60: ("SYS",  "System call (SYSPOP)", True),
    0o61: ("HLT",  "Halt", False),
    0o62: ("NOP",  "No operation", False),
    0o63: ("EI",   "Enable interrupts", False),
    0o64: ("DI",   "Disable interrupts", False),
    
    # Memory operations
    0o70: ("MVW",  "Move words", True),
    0o71: ("CLR",  "Clear memory", True),
    0o72: ("CMP",  "Compare memory", True),
}

# System call (SYSPOP) codes - these are operating system services
SYSPOP_CODES: Dict[int, str] = {
    0o001: "EXIT",      # Exit process
    0o002: "FORK",      # Create new process
    0o003: "READ",      # Read from file
    0o004: "WRITE",     # Write to file
    0o005: "OPEN",      # Open file
    0o006: "CLOSE",     # Close file
    0o007: "WAIT",      # Wait for process
    0o010: "CREATE",    # Create file
    0o011: "DELETE",    # Delete file
    0o012: "SEEK",      # Seek in file
    0o013: "GETTIME",   # Get system time
    0o014: "SLEEP",     # Sleep for interval
    # More to be discovered from the preserved software
}


class Disassembler:
    """BCC-500 instruction disassembler."""
    
    def __init__(self):
        self.labels: Dict[int, str] = {}
        self.comments: Dict[int, str] = {}
    
    def add_label(self, addr: int, name: str):
        """Add a symbolic label for an address."""
        self.labels[addr] = name
    
    def add_comment(self, addr: int, comment: str):
        """Add a comment for an address."""
        self.comments[addr] = comment
    
    def decode(self, word: Word) -> Instruction:
        """Decode a single instruction word."""
        opcode = word.opcode
        operand = word.address
        
        # Determine addressing mode from high bits of address field
        # Bit 17: indirect flag
        # This is approximate - needs verification
        indirect = bool(operand & (1 << 17))
        operand_addr = operand & 0o177777  # Mask off mode bits
        
        if indirect:
            addr_mode = AddrMode.INDIRECT
        else:
            addr_mode = AddrMode.DIRECT
        
        # Look up opcode
        if opcode in OPCODES:
            mnemonic, desc, has_addr = OPCODES[opcode]
            comment = desc
        else:
            mnemonic = f"???{opcode:02o}"
            comment = "Unknown opcode"
        
        # Special handling for SYS (SYSPOP) instructions
        if mnemonic == "SYS" and operand_addr in SYSPOP_CODES:
            comment = f"SYSPOP: {SYSPOP_CODES[operand_addr]}"
        
        # Check for label at operand address
        if operand_addr in self.labels:
            comment = f"-> {self.labels[operand_addr]}"
        
        return Instruction(
            word=word,
            mnemonic=mnemonic,
            operand=operand_addr,
            addr_mode=addr_mode,
            comment=comment
        )
    
    def disassemble(self, words: list, start_addr: int = 0) -> str:
        """Disassemble a list of words."""
        lines = []
        
        for i, word in enumerate(words):
            addr = start_addr + i
            inst = self.decode(word)
            
            # Add label if present
            if addr in self.labels:
                lines.append(f"{self.labels[addr]}:")
            
            # Format: address: octal_word  mnemonic operand  ; comment
            line = f"{addr:06o}: {word.to_octal()}  {inst}"
            
            # Add user comment if present
            if addr in self.comments:
                line += f" [{self.comments[addr]}]"
            
            lines.append(line)
        
        return '\n'.join(lines)


def disassemble_bytes(data: bytes, start_addr: int = 0) -> str:
    """Convenience function to disassemble raw bytes."""
    from .memory import read_words_from_bytes
    words = read_words_from_bytes(data)
    disasm = Disassembler()
    return disasm.disassemble(words, start_addr)


if __name__ == "__main__":
    # Test with some sample instructions
    from .memory import Word
    
    test_words = [
        Word(0o00_123456),  # LDA 123456
        Word(0o03_123457),  # STA 123457
        Word(0o06_000001),  # ADD 1
        Word(0o20_123456),  # JMP 123456
        Word(0o60_000001),  # SYS 1 (EXIT)
        Word(0o61_000000),  # HLT
    ]
    
    disasm = Disassembler()
    disasm.add_label(0o123456, "DATA")
    print(disasm.disassemble(test_words, 0o1000))
