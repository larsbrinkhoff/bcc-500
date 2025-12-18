#!/usr/bin/env python3
"""
Dump and analyze BCC-500 tape images.

Usage:
    python dump_tape.py <tape_file.tap[.gz]> [options]
    
Options:
    --extract <dir>    Extract all files to directory
    --file <n>         Show details for file n
    --disasm <n>       Disassemble file n
    --text <n>         Show file n as text
    --hex <n>          Hex dump of file n
"""

import sys
import argparse
from pathlib import Path

# Add parent to path for imports
sys.path.insert(0, str(Path(__file__).parent.parent))

from bcc500 import TapeReader, Word, bytes_to_text
from bcc500.disasm import Disassembler
from bcc500.disasm_940 import SDS940Disassembler, detect_instruction_set
from bcc500.memory import read_words_from_bytes


def hex_dump(data: bytes, start: int = 0, width: int = 16) -> str:
    """Generate a hex dump of binary data."""
    lines = []
    for i in range(0, len(data), width):
        chunk = data[i:i+width]
        hex_part = ' '.join(f'{b:02x}' for b in chunk)
        # BCC text representation
        text_part = bytes_to_text(chunk)
        text_part = ''.join(c if c.isprintable() else '.' for c in text_part)
        
        lines.append(f"{start+i:06x}: {hex_part:<{width*3}} |{text_part}|")
    return '\n'.join(lines)


def word_dump(data: bytes, start_addr: int = 0) -> str:
    """Dump data as BCC-500 words."""
    words = read_words_from_bytes(data)
    lines = []
    
    for i in range(0, len(words), 8):
        addr = start_addr + i
        row = words[i:i+8]
        octal = ' '.join(w.to_octal() for w in row)
        chars = ''.join(w.to_chars() for w in row)
        lines.append(f"{addr:06o}: {octal}  |{chars}|")
    
    return '\n'.join(lines)


def main():
    parser = argparse.ArgumentParser(description='BCC-500 Tape Analyzer')
    parser.add_argument('tape', help='Tape image file (.tap or .tap.gz)')
    parser.add_argument('--extract', '-e', metavar='DIR', help='Extract all files to directory')
    parser.add_argument('--file', '-f', type=int, metavar='N', help='Show details for file N')
    parser.add_argument('--disasm', '-d', type=int, metavar='N', help='Disassemble file N')
    parser.add_argument('--disasm-940', type=int, metavar='N', help='Disassemble file N as SDS 940')
    parser.add_argument('--text', '-t', type=int, metavar='N', help='Show file N as text')
    parser.add_argument('--hex', '-x', type=int, metavar='N', help='Hex dump of file N')
    parser.add_argument('--words', '-w', type=int, metavar='N', help='Word dump of file N')
    parser.add_argument('--limit', '-l', type=int, default=1000, help='Limit output lines')
    
    args = parser.parse_args()
    
    print(f"Loading tape: {args.tape}")
    reader = TapeReader(args.tape)
    
    if args.extract:
        print(f"Extracting to: {args.extract}")
        reader.extract_all(args.extract)
        return
    
    if args.file is not None:
        if args.file >= len(reader.files):
            print(f"Error: File {args.file} not found (max: {len(reader.files)-1})")
            return
        tf = reader.files[args.file]
        print(f"\nFile {args.file}:")
        print(f"  Records: {len(tf.records)}")
        print(f"  Total bytes: {tf.total_bytes}")
        print(f"\n  Record details:")
        for i, rec in enumerate(tf.records[:20]):
            print(f"    [{i}] {rec.length} bytes @ {rec.position}")
        if len(tf.records) > 20:
            print(f"    ... and {len(tf.records)-20} more records")
        return
    
    if args.text is not None:
        if args.text >= len(reader.files):
            print(f"Error: File {args.text} not found")
            return
        tf = reader.files[args.text]
        text = bytes_to_text(tf.all_data)
        lines = text.split('\n')[:args.limit]
        print('\n'.join(lines))
        return
    
    if args.hex is not None:
        if args.hex >= len(reader.files):
            print(f"Error: File {args.hex} not found")
            return
        tf = reader.files[args.hex]
        data = tf.all_data[:args.limit * 16]
        print(hex_dump(data))
        return
    
    if args.words is not None:
        if args.words >= len(reader.files):
            print(f"Error: File {args.words} not found")
            return
        tf = reader.files[args.words]
        data = tf.all_data[:args.limit * 24]
        print(word_dump(data))
        return
    
    if args.disasm is not None:
        if args.disasm >= len(reader.files):
            print(f"Error: File {args.disasm} not found")
            return
        tf = reader.files[args.disasm]
        words = tf.all_words[:args.limit]
        
        # Detect instruction set
        inst_set = detect_instruction_set(words)
        print(f"Detected instruction set: {inst_set}")
        print()
        
        disasm = Disassembler()
        print(disasm.disassemble(words))
        return
    
    if args.disasm_940 is not None:
        if args.disasm_940 >= len(reader.files):
            print(f"Error: File {args.disasm_940} not found")
            return
        tf = reader.files[args.disasm_940]
        words = tf.all_words[:args.limit]
        
        disasm = SDS940Disassembler()
        print(disasm.disassemble(words))
        return
    
    # Default: show summary
    print(reader.summary())


if __name__ == "__main__":
    main()
