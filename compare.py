import re

file = open("out2bv2.bin", "rb").read()
text = open("test.bin.txt").read()
flash = bytes(int(x, 16) for x in re.findall(r"0x[0-9A-Fa-f]{2}\b", text))

print("file:", len(file), "dump:", len(flash))
diff = [i for i, (a, b) in enumerate(zip(file, flash)) if a != b]

if diff:
    i = diff[0]
    print(f"{len(diff)} different bytes, first at offset 0x{i:X}: file={file[i]:02X} flash={flash[i]:02X}")
elif len(flash) < len(file):
    print("dump is incomplete")
else:
    print("MATCH")