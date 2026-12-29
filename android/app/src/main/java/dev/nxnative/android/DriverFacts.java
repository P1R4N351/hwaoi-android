package dev.nxnative.android;

import java.util.Arrays;
import java.util.Collections;
import java.util.List;
import java.util.Map;

/**
 * What the launcher keeps of a GPU driver's facts (the readiness check's answer, vka_readiness.c; GLES's strings before any check has run), per driver choice
 * (Prefs.rememberFacts, Prefs.facts): the Performance tab's chip names the system driver from them (Readiness.driverWord). Moved here from Recommend, whose
 * per-phone recommendations this APK's one profile never had. No Android classes: the JVM test runs it on the Mac.
 */
final class DriverFacts {
    private DriverFacts() {}

    /** The phone's own driver as a driver choice (GpuDriver.SYSTEM) */
    static final String SYSTEM = ":system";

    /** The facts kept: exact keys, and prefixes. The names (gpu.name, driver.name, driver.info, driver.custom) are not among them */
    static final List<String> FACT_KEYS = Collections.unmodifiableList(Arrays.asList("gpu.vendor", "gpu.device", "driver.id", "driver.version", "vk.api"));
    static final List<String> FACT_PREFIXES = Collections.unmodifiableList(Arrays.asList("feature.", "ext.", "limit."));

    static boolean factAllowed(String k) {
        if (FACT_KEYS.contains(k)) return true;
        for (String p : FACT_PREFIXES) if (k.startsWith(p) && k.length() > p.length()) return true;
        return false;
    }

    /** Whether the facts are a driver's real answer (a check that failed or did not run has no gpu.vendor) */
    static boolean known(Map<String, String> f) { return f != null && f.containsKey("gpu.vendor"); }

    /** What the launcher keeps of a readiness answer (the facts kept per driver), "" when it is no real answer */
    static String keep(String vulkan) {
        Map<String, String> f = Readiness.facts(vulkan);
        if (!known(f)) return "";
        StringBuilder s = new StringBuilder();
        for (Map.Entry<String, String> e : f.entrySet()) if (factAllowed(e.getKey())) s.append(e.getKey()).append('=').append(e.getValue()).append('\n');
        return s.toString();
    }

    /**
     * Facts of the phone's own driver from GLES, kept before any readiness check has run on it (a fresh install, or every start with a DM_VK_DRIVER line):
     * the GPU vendor's Vulkan ID from GL_VENDOR, and on Qualcomm's own driver, whose GL_VERSION carries "V@&lt;minor&gt;.&lt;patch&gt;" as its Vulkan driverVersion does
     * (512.&lt;minor&gt;.&lt;patch&gt;), driver.id 8 and that version; Mesa on an Adreno (Freedreno, Turnip's sibling) driver.id 13; Arm's own driver.id 9. "" for a vendor not
     * known here. The readiness check's own answer replaces them (Prefs.rememberFacts)
     */
    static String glFacts(String vendor, String version) {
        String v = vendor == null ? "" : vendor.trim().toLowerCase(java.util.Locale.ROOT), ver = version == null ? "" : version;
        long id = v.contains("qualcomm") ? 0x5143 : v.equals("arm") || v.startsWith("arm ") ? 0x13B5 : v.contains("imagination") ? 0x1010 : v.contains("samsung") ? 0x144D : 0;
        if (id == 0) return "";
        StringBuilder s = new StringBuilder("gpu.vendor=0x").append(Long.toHexString(id)).append('\n');
        java.util.regex.Matcher m = java.util.regex.Pattern.compile("V@0*(\\d+)\\.(\\d+)").matcher(ver);
        if (ver.contains("Mesa")) { if (id == 0x5143) s.append("driver.id=13\n"); }
        else if (id == 0x5143 && m.find()) {
            long minor = Long.parseLong(m.group(1)), patch = Long.parseLong(m.group(2));
            if (minor < 1024 && patch < 4096) s.append("driver.id=8\ndriver.version=0x").append(Long.toHexString(0x80000000L | minor << 12 | patch)).append('\n');
        } else if (id == 0x13B5) s.append("driver.id=9\n");
        return s.toString();
    }

    /**
     * The driver choice a start-up check probed, from its DM_VK_DRIVER line (null: none) and the one the launcher's choice adds (own; null for the system driver): the
     * launcher's choice when they agree, the system driver for an explicit "system" (or empty) line, else null (another driver picked by a user line: its facts are not kept)
     */
    static String probedChoice(String line, String own, String ownChoice) {
        if (java.util.Objects.equals(line, own)) return ownChoice;
        if (line != null && line.startsWith("DM_VK_DRIVER=")) {
            String v = line.substring("DM_VK_DRIVER=".length()).trim();
            if (v.isEmpty() || v.equalsIgnoreCase("system")) return SYSTEM;
        }
        return null;
    }
}
