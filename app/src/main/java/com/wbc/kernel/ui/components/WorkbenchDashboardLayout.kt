package com.wbc.kernel.ui.components

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp

/** Presentation only: slots own their content; this layout owns width and scrolling. */
@Composable
internal fun WorkbenchDashboardLayout(
    modifier: Modifier = Modifier,
    bottomClearance: Dp = 20.dp,
    header: @Composable (compact: Boolean) -> Unit,
    primary: @Composable () -> Unit,
    secondary: @Composable () -> Unit,
) {
    val scrollState = rememberScrollState()
    val fontScale = LocalDensity.current.fontScale.coerceAtLeast(1f)
    BoxWithConstraints(modifier = modifier.fillMaxSize()) {
        // Window width, rather than orientation, also handles split-screen and resizing.
        val wide = maxWidth >= 840.dp * fontScale
        val compact = maxHeight < 480.dp
        val pageInset = if (maxWidth < 400.dp || compact) 16.dp else 24.dp
        val sectionGap = if (compact) 12.dp else 20.dp
        Column(
            modifier = Modifier.fillMaxSize().verticalScroll(scrollState)
                .padding(start = pageInset, end = pageInset, top = 16.dp, bottom = bottomClearance),
            horizontalAlignment = Alignment.CenterHorizontally,
            verticalArrangement = Arrangement.spacedBy(sectionGap),
        ) {
            Column(
                modifier = Modifier.widthIn(max = if (wide) 1120.dp else 560.dp).fillMaxWidth(),
                verticalArrangement = Arrangement.spacedBy(sectionGap),
            ) {
                header(wide || compact)
                if (wide) {
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.spacedBy(24.dp),
                        verticalAlignment = Alignment.Top,
                    ) {
                        // Weight must be on Row's direct children. Never pass it through
                        // an animation's Column inside an unbounded vertical scroll area.
                        Box(Modifier.weight(1.08f), propagateMinConstraints = true) { primary() }
                        Box(Modifier.weight(0.92f), propagateMinConstraints = true) { secondary() }
                    }
                } else {
                    primary()
                    secondary()
                }
            }
        }
    }
}
