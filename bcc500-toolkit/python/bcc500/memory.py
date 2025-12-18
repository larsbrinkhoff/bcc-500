"""
BCC-500 Memory and Word Utilities

The BCC-500 uses 24-bit words with 18-bit addressing.
Character encoding is close to ASCII but with codes shifted by 32 (decimal).
"""

from typing import List, Tuple, Optional
from dataclasses import dataclass


# BCC-500 word size constants
WORD_BITS = 24
WORD_MASK = (1 << WORD_BITS) - 1
ADDRESS_BITS = 18
ADDRESS_MASK = (1 << ADDRESS_BITS) - 1
OPCODE_BITS = 6
OPCODE_MASK = 0o77  # 6 bits = octal 77


@dataclass
class Word:
    """Represents a 24-bit BCC-500 word."""
    value: int
    
    def __post_init__(self):
        self.value &= WORD_MASK
    
    @property
    def opcode(self) -> int:
        """Extract 6-bit opcode (bits 23-18)."""
        return (self.value >> 18) & OPCODE_MASK
    
    @property
    def address(self) -> int:
        """Extract 18-bit address field (bits 17-0)."""
        return self.value & ADDRESS_MASK
    
    @property
    def bytes(self) -> Tuple[int, int, int]:
        """Split word into three 8-bit bytes (high, mid, low)."""
        return (
            (self.value >> 16) & 0xFF,
            (self.value >> 8) & 0xFF,
            self.value & 0xFF
        )
    
    def to_octal(self) -> str:
        """Format as 8-digit octal."""
        return f"{self.value:08o}"
    
    def to_chars(self) -> str:
        """Convert to BCC-500 character representation."""
        result = []
        for byte in self.bytes:
            ch = bcc_byte_to_char(byte)
            result.append(ch if ch.isprintable() else '.')
        return ''.join(result)
    
    @classmethod
    def from_bytes(cls, b0: int, b1: int, b2: int) -> 'Word':
        """Create word from three bytes (high, mid, low)."""
        return cls((b0 << 16) | (b1 << 8) | b2)
    
    @classmethod
    def from_octal(cls, s: str) -> 'Word':
        """Parse from octal string."""
        return cls(int(s, 8))


def bcc_byte_to_char(byte: int) -> str:
    """
    Convert a BCC-500 byte to ASCII character.
    
    BCC character encoding is close to ASCII but shifted:
    - Input 000-137 (octal) -> Output 040-177 (space to DEL)
    - Input 140-177 (octal) -> Output 000-037 (control chars)
    - Input 200-377 (octal) -> Output 200-377 (high bit set)
    """
    byte &= 0xFF
    if byte <= 0o137:  # 0-95 decimal
        return chr(byte + 0o40)  # Add 32
    elif byte <= 0o177:  # 96-127 decimal
        return chr(byte - 0o140)  # Subtract 96 (control chars)
    else:
        return chr(byte)  # High bit chars unchanged


def char_to_bcc_byte(ch: str) -> int:
    """Convert ASCII character to BCC-500 byte encoding."""
    code = ord(ch)
    if 0o40 <= code <= 0o177:  # Printable ASCII (32-127)
        return code - 0o40
    elif code < 0o40:  # Control characters
        return code + 0o140
    else:
        return code


def read_words_from_bytes(data: bytes) -> List[Word]:
    """
    Read BCC-500 words from byte data.
    Each word is 3 bytes (24 bits).
    """
    words = []
    for i in range(0, len(data) - 2, 3):
        word = Word.from_bytes(data[i], data[i+1], data[i+2])
        words.append(word)
    return words


def bytes_to_text(data: bytes) -> str:
    """Convert raw bytes to BCC-500 text representation."""
    return ''.join(bcc_byte_to_char(b) for b in data)


class Memory:
    """
    Simulated BCC-500 memory space.
    18-bit addressing = 256K words maximum.
    """
    
    def __init__(self, size: int = 64 * 1024):
        """Initialize memory with given size in words."""
        self.size = min(size, 1 << ADDRESS_BITS)
        self._mem = [Word(0)] * self.size
    
    def read(self, addr: int) -> Word:
        """Read word at address."""
        addr &= ADDRESS_MASK
        if addr >= self.size:
            return Word(0)
        return self._mem[addr]
    
    def write(self, addr: int, word: Word):
        """Write word to address."""
        addr &= ADDRESS_MASK
        if addr < self.size:
            self._mem[addr] = word
    
    def load_bytes(self, addr: int, data: bytes):
        """Load byte data into memory starting at address."""
        words = read_words_from_bytes(data)
        for i, word in enumerate(words):
            self.write(addr + i, word)
    
    def dump(self, start: int, count: int) -> str:
        """Dump memory region as formatted string."""
        lines = []
        for i in range(0, count, 8):
            addr = start + i
            words = [self.read(addr + j) for j in range(min(8, count - i))]
            octal = ' '.join(w.to_octal() for w in words)
            chars = ''.join(w.to_chars() for w in words)
            lines.append(f"{addr:06o}: {octal}  |{chars}|")
        return '\n'.join(lines)


# Instruction field extraction helpers
def extract_indirect(word: Word) -> bool:
    """Check if indirect addressing bit is set (bit 17)."""
    return bool(word.value & (1 << 17))


def extract_index(word: Word) -> int:
    """Extract index register field if present."""
    # Index register encoding varies by instruction
    # This is a placeholder - needs verification from docs
    return (word.value >> 15) & 0o3


if __name__ == "__main__":
    # Quick test
    w = Word(0o12345670)
    print(f"Word: {w.to_octal()}")
    print(f"Opcode: {w.opcode:02o}")
    print(f"Address: {w.address:06o}")
    print(f"Bytes: {w.bytes}")
    print(f"Chars: '{w.to_chars()}'")
