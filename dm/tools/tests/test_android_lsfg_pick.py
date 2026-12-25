"""Atomic validation of hand-picked Lossless.dll (LsfgFile.java with LsfgFileJvmTest)."""
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
JAVA = REPO / "android/app/src/main/java/dev/nxnative/android"
SRC = [JAVA / "LsfgFile.java"]
TEST = REPO / "android/app/src/jvmtest/java/dev/nxnative/android/LsfgFileJvmTest.java"


@unittest.skipUnless(shutil.which("javac") and shutil.which("java"), "no JDK")
class LsfgFileJvm(unittest.TestCase):
    def test_jvm(self):
        with tempfile.TemporaryDirectory() as d:
            subprocess.run(
                ["javac", "-Xlint:all", "-Werror", "-encoding", "UTF-8", "-d", d, *map(str, SRC), str(TEST)],
                check=True, capture_output=True, text=True,
            )
            r = subprocess.run(["java", "-cp", d, "dev.nxnative.android.LsfgFileJvmTest"], capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, r.stderr)
            self.assertEqual(r.stdout.strip(), "ok")


class Wiring(unittest.TestCase):
    def test_install_uses_lsfgfile(self):
        src = (JAVA / "Lsfg.java").read_text(encoding="utf-8")
        self.assertIn("LsfgFile.installStream(in, privateCopy(c))", src)
        self.assertNotIn("privateCopy(c).delete()", src)


if __name__ == "__main__":
    unittest.main()
