"""
SDS 940 Instruction Set Disassembler

The BCC-500 implemented a subset of the SDS 940 instruction set for
compatibility with Berkeley Timesharing System software.

SDS 940 instruction format:
- 24-bit word
- Various formats depending on instruction type

Based on SDS 940 Technical Manual and SIMH sds_cpu.c
"""

from typing import Optional, Tuple, Dict, List
from dataclasses import dataclass
from enum import IntEnum

from .memory import Word


class SDS940Opcode(IntEnum):
    """SDS 940 major opcode groups."""
    # Memory reference instructions (opcodes 00-37)
    HLT = 0o00
    BRU = 0o01   # Branch unconditional
    BRX = 0o02   # Branch and index
    BRM = 0o03   # Branch and mark
    # ... more branch instructions
    
    # Register instructions
    LDA = 0o20   # Load A
    LDB = 0o21   # Load B
    STA = 0o22   # Store A
    STB = 0o23   # Store B
    EAX = 0o24   # Exchange A and X
    
    # I/O instructions (opcodes 70-77)
    INP = 0o70
    OUT = 0o71
    EOM = 0o72
    SKS = 0o73


@dataclass
class SDS940Instruction:
    """Decoded SDS 940 instruction."""
    word: Word
    mnemonic: str
    operand: Optional[int]
    indirect: bool
    index_reg: int  # 0=none, 1=X, 2=B, 3=X+B
    comment: str = ""
    
    def __str__(self) -> str:
        parts = [f"{self.mnemonic:6s}"]
        
        if self.operand is not None:
            if self.indirect:
                parts.append("*")
            parts.append(f"{self.operand:05o}")
            
            if self.index_reg == 1:
                parts.append(",1")  # Index by X
            elif self.index_reg == 2:
                parts.append(",2")  # Index by B
            elif self.index_reg == 3:
                parts.append(",3")  # Index by X+B
        
        result = ''.join(parts)
        if self.comment:
            result = f"{result:20s} ; {self.comment}"
        return result


# SDS 940 instruction table
# Format: opcode -> (mnemonic, description, format_type)
# format_type: 'mem' = memory reference, 'reg' = register, 'io' = I/O, 'shift' = shift
SDS940_OPCODES: Dict[int, Tuple[str, str, str]] = {
    # Control instructions
    0o00: ("HLT",  "Halt", "ctl"),
    0o01: ("BRU",  "Branch unconditional", "mem"),
    0o02: ("BRX",  "Branch and index", "mem"),
    0o03: ("BRM",  "Branch and mark", "mem"),
    0o04: ("TRA",  "Transfer", "mem"),
    0o05: ("TRX",  "Transfer indexed", "mem"),
    
    # Skip instructions
    0o06: ("SKP",  "Skip", "skip"),
    0o07: ("SKM",  "Skip on minus", "skip"),
    0o10: ("SKE",  "Skip on equal", "mem"),
    0o11: ("SKG",  "Skip on greater", "mem"),
    0o12: ("SKA",  "Skip on A", "skip"),
    0o13: ("SKB",  "Skip on B", "skip"),
    0o14: ("SKN",  "Skip on non-zero", "mem"),
    
    # Load instructions
    0o20: ("LDA",  "Load A", "mem"),
    0o21: ("LDB",  "Load B", "mem"),
    0o22: ("LDX",  "Load X", "mem"),
    0o23: ("EAX",  "Exchange A and X", "reg"),
    0o24: ("MIN",  "Load A with minus", "mem"),
    0o25: ("CLA",  "Clear A", "reg"),
    0o26: ("CLB",  "Clear B", "reg"),
    
    # Store instructions
    0o30: ("STA",  "Store A", "mem"),
    0o31: ("STB",  "Store B", "mem"),
    0o32: ("STX",  "Store X", "mem"),
    0o33: ("SWP",  "Swap A and B", "reg"),
    
    # Arithmetic instructions
    0o40: ("ADD",  "Add to A", "mem"),
    0o41: ("SUB",  "Subtract from A", "mem"),
    0o42: ("MUL",  "Multiply", "mem"),
    0o43: ("DIV",  "Divide", "mem"),
    0o44: ("ADM",  "Add to memory", "mem"),
    0o45: ("INC",  "Increment", "mem"),
    
    # Logical instructions
    0o50: ("AND",  "Logical AND", "mem"),
    0o51: ("OR",   "Logical OR", "mem"),
    0o52: ("XOR",  "Exclusive OR", "mem"),
    0o53: ("COM",  "Complement A", "reg"),
    
    # Shift instructions (use shift count in address field)
    0o60: ("RSH",  "Right shift A", "shift"),
    0o61: ("LSH",  "Left shift A", "shift"),
    0o62: ("RCY",  "Right cycle A,B", "shift"),
    0o63: ("LCY",  "Left cycle A,B", "shift"),
    
    # I/O instructions
    0o70: ("INP",  "Input", "io"),
    0o71: ("OUT",  "Output", "io"),
    0o72: ("EOM",  "End of message", "io"),
    0o73: ("SKS",  "Skip on status", "io"),
    0o74: ("POT",  "Output from A", "io"),
    0o75: ("PIN",  "Input to A", "io"),
    
    # System instructions (SYSPOP - System Programmed Operators)
    0o76: ("POP",  "Programmed operator", "syspop"),
    0o77: ("EXU",  "Execute", "mem"),
}

