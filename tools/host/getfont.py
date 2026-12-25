"""Copy the VGA text fonts out of the DOSBox build in play/emulators, for the host check only (not committed).
The WebAssembly file stores memory in pieces with the runs of zeros left out, so memory is rebuilt first."""
import pathlib, sys
d = (pathlib.Path(__file__).resolve().parent.parent.parent / 'play' / 'emulators' / 'wdosbox.wasm').read_bytes()
def leb(p):
    r = s = 0
    while True:
        b = d[p]; p += 1; r |= (b & 127) << s; s += 7
        if b < 128: return r, p
mem = bytearray(16 << 20); p = 8
while p < len(d):
    kind = d[p]; size, p = leb(p + 1); end = p + size
    if kind == 11:
        n, p = leb(p)
        for _ in range(n):
            flag, p = leb(p); off = None
            if flag == 2: _, p = leb(p)
            if flag != 1:
                assert d[p] == 0x41, hex(d[p])          # i32.const
                off, p = leb(p + 1); assert d[p] == 0x0B; p += 1
            m, p = leb(p)
            if off is not None and off + m < len(mem): mem[off:off + m] = d[p:p + m]
            p += m
    p = end
a16 = mem.index(bytes.fromhex('000010386cc6c6fec6c6c6c600000000')) - 65 * 16
a8 = mem.index(bytes.fromhex('3078ccccfccccc00')) - 65 * 8
pathlib.Path(sys.argv[1]).write_bytes(bytes(mem[a16:a16 + 4096] + mem[a8:a8 + 2048]))
