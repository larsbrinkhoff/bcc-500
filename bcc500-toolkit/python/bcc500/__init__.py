"""
BCC-500 Toolkit

Tools for working with BCC-500 computer data and emulation development.
"""

__version__ = "0.1.0"

from .memory import Word, Memory, bcc_byte_to_char, bytes_to_text
from .disasm import Disassembler, Instruction, disassemble_bytes
from .disasm_940 import SDS940Disassembler, SDS940Instruction
from .tape import TapeReader, TapeRecord, TapeFile

__all__ = [
    # Memory utilities
    'Word',
    'Memory', 
    'bcc_byte_to_char',
    'bytes_to_text',
    
    # Disassemblers
    'Disassembler',
    'Instruction',
    'disassemble_bytes',
    'SDS940Disassembler',
    'SDS940Instruction',
    
    # Tape handling
    'TapeReader',
    'TapeRecord',
    'TapeFile',
]
