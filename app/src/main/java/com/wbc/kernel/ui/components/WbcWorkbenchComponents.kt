package com.wbc.kernel.ui.components

import androidx.compose.animation.core.animateFloatAsState
import androidx.compose.animation.core.tween
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.interaction.collectIsPressedAsState
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ColumnScope
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.RowScope
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.scale
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.wbc.kernel.ui.theme.WbcWorkbenchTokens

/** Shared APK surfaces using the radar's quiet blue-white visual language. */
@Composable
fun WorkbenchPanel(
    modifier: Modifier = Modifier,
    reverse: Boolean = false,
    content: @Composable ColumnScope.() -> Unit,
) {
    val shape = if (reverse) CellShapes.reversePanel() else CellShapes.panel()
    Column(
        modifier = modifier
            .clip(shape)
            .background(WbcWorkbenchTokens.Card)
            .border(1.dp, WbcWorkbenchTokens.Edge, shape)
            .padding(20.dp),
        content = content,
    )
}

@Composable
fun WorkbenchStatusBadge(
    label: String,
    color: Color,
    modifier: Modifier = Modifier,
) {
    Row(
        modifier = modifier
            .clip(CellShapes.control(WbcWorkbenchTokens.ChipCut))
            .background(color.copy(alpha = 0.10f))
            .padding(horizontal = 10.dp, vertical = 7.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Box(Modifier.size(7.dp).clip(CellShapes.control(3.dp)).background(color))
        Spacer(Modifier.width(7.dp))
        androidx.compose.material3.Text(
            label,
            color = color,
            fontSize = 11.sp,
            fontWeight = FontWeight.SemiBold,
            maxLines = 1,
        )
    }
}

@Composable
fun WorkbenchActionRow(
    title: String,
    subtitle: String,
    icon: @Composable () -> Unit,
    onClick: () -> Unit,
    modifier: Modifier = Modifier,
    trailing: (@Composable RowScope.() -> Unit)? = null,
) {
    val source = remember { MutableInteractionSource() }
    val pressed by source.collectIsPressedAsState()
    val scale by animateFloatAsState(
        targetValue = if (pressed) 0.985f else 1f,
        animationSpec = tween(WbcWorkbenchTokens.MotionFastMillis),
        label = "workbench-action-press",
    )
    Row(
        modifier = modifier
            .fillMaxWidth()
            .scale(scale)
            .clip(CellShapes.control())
            .background(WbcWorkbenchTokens.Surface)
            .clickable(interactionSource = source, indication = null, onClick = onClick)
            .heightIn(min = 58.dp)
            .padding(horizontal = 12.dp, vertical = 10.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Box(
            modifier = Modifier
                .size(36.dp)
                .clip(CellShapes.icon)
                .background(WbcWorkbenchTokens.AccentSoft),
            contentAlignment = Alignment.Center,
        ) { icon() }
        Spacer(Modifier.width(12.dp))
        Column(modifier = Modifier.weight(1f), verticalArrangement = Arrangement.Center) {
            androidx.compose.material3.Text(
                title,
                color = WbcWorkbenchTokens.Text,
                fontSize = 14.sp,
                fontWeight = FontWeight.SemiBold,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
            )
            androidx.compose.material3.Text(
                subtitle,
                color = WbcWorkbenchTokens.Muted,
                fontSize = 11.sp,
                maxLines = 2,
                overflow = TextOverflow.Ellipsis,
            )
        }
        if (trailing != null) {
            Spacer(Modifier.width(10.dp))
            trailing()
        }
    }
}