# SYSPOP (Programmed Operator) codes for the 940 timesharing system
SYSPOP_940: Dict[int, str] = {
    0o00: "CLOSE",    # Close file
    0o01: "OPEN",     # Open file
    0o02: "READ",     # Read from file
    0o03: "WRITE",    # Write to file
    0o04: "CREATE",   # Create file
    0o05: "RENAME",   # Rename file
    0o06: "DELETE",   # Delete file
    0o07: "LOOKUP",   # Lookup file
    0o10: "SEEK",     # Position in file
    0o11: "STATUS",   # Get file status
    0o12: "DIRECT",   # Directory operations
    0o13: "EXIT",     # Exit program
    0o14: "ATTACH",   # Attach device
    0o15: "DETACH",   # Detach device
    0o16: "FORK",     # Create subprocess
    0o17: "WAIT",     # Wait for subprocess
    0o20: "SEND",     # Send message
    0o21: "RECEIVE",  # Receive message
    0o22: "TIME",     # Get time
    0o23: "DATE",     # Get date
    0o24: "SLEEP",    # Sleep
}


class SDS940Disassembler:
    """SDS 940 instruction disassembler."""
    
    def __init__(self):
        self.labels: Dict[int, str] = {}
        self.comments: Dict[int, str] = {}
    
    def add_label(self, addr: int, name: str):
        """Add symbolic label."""
        self.labels[addr] = name
    
    def decode(self, word: Word) -> SDS940Instruction:
        """Decode a single SDS 940 instruction."""
        value = word.value
        
        # Extract opcode (bits 23-18)
        opcode = (value >> 18) & 0o77
        
        # Extract address field (bits 14-0 typically)
        # Bits 17-15 are tag bits for indexing
        tag = (value >> 15) & 0o7
        address = value & 0o77777  # 15-bit address
        
        # Indirect bit is usually bit 17
        indirect = bool(tag & 0o4)
        index_reg = tag & 0o3  # Bits 16-15 for index register
        
        # Look up opcode
        if opcode in SDS940_OPCODES:
            mnemonic, desc, fmt = SDS940_OPCODES[opcode]
            comment = desc
        else:
            mnemonic = f"?{opcode:02o}"
            desc = "Unknown"
            fmt = "mem"
            comment = "Unknown opcode"
        
        # Handle different instruction formats
        operand: Optional[int] = None
        
        if fmt == "mem":
            operand = address
            if address in self.labels:
                comment = f"-> {self.labels[address]}"
        elif fmt == "shift":
            # Shift count in low bits
            operand = value & 0o77
            comment = f"{desc} by {operand}"
        elif fmt == "io":
            # I/O device and function
            device = (value >> 6) & 0o77
            func = value & 0o77
            operand = address
            comment = f"Device {device:02o}, func {func:02o}"
        elif fmt == "syspop":
            # System call number
            operand = address
            if address in SYSPOP_940:
                comment = f"SYSPOP: {SYSPOP_940[address]}"
        elif fmt in ("reg", "ctl", "skip"):
            # No memory operand
            operand = None
        
        return SDS940Instruction(
            word=word,
            mnemonic=mnemonic,
            operand=operand,
            indirect=indirect,
            index_reg=index_reg,
            comment=comment
        )
    
    def disassemble(self, words: List[Word], start_addr: int = 0) -> str:
        """Disassemble a list of words."""
        lines = []
        
        for i, word in enumerate(words):
            addr = start_addr + i
            inst = self.decode(word)
            
            # Add label if present
            if addr in self.labels:
                lines.append(f"{self.labels[addr]}:")
            
            # Format line
            line = f"{addr:05o}: {word.to_octal()}  {inst}"
            lines.append(line)
        
        return '\n'.join(lines)


def detect_instruction_set(words: List[Word]) -> str:
    """
    Attempt to detect whether code is BCC-500 native or 940-compatible.
    
    Heuristic based on opcode distribution and patterns.
    """
    bcc_score = 0
    sds_score = 0
    
    for word in words:
        opcode = word.opcode
        
        # Check for opcodes that are clearly one or the other
        if opcode in SDS940_OPCODES:
            sds_score += 1
        
        # BCC-500 native might use different opcode assignments
        # This is a placeholder - needs more research
        if opcode >= 0o60:  # Higher opcodes might indicate native
            bcc_score += 1
    
    if bcc_score > sds_score:
        return "BCC-500 Native"
    else:
        return "SDS 940 Compatible"


if __name__ == "__main__":
    # Test with sample 940 instructions
    from .memory import Word
    
    test_words = [
        Word(0o20_00100),   # LDA 100
        Word(0o40_00101),   # ADD 101
        Word(0o30_00102),   # STA 102
        Word(0o01_00000),   # BRU 0 (loop)
        Word(0o76_00013),   # POP 13 (EXIT)
        Word(0o00_00000),   # HLT
    ]
    
    disasm = SDS940Disassembler()
    disasm.add_label(0o100, "VALUE1")
    disasm.add_label(0o101, "VALUE2")
    disasm.add_label(0o102, "RESULT")
    
    print("SDS 940 Disassembly:")
    print(disasm.disassemble(test_words, 0o1000))
