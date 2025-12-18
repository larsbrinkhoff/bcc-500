"""
BCC-500 Tape Image Parser

Parses tape images in SIMH .tap format and extracts files.
The tape format from Bitsavers contains the BCC-500 file system dump.
"""

import struct
import gzip
from pathlib import Path
from typing import List, Optional, Iterator, Tuple, BinaryIO
from dataclasses import dataclass, field
from enum import IntEnum

from .memory import Word, read_words_from_bytes, bytes_to_text


class TapeMarkType(IntEnum):
    """SIMH tape marker types."""
    DATA = 0        # Data record follows
    TAPEMARK = 0    # Tape mark (length = 0)
    EOF = 0xFFFFFFFF
    EOM = 0xFFFFFFFE  # End of medium
    GAP = 0xFFFFFFFD  # Erase gap
    ERROR = 0xFFFFFFFC


@dataclass
class TapeRecord:
    """A single record from the tape."""
    position: int       # Byte position in tape
    length: int         # Record length in bytes
    data: bytes         # Raw data
    is_tapemark: bool = False
    has_error: bool = False
    
    @property
    def words(self) -> List[Word]:
        """Convert record to BCC-500 words."""
        return read_words_from_bytes(self.data)
    
    @property
    def text(self) -> str:
        """Convert record to text using BCC encoding."""
        return bytes_to_text(self.data)
    
    def __repr__(self) -> str:
        if self.is_tapemark:
            return f"<TapeRecord MARK @ {self.position}>"
        return f"<TapeRecord {self.length} bytes @ {self.position}>"


@dataclass
class TapeFile:
    """A logical file on tape (records between tapemarks)."""
    index: int
    records: List[TapeRecord] = field(default_factory=list)
    
    @property
    def total_bytes(self) -> int:
        return sum(r.length for r in self.records)
    
    @property
    def all_data(self) -> bytes:
        """Concatenate all record data."""
        return b''.join(r.data for r in self.records)
    
    @property
    def all_words(self) -> List[Word]:
        """Get all words from all records."""
        return read_words_from_bytes(self.all_data)
    
    def __repr__(self) -> str:
        return f"<TapeFile #{self.index}: {len(self.records)} records, {self.total_bytes} bytes>"


class TapeReader:
    """
    SIMH .tap format tape reader.
    
    Format: Each record is preceded and followed by a 4-byte little-endian length.
    Tape marks are indicated by a zero length.
    """
    
    def __init__(self, filename: str):
        self.filename = filename
        self.records: List[TapeRecord] = []
        self.files: List[TapeFile] = []
        self._load()
    
    def _load(self):
        """Load and parse the tape image."""
        path = Path(self.filename)
        
        # Handle gzipped files
        if path.suffix == '.gz':
            with gzip.open(path, 'rb') as f:
                self._parse(f)
        else:
            with open(path, 'rb') as f:
                self._parse(f)
        
        # Organize records into files
        self._organize_files()
    
    def _parse(self, f: BinaryIO):
        """Parse SIMH tape format."""
        position = 0
        
        while True:
            # Read leading length word
            len_bytes = f.read(4)
            if len(len_bytes) < 4:
                break  # End of tape
            
            length = struct.unpack('<I', len_bytes)[0]
            record_pos = position
            position += 4
            
            # Check for special markers
            if length == 0:
                # Tape mark
                self.records.append(TapeRecord(
                    position=record_pos,
                    length=0,
                    data=b'',
                    is_tapemark=True
                ))
                continue
            
            if length >= 0xFFFFFFFC:
                # Special marker (EOF, EOM, GAP, ERROR)
                break
            
            # Handle error flag (high bit set)
            has_error = bool(length & 0x80000000)
            actual_length = length & 0x7FFFFFFF
            
            # Read data
            data = f.read(actual_length)
            position += actual_length
            
            # Pad to even length if necessary
            if actual_length & 1:
                f.read(1)
                position += 1
            
            # Read trailing length word
            trail_bytes = f.read(4)
            if len(trail_bytes) == 4:
                trail_length = struct.unpack('<I', trail_bytes)[0] & 0x7FFFFFFF
                if trail_length != actual_length:
                    print(f"Warning: Length mismatch at {record_pos}: {actual_length} vs {trail_length}")
            position += 4
            
            self.records.append(TapeRecord(
                position=record_pos,
                length=actual_length,
                data=data,
                has_error=has_error
            ))
    
    def _organize_files(self):
        """Group records into logical files (separated by tape marks)."""
        current_file = TapeFile(index=0)
        file_index = 0
        
        for record in self.records:
            if record.is_tapemark:
                if current_file.records:
                    self.files.append(current_file)
                    file_index += 1
                    current_file = TapeFile(index=file_index)
            else:
                current_file.records.append(record)
        
        # Don't forget the last file
        if current_file.records:
            self.files.append(current_file)
    
    def summary(self) -> str:
        """Generate a summary of tape contents."""
        lines = [
            f"Tape: {self.filename}",
            f"Total records: {len(self.records)}",
            f"Logical files: {len(self.files)}",
            "",
            "Files:",
        ]
        
        for tf in self.files:
            lines.append(f"  {tf}")
            # Show first few bytes as text hint
            if tf.total_bytes > 0:
                preview = tf.all_data[:60]
                text = bytes_to_text(preview).replace('\n', '\\n')
                lines.append(f"    Preview: {text[:50]}...")
        
        return '\n'.join(lines)
    
    def extract_file(self, index: int, output_path: str):
        """Extract a tape file to disk."""
        if index >= len(self.files):
            raise ValueError(f"File index {index} out of range")
        
        tf = self.files[index]
        with open(output_path, 'wb') as f:
            f.write(tf.all_data)
    
    def extract_all(self, output_dir: str):
        """Extract all files to a directory."""
        outpath = Path(output_dir)
        outpath.mkdir(parents=True, exist_ok=True)
        
        for tf in self.files:
            filename = outpath / f"file_{tf.index:03d}.bin"
            with open(filename, 'wb') as f:
                f.write(tf.all_data)
            print(f"Extracted {filename}: {tf.total_bytes} bytes")


def analyze_file_type(data: bytes) -> str:
    """
    Attempt to identify the type of a tape file.
    """
    if len(data) < 3:
        return "Empty/Too small"
    
    # Convert first few words
    words = read_words_from_bytes(data[:24])
    text = bytes_to_text(data[:100])
    
    # Look for text file indicators
    printable = sum(1 for c in text if c.isprintable() or c in '\n\r\t')
    if printable > len(text) * 0.8:
        return "Text file"
    
    # Look for binary patterns
    first_word = words[0] if words else None
    if first_word:
        opcode = first_word.opcode
        if opcode in (0o01, 0o20, 0o76):  # Common starting opcodes
            return "Executable (possibly)"
    
    return "Binary data"


if __name__ == "__main__":
    import sys
    
    if len(sys.argv) < 2:
        print("Usage: python -m bcc500.tape <tape_file.tap[.gz]>")
        sys.exit(1)
    
    reader = TapeReader(sys.argv[1])
    print(reader.summary())
