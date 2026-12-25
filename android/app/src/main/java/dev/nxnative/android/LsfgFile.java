package dev.nxnative.android;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.Arrays;

/**
 * Pure JDK validation and atomic replacement for a hand-picked Lossless.dll.
 * No Android types so LsfgFileJvmTest exercises it directly on the host JVM.
 */
final class LsfgFile {
    static final long MIN_DLL = 100_000L;
    static final long MAX_DLL = 64L << 20;
    private static final int HEAD_MAX = 4096;
    private static final int CHUNK = 1 << 16;
    private static final int MAX_READS = (int) (MAX_DLL / CHUNK) + 64;

    private LsfgFile() {}

    /** True when h[0..len) starts with MZ and its little-endian e_lfanew points at "PE\0\0" inside [64, len - 4]. */
    static boolean peHeader(byte[] h, int len) {
        if (h == null || len < 64 || len > h.length || h[0] != 0x4D || h[1] != 0x5A) return false;
        long pe = (h[60] & 0xffL) | ((h[61] & 0xffL) << 8) | ((h[62] & 0xffL) << 16) | ((h[63] & 0xffL) << 24);
        if (pe < 64L || pe > (long) len - 4L) return false;
        int off = (int) pe;
        return h[off] == 0x50 && h[off + 1] == 0x45 && h[off + 2] == 0 && h[off + 3] == 0;
    }

    /**
     * Copy in to a sibling .pick file, check size bounds and PE header, and rename over to only if valid.
     * Returns true when to was replaced; false when the input is rejected (leaving any existing to untouched).
     */
    static boolean installStream(InputStream in, File to) throws IOException {
        File dir = to.getParentFile();
        if (dir != null && !dir.isDirectory() && !dir.mkdirs()) throw new IOException("cannot create " + dir);
        File tmp = new File(to.getPath() + ".pick");
        long size = 0;
        byte[] head = new byte[HEAD_MAX];
        int headLen = 0;
        boolean ok = false;
        try {
            try (OutputStream out = new FileOutputStream(tmp)) {
                byte[] buf = new byte[CHUNK];
                for (int reads = 0; reads < MAX_READS; reads++) {
                    int n = in.read(buf);
                    if (n < 0) break;
                    if (n == 0) continue;
                    if (size + n > MAX_DLL) return false;
                    if (headLen < HEAD_MAX) {
                        int k = Math.min(n, HEAD_MAX - headLen);
                        System.arraycopy(buf, 0, head, headLen, k);
                        headLen += k;
                    }
                    out.write(buf, 0, n);
                    size += n;
                }
            }
            if (size < MIN_DLL || !peHeader(head, headLen)) return false;
            if (!tmp.renameTo(to)) throw new IOException("cannot replace " + to);
            ok = true;
            return true;
        } finally {
            if (!ok && tmp.exists() && !tmp.delete()) Arrays.fill(head, (byte) 0);
        }
    }
}
