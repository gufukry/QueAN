package com.wbc.kernel.ui.theme

import android.content.Context
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color

object ThemeStore {
    val accent: Color get() = WbcWorkbenchTokens.Accent
    val nucleus: Color get() = WbcWorkbenchTokens.Accent
    val membrane: Color get() = WbcWorkbenchTokens.Membrane
    val isDark: Boolean get() = false

    fun init(@Suppress("UNUSED_PARAMETER") context: Context) = Unit

    @Composable
    fun SyncSystemDarkness() = Unit

    val pageBg: Color get() = WbcWorkbenchTokens.Background
    val cardSurface: Color get() = WbcWorkbenchTokens.Card
    val surfaceVariant: Color get() = WbcWorkbenchTokens.SurfaceAlt
    val textPrimary: Color get() = WbcWorkbenchTokens.Text
    val textSecondary: Color get() = WbcWorkbenchTokens.Muted
    val divider: Color get() = WbcWorkbenchTokens.Divider
    val cardBorder: Color get() = WbcWorkbenchTokens.Edge
    val chipFill: Color get() = WbcWorkbenchTokens.AccentSoft

    fun tile(@Suppress("UNUSED_PARAMETER") brand: Color): Color = WbcWorkbenchTokens.HoverSoft
}