import struct, numpy as np

def read_wav(p):
    b = open(p, 'rb').read()
    i = 12; fmt = None; data = None
    while i < len(b):
        cid = b[i:i+4]; sz = struct.unpack('<I', b[i+4:i+8])[0]
        if cid == b'fmt ': fmt = struct.unpack('<HHIIHH', b[i+8:i+24])
        if cid == b'data': data = b[i+8:i+8+sz]
        i += 8 + sz + (sz & 1)
    ch, fs, bits = fmt[1], fmt[2], fmt[5]
    a = np.frombuffer(data, dtype=np.uint8).reshape(-1, 3).astype(np.int32)
    v = a[:, 0] | (a[:, 1] << 8) | (a[:, 2] << 16)
    v = np.where(v >= 1 << 23, v - (1 << 24), v) / 8388608.0
    return v.reshape(-1, ch), fs

