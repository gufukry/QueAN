package com.wbc.kernel.ui.theme

import com.wbc.kernel.ui.theme.WbcWorkbenchTokens

import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color

private val DarkColorScheme = darkColorScheme(
    primary = WbcWorkbenchTokens.AccentHover,
    secondary = WbcWorkbenchTokens.Membrane,
    tertiary = WbcWorkbenchTokens.Accent,
    background = WbcWorkbenchTokens.DarkBackground,
    surface = WbcWorkbenchTokens.Text,
    onPrimary = Color.White,
    onSecondary = WbcWorkbenchTokens.Text,
    onBackground = CellWhite,
    onSurface = CellWhite,
    error = WbcWorkbenchTokens.DangerInk,
)

private val LightColorScheme = lightColorScheme(
    primary = WbcWorkbenchTokens.Accent,
    secondary = WbcWorkbenchTokens.Membrane,
    tertiary = WbcWorkbenchTokens.Accent,
    background = WbcWorkbenchTokens.Background,
    surface = WbcWorkbenchTokens.Surface,
    onPrimary = Color.White,
    onSecondary = WbcWorkbenchTokens.Text,
    onBackground = WbcWorkbenchTokens.Text,
    onSurface = WbcWorkbenchTokens.Text,
    error = WbcWorkbenchTokens.Danger,
)

@Composable
fun TitanKernelTheme(
    darkTheme: Boolean = false,
    @Suppress("UNUSED_PARAMETER") dynamicColor: Boolean = false,
    content: @Composable () -> Unit,
) {
    MaterialTheme(
        colorScheme = if (darkTheme) DarkColorScheme else LightColorScheme,
        typography = Typography,
        content = content,
    )
}
