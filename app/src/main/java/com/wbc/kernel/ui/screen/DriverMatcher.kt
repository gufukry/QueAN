package com.wbc.kernel.ui.screen

import com.wbc.kernel.config.NativeDriverKind
import com.wbc.kernel.util.KernelInfo

data class DriverCandidate(
    val title: String,
    val pack: String,
    val assetPath: String,
    val matchedVersion: String,
    val confidence: Int,
    val reason: String,
    val driverKind: NativeDriverKind,
    val detached: Boolean = true,
) {
    fun toLaunch(): TerminalLaunch = TerminalLaunch.singleAsset(
        title = "$pack · $matchedVersion",
        assetName = assetPath,
        driverKind = driverKind,
        detached = detached,
    )

    val confidenceLabel: String
        get() = when {
            confidence >= 90 -> "精确适配"
            confidence >= 70 -> "推荐"
            else -> "兼容候选"
        }
}

object DriverMatcher {
    /** No driver payloads are bundled, so automatic matching never yields a candidate. */
    @Suppress("UNUSED_PARAMETER")
    fun match(info: KernelInfo): List<DriverCandidate> = emptyList()
}
