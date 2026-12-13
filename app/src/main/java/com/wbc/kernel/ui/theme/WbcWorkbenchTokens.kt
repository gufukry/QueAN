package com.wbc.kernel.ui.theme

import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp

/**
 * Hallmark · genre: modern-minimal · macrostructure: Workbench
 * design-system: design.md · designed-as-app
 *
 * APK palette follows radar-broker/public/styles.css; Native tokens are independent.
 */
object WbcWorkbenchTokens {
    val Background = Color(0xFFF6F8FC)
    val Surface = Color(0xFFFAFBFD)
    val SurfaceAlt = Color(0xFFEEF3F9)
    val Card = Color(0xFFFFFFFF)
    val Track = Color(0xFFE0E7F0)
    val Edge = Color(0xFFE0E7F0)
    val Border = Color(0xFFCCD8E6)
    val Divider = Color(0xFFE0E7F0)
    val Text = Color(0xFF26394F)
    // Slightly deeper than radar's secondary ink to retain small-text contrast.
    val Muted = Color(0xFF607186)
    val Faint = Color(0xFF718197)
    val Accent = Color(0xFF5878A5)
    val AccentInk = Color(0xFFFFFFFF)
    val AccentHover = Color(0xFF6486B7)
    val AccentActive = Color(0xFF496A97)
    val AccentSoft = Color(0xFFE9EFF8)
    val HoverSoft = Color(0xFFF0F4FA)
    val Membrane = Color(0xFF7897C4)
    val Success = Color(0xFF37775B)
    val Warning = Color(0xFF936B32)
    val Danger = Color(0xFFAA5360)
    val DangerSoft = Color(0xFFF9EDEF)
    val DangerDark = Color(0xFF7A202A)
    val DangerInk = Color(0xFFFF8A95)
    val DarkBackground = Color(0xFF0C1726)
    val PanelCut = 20.dp
    val ControlCut = 12.dp
    val ChipCut = 8.dp
    const val MotionFastMillis = 100
    const val MotionNormalMillis = 180
    const val MotionSheetMillis = 220
}
