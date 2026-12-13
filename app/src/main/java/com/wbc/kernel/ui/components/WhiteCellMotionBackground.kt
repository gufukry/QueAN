package com.wbc.kernel.ui.components

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxScope
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import com.wbc.kernel.ui.theme.WbcWorkbenchTokens

/**
 * Static low-contrast workbench field shared by the launcher and terminal.
 * Motion and oversized biological decoration were removed so the background
 * never competes with form fields or status information.
 */
@Composable
fun WhiteCellMotionBackground(
    modifier: Modifier = Modifier,
    dark: Boolean = false,
    content: @Composable BoxScope.() -> Unit = {},
) {
    val background = if (dark) WbcWorkbenchTokens.DarkBackground else WbcWorkbenchTokens.Background
    val rule = if (dark) WbcWorkbenchTokens.Border.copy(alpha = 0.09f) else WbcWorkbenchTokens.Edge.copy(alpha = 0.20f)
    val accent = if (dark) WbcWorkbenchTokens.AccentHover.copy(alpha = 0.10f) else WbcWorkbenchTokens.Accent.copy(alpha = 0.055f)

    Box(modifier = modifier.fillMaxSize().background(background)) {
        Canvas(Modifier.fillMaxSize()) {
            val step = size.minDimension.coerceAtLeast(1f) / 8f
            var x = step
            while (x < size.width) {
                drawLine(rule, Offset(x, 0f), Offset(x, size.height), strokeWidth = 1f)
                x += step
            }
            var y = step
            while (y < size.height) {
                drawLine(rule, Offset(0f, y), Offset(size.width, y), strokeWidth = 1f)
                y += step
            }

            val radius = size.minDimension * 0.19f
            drawCircle(
                color = accent,
                radius = radius,
                center = Offset(size.width * 0.90f, size.height * 0.18f),
                style = androidx.compose.ui.graphics.drawscope.Stroke(width = 1.2f),
            )
            drawCircle(
                color = accent.copy(alpha = accent.alpha * 0.72f),
                radius = radius * 0.72f,
                center = Offset(size.width * 0.08f, size.height * 0.86f),
                style = androidx.compose.ui.graphics.drawscope.Stroke(width = 1f),
            )
        }
        content()
    }
}