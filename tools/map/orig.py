"""The original's memory as the game starts, with the file offset of every byte.

MEM is the 64K, SRC has the offset in the file for each address, or -1. The
tape's BASIC program loads the game to 0x5FD4 and jumps to 0x7599: those are the
hidden values of the numbers in its lines, and the digits that LIST shows, 24576
and 30121, are not used. Nothing is packed or scrambled in the file. The last block of the tape writes the two low
bytes of the Spectrum's frame counter.
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map')
FILE = os.path.join(ROOT, 'original', 'Pheenix.tap')
BASE, SIZE, OFFSET = 0x5FD4, 7890, 633
START = 0x7599

with open(FILE, 'rb') as f:
    DATA = f.read()
MEM = bytearray(65536)
SRC = [-1] * 65536
for start, size, offset in ((0x5C00, 550, 58), (BASE, SIZE, OFFSET), (0x5C78, 2, 8548)):
    MEM[start:start + size] = DATA[offset:offset + size]
    SRC[start:start + size] = range(offset, offset + size)
os.makedirs(OUT, exist_ok=True)
