"""A GPU driver's facts as the launcher keeps them (DriverFacts.java with android/app/src/jvmtest's DriverFactsJvmTest): what is kept of a readiness answer, GLES's
stand-in facts and the driver choice a start-up check probed; and that the start-up check and the launcher's start keep them. The JVM part is skipped without a JDK."""
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
SRC = REPO / 'android/app/src/main/java/dev/nxnative/android'
TEST = REPO / 'android/app/src/jvmtest/java/dev/nxnative/android/DriverFactsJvmTest.java'
FACTS = REPO / 'android/app/src/jvmtest/honor-pnm-n49.readiness.txt'
STUB = '''package dev.nxnative.android;
public final class BuildConfig {
    public static final String NX_PROFILES = "";
}
'''


class Wiring(unittest.TestCase):
    def test_kept(self):
        act = (SRC / 'GameActivity.java').read_text(encoding='utf-8')
        self.assertIn('Prefs.rememberFacts(this, probedChoice, vulkan);', act)
        self.assertIn('DriverFacts.probedChoice(line, own, Prefs.driverChoice(this, id))', act)
        self.assertIn('DriverFacts.glFacts(vendor, version)', (SRC / 'GpuGl.java').read_text(encoding='utf-8'))
        self.assertIn('Prefs.facts(a, DriverFacts.SYSTEM)', (SRC / 'GameSettings.java').read_text(encoding='utf-8'))


@unittest.skipUnless(shutil.which('javac') and shutil.which('java'), 'no JDK')
class DriverFactsJvm(unittest.TestCase):
    def test_jvm(self):
        with tempfile.TemporaryDirectory() as d:
            d = Path(d)
            (d / 'stub').mkdir()
            (d / 'stub/BuildConfig.java').write_text(STUB)
            srcs = [SRC / f'{n}.java' for n in ('DriverFacts', 'Readiness', 'Profile', 'Words')]
            r = subprocess.run(['javac', '-Xlint:all,-try', '-Werror', '-encoding', 'UTF-8', '-d', str(d / 'classes'), *map(str, srcs), str(TEST), str(d / 'stub/BuildConfig.java')],
                               capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            r = subprocess.run(['java', '-cp', str(d / 'classes'), 'dev.nxnative.android.DriverFactsJvmTest', str(FACTS)], capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertEqual(r.stdout.strip(), 'ok')


if __name__ == '__main__':
    unittest.main()
