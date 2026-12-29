package dev.nxnative.android;

import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.Map;

/**
 * DriverFacts (a GPU driver's facts as the launcher keeps them) on the JVM: what is kept of a readiness answer, the stand-in facts from GLES's strings and the driver
 * choice a start-up check probed. args[0]: the tested phone's readiness facts (honor-pnm-n49.readiness.txt). Prints "ok" or throws
 */
public final class DriverFactsJvmTest {
    private static void check(boolean c, String what) { if (!c) throw new AssertionError(what); }

    public static void main(String[] args) throws Exception {
        String answer = new String(Files.readAllBytes(Paths.get(args[0])), StandardCharsets.UTF_8);
        Map<String, String> honor = Readiness.facts(answer);
        check(DriverFacts.known(honor) && "8".equals(honor.get("driver.id")), "the tested phone's facts: " + honor.get("driver.id"));

        // What is kept of a readiness answer: the facts, no names
        Map<String, String> k = Readiness.facts(DriverFacts.keep(answer));
        check(k.get("driver.id").equals("8") && k.containsKey("gpu.device") && k.containsKey("ext.VK_EXT_mesh_shader") && !k.containsKey("gpu.name") && !k.containsKey("driver.name")
              && !k.containsKey("driver.info"), "kept facts: " + k.keySet());
        check(DriverFacts.keep("unchecked=no answer").isEmpty() && DriverFacts.keep(null).isEmpty(), "no real answer: nothing kept");

        // GLES's strings stand in for the phone's own driver until a readiness check has answered on it
        String gl = DriverFacts.glFacts("Qualcomm", "OpenGL ES 3.2 V@0842.44 (GIT@718a07726a, Ic95db9d944, 1780021672) (Date:05/29/26)");
        check(gl.equals("gpu.vendor=0x5143\ndriver.id=8\ndriver.version=0x8034a02c\n"), "Qualcomm's own driver from GLES: " + gl);
        check(DriverFacts.keep(gl).equals(gl), "kept as they are");
        Map<String, String> gf = Readiness.facts(DriverFacts.keep(gl));
        check(gf.get("driver.version").equals(honor.get("driver.version")) && gf.get("gpu.vendor").equals(honor.get("gpu.vendor")) && gf.get("driver.id").equals(honor.get("driver.id")),
              "the same vendor, driver ID and version the readiness check reports on the tested phone");
        check(DriverFacts.glFacts("Qualcomm", "OpenGL ES 3.2 Mesa 25.1.0").equals("gpu.vendor=0x5143\ndriver.id=13\n"), "Mesa on an Adreno");
        check(DriverFacts.glFacts("ARM", "OpenGL ES 3.2 v1.r44p0-01eac0").equals("gpu.vendor=0x13b5\ndriver.id=9\n"), "Arm's own driver");
        check(DriverFacts.glFacts("Google", "x").isEmpty() && DriverFacts.glFacts(null, null).isEmpty() && DriverFacts.keep("").isEmpty(), "an unknown vendor: nothing");

        // The start-up check's driver choice: an explicit DM_VK_DRIVER=system line probes the system driver, so its facts are kept
        check(DriverFacts.SYSTEM.equals(DriverFacts.probedChoice("DM_VK_DRIVER=system", null, DriverFacts.SYSTEM)), "system line, system choice");
        check(DriverFacts.SYSTEM.equals(DriverFacts.probedChoice("DM_VK_DRIVER=system", "DM_VK_DRIVER=/d/turnip", "turnip")) && DriverFacts.SYSTEM.equals(DriverFacts.probedChoice("DM_VK_DRIVER=", null, DriverFacts.SYSTEM)),
              "an explicit system line wins over the launcher's driver");
        check(DriverFacts.SYSTEM.equals(DriverFacts.probedChoice(null, null, DriverFacts.SYSTEM)) && "turnip".equals(DriverFacts.probedChoice("DM_VK_DRIVER=/d/turnip", "DM_VK_DRIVER=/d/turnip", "turnip")),
              "the launcher's own choice");
        check(DriverFacts.probedChoice("DM_VK_DRIVER=/d/other", null, DriverFacts.SYSTEM) == null, "another driver from a user line: its facts are not kept");
        System.out.println("ok");
    }
}
