package com.wbc.kernel.ui.screen

import com.wbc.kernel.config.NativeDriverKind

/**
 * Placeholder driver catalog. No driver payloads are bundled with this
 * repository, so the driver pages expose a single "待添加" entry instead of
 * real driver names.
 */
object DriverCatalog {
    val categories: List<DriverCategory> = listOf(
        DriverCategory(
            id = "pending",
            title = "待添加",
            subtitle = "暂无可用驱动",
            iconKind = DriverIconKind.Chip,
            groups = listOf(
                DriverGroup(
                    title = null,
                    entries = listOf(
                        DriverEntry(
                            title = "待添加",
                            subtitle = "驱动待添加",
                            driverKind = NativeDriverKind.Unknown,
                            build = null,
                        )
                    )
                )
            ),
        )
    )

    fun byId(id: String): DriverCategory? = categories.firstOrNull { it.id == id }
}

data class DriverCategory(
    val id: String,
    val title: String,
    val subtitle: String,
    val iconKind: DriverIconKind,
    val groups: List<DriverGroup>
) {
    val totalEntries: Int get() = groups.sumOf { it.entries.size }
}

data class DriverGroup(
    val title: String?,
    val entries: List<DriverEntry>
)

data class DriverEntry(
    val title: String,
    val subtitle: String,
    val driverKind: NativeDriverKind,
    val build: (() -> TerminalLaunch)? = null,
    val manualExport: ManualDriverExport? = null
)

data class ManualDriverExport(
    val folder: String,
    val files: List<String>,
    val targetName: String,
    val notice: String
)

enum class DriverIconKind { Chip }
