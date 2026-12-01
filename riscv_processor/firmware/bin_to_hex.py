from pathlib import Path
import sys

data = Path(sys.argv[1]).read_bytes()

# Pad to a multiple of four bytes.
data += bytes((-len(data)) % 4)

with open(sys.argv[2], "w") as output:
    for i in range(0, len(data), 4):
        word = int.from_bytes(
            data[i:i + 4],
            byteorder="little"
        )

        output.write(f"{word:08x}\n")