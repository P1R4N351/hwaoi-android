package dev.nxnative.android;

import java.io.ByteArrayInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.file.Files;
import java.util.Arrays;

/** Host JVM checks for LsfgFile.peHeader and atomic LsfgFile.installStream replacement. */
public final class LsfgFileJvmTest {
    private static byte[] makePe(int size, int eLfanew) {
        byte[] b = new byte[size];
        b[0] = 0x4D; b[1] = 0x5A;
        b[60] = (byte) (eLfanew & 0xff);
        b[61] = (byte) ((eLfanew >>> 8) & 0xff);
        b[62] = (byte) ((eLfanew >>> 16) & 0xff);
        b[63] = (byte) ((eLfanew >>> 24) & 0xff);
        if (eLfanew >= 64 && eLfanew + 4 <= size) {
            b[eLfanew] = 0x50; b[eLfanew + 1] = 0x45;
        }
        return b;
    }

    private static byte[] readAll(File f) throws IOException {
        try (InputStream in = new FileInputStream(f)) {
            return in.readAllBytes();
        }
    }

    private static void checkHeaders() {
        byte[] ok = makePe(256, 0x80);
        if (!LsfgFile.peHeader(ok, ok.length)) throw new AssertionError("valid PE rejected");
        if (LsfgFile.peHeader(null, 256)) throw new AssertionError("null accepted");
        if (LsfgFile.peHeader(ok, 63)) throw new AssertionError("truncated header accepted");
        if (LsfgFile.peHeader(ok, 0x83)) throw new AssertionError("truncated PE sig accepted");
        byte[] badMz = ok.clone(); badMz[0] = 0x58;
        if (LsfgFile.peHeader(badMz, badMz.length)) throw new AssertionError("non-MZ accepted");
        if (LsfgFile.peHeader(makePe(256, 32), 256)) throw new AssertionError("e_lfanew < 64 accepted");
        if (LsfgFile.peHeader(makePe(256, 500), 256)) throw new AssertionError("e_lfanew past end accepted");
        byte[] badPe = ok.clone(); badPe[0x80] = 0x58;
        if (LsfgFile.peHeader(badPe, badPe.length)) throw new AssertionError("bad PE sig accepted");
    }

    private static void checkOversized(File target, byte[] expected) throws IOException {
        InputStream oversized = new InputStream() {
            long left = LsfgFile.MAX_DLL + 1024L;
            @Override public int read() { return left-- > 0 ? 0 : -1; }
            @Override public int read(byte[] b, int off, int len) {
                if (left <= 0) return -1;
                int n = (int) Math.min(left, len);
                Arrays.fill(b, off, off + n, (byte) 0);
                left -= n;
                return n;
            }
        };
        if (LsfgFile.installStream(oversized, target)) throw new AssertionError("oversized accepted");
        if (!Arrays.equals(readAll(target), expected)) throw new AssertionError("lost DLL on oversize");
        if (new File(target.getPath() + ".pick").exists()) throw new AssertionError("leftover .pick");
    }

    public static void main(String[] args) throws Exception {
        checkHeaders();
        File dir = Files.createTempDirectory("lsfg-test").toFile();
        try {
            File target = new File(dir, "lsfg/Lossless.dll");
            byte[] existing = makePe(120_000, 0x80);
            existing[1000] = 0x5A;
            if (!LsfgFile.installStream(new ByteArrayInputStream(existing), target)) throw new AssertionError("init fail");
            if (!Arrays.equals(readAll(target), existing)) throw new AssertionError("init mismatch");

            byte[] mzOnly = new byte[120_000];
            mzOnly[0] = 0x4D; mzOnly[1] = 0x5A;
            if (LsfgFile.installStream(new ByteArrayInputStream(mzOnly), target)) throw new AssertionError("MZ-only ok");
            if (!Arrays.equals(readAll(target), existing)) throw new AssertionError("lost DLL on bad pick");
            if (new File(target.getPath() + ".pick").exists()) throw new AssertionError("leftover .pick");

            if (LsfgFile.installStream(new ByteArrayInputStream(makePe(4096, 0x80)), target)) throw new AssertionError("small ok");
            if (!Arrays.equals(readAll(target), existing)) throw new AssertionError("lost DLL on small pick");

            byte[] replacement = makePe(130_000, 0x90);
            replacement[2000] = 0x33;
            if (!LsfgFile.installStream(new ByteArrayInputStream(replacement), target)) throw new AssertionError("replace fail");
            if (!Arrays.equals(readAll(target), replacement)) throw new AssertionError("replace mismatch");
            if (new File(target.getPath() + ".pick").exists()) throw new AssertionError("leftover .pick");

            checkOversized(target, replacement);
            System.out.println("ok");
        } finally {
            File sub = new File(dir, "lsfg");
            File[] inner = sub.listFiles();
            if (inner != null) for (File f : inner) f.delete();
            sub.delete();
            dir.delete();
        }
    }
}
