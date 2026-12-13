package com.wbc.kernel.util

import android.os.Build
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext

/**
 * Snapshot of the running Android kernel and device characteristics.
 *
 * The driver matcher uses these fields to score driver candidates. Kernel
 * series 4 / 5 / 6 are exposed via [series]; the exact kernel triple
 * (major, minor, patch) lets us prefer an exact match.
 */
data class KernelInfo(
    val raw: String,
    val major: Int,
    val minor: Int,
    val patch: Int,
    val brand: String,
    val manufacturer: String,
    val model: String,
    val androidRelease: String,
    val androidSdk: Int,
    val isPixel: Boolean,
    val isOppoFamily: Boolean
) {
    val series: Int get() = major
    val versionLabel: String get() = "$major.$minor.$patch"
    val majorMinorLabel: String get() = "$major.$minor"

    val seriesLabel: String
        get() = when (major) {
            4 -> "4 系列内核"
            5 -> "5 系列内核"
            6 -> "6 系列内核"
            else -> "${major}.x 内核"
        }

    val deviceLabel: String
        get() {
            val mfr = manufacturer.takeIf { it.isNotBlank() } ?: brand
            val mdl = model.takeIf { it.isNotBlank() } ?: Build.DEVICE
            return "$mfr $mdl".trim()
        }
}

object KernelDetector {

    /**
     * Probe the running kernel via `uname -r` (root shell). Falls back to
     * [System.getProperty("os.version")] when root is unavailable. Build/Brand
     * fields come from the standard Android [Build] class — no root needed.
     */
    suspend fun detect(): KernelInfo = withContext(Dispatchers.IO) {
        val raw = readKernelRelease()
        val (major, minor, patch) = parseKernelTriple(raw)
        val brand = (Build.BRAND ?: "").trim()
        val manufacturer = (Build.MANUFACTURER ?: "").trim()
        val model = (Build.MODEL ?: "").trim()
        val brandLower = brand.lowercase()
        val mfrLower = manufacturer.lowercase()
        val isPixel = brandLower == "google" || mfrLower == "google" || model.lowercase().contains("pixel")
        val isOppoFamily = listOf("oppo", "realme", "oneplus").any { tag ->
            brandLower.contains(tag) || mfrLower.contains(tag)
        }
        KernelInfo(
            raw = raw,
            major = major,
            minor = minor,
            patch = patch,
            brand = brand,
            manufacturer = manufacturer,
            model = model,
            androidRelease = (Build.VERSION.RELEASE ?: "").trim(),
            androidSdk = Build.VERSION.SDK_INT,
            isPixel = isPixel,
            isOppoFamily = isOppoFamily
        )
    }

    private suspend fun readKernelRelease(): String {
        val viaRoot = runCatching {
            val r = ShellUtils.execRoot("uname -r")
            if (r.exitCode == 0) r.stdout.trim() else ""
        }.getOrDefault("")
        if (viaRoot.isNotBlank()) return viaRoot
        val osVer = System.getProperty("os.version")?.trim().orEmpty()
        return osVer
    }

    private val triplePattern = Regex("""(\d+)\.(\d+)\.(\d+)""")

    private fun parseKernelTriple(raw: String): Triple<Int, Int, Int> {
        val m = triplePattern.find(raw) ?: return Triple(0, 0, 0)
        val major = m.groupValues[1].toIntOrNull() ?: 0
        val minor = m.groupValues[2].toIntOrNull() ?: 0
        val patch = m.groupValues[3].toIntOrNull() ?: 0
        return Triple(major, minor, patch)
    }
}
