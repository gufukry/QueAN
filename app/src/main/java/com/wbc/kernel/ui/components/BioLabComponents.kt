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
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.material3.Text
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

private val BioInk: Color get() = WbcWorkbenchTokens.Text
private val BioMuted: Color get() = WbcWorkbenchTokens.Muted
private val BioRed: Color get() = WbcWorkbenchTokens.Accent
private val BioBlue: Color get() = WbcWorkbenchTokens.Membrane

@Composable
fun BioPageHeader(
    code: String,
    title: String,
    subtitle: String,
    onBack: (() -> Unit)? = null,
    trailing: @Composable (() -> Unit)? = null,
    dark: Boolean = false,
) {
    val ink = if (dark) WbcWorkbenchTokens.AccentInk else BioInk
    val muted = if (dark) WbcWorkbenchTokens.Faint else BioMuted
    val rail = if (dark) WbcWorkbenchTokens.AccentHover else BioRed
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .padding(horizontal = 20.dp, vertical = 16.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Column(
            modifier = Modifier.width(48.dp),
            horizontalAlignment = Alignment.CenterHorizontally,
        ) {
            Text(code, color = rail, fontSize = 11.sp, fontWeight = FontWeight.ExtraBold)
            Spacer(Modifier.height(6.dp))
            Box(Modifier.width(28.dp).height(2.dp).background(rail))
            Spacer(Modifier.height(7.dp))
            Row(horizontalArrangement = Arrangement.spacedBy(4.dp)) {
                repeat(3) { index ->
                    Box(
                        Modifier
                            .size(if (index == 0) 7.dp else 5.dp)
                            .clip(CircleShape)
                            .background(if (index == 0) rail else BioBlue),
                    )
                }
            }
        }
        Spacer(Modifier.width(12.dp))
        Column(modifier = Modifier.weight(1f)) {
            Text(
                title,
                color = ink,
                fontSize = 21.sp,
                fontWeight = FontWeight.ExtraBold,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
            )
            Spacer(Modifier.height(3.dp))
            Text(
                subtitle,
                color = muted,
                fontSize = 12.sp,
                maxLines = 2,
                overflow = TextOverflow.Ellipsis,
            )
        }
        if (trailing != null) {
            Spacer(Modifier.width(10.dp))
            trailing()
        }
        if (onBack != null) {
            Spacer(Modifier.width(10.dp))
            BioCommandButton(text = "返回实验台", onClick = onBack, dark = dark)
        }
    }
}

@Composable
fun BioSectionLabel(
    code: String,
    title: String,
    modifier: Modifier = Modifier,
    dark: Boolean = false,
) {
    Row(
        modifier = modifier.fillMaxWidth(),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Text(
            code,
            color = if (dark) WbcWorkbenchTokens.AccentHover else BioRed,
            fontSize = 10.sp,
            fontWeight = FontWeight.ExtraBold,
        )
        Spacer(Modifier.width(8.dp))
        Box(
            Modifier
                .width(22.dp)
                .height(1.dp)
                .background(if (dark) WbcWorkbenchTokens.Border else WbcWorkbenchTokens.Divider),
        )
        Spacer(Modifier.width(8.dp))
        Text(
            title,
            color = if (dark) WbcWorkbenchTokens.AccentInk else BioInk,
            fontSize = 13.sp,
            fontWeight = FontWeight.Bold,
        )
    }
}

@Composable
fun BioCommandButton(
    text: String,
    onClick: () -> Unit,
    modifier: Modifier = Modifier,
    primary: Boolean = false,
    danger: Boolean = false,
    dark: Boolean = false,
) {
    val interaction = remember { MutableInteractionSource() }
    val pressed by interaction.collectIsPressedAsState()
    val scale by animateFloatAsState(
        targetValue = if (pressed) 0.985f else 1f,
        animationSpec = tween(WbcWorkbenchTokens.MotionFastMillis),
        label = "bio-command-scale",
    )
    val fill = when {
        danger -> WbcWorkbenchTokens.Danger.copy(alpha = 0.10f)
        primary -> BioRed
        dark -> WbcWorkbenchTokens.Text
        else -> WbcWorkbenchTokens.Surface
    }
    val content = when {
        danger -> WbcWorkbenchTokens.Danger
        primary -> Color.White
        dark -> WbcWorkbenchTokens.AccentInk
        else -> BioInk
    }
    Box(
        modifier = modifier
            .scale(scale)
            .height(38.dp)
            .clip(CellShapes.control())
            .background(fill)
            .border(
                1.dp,
                if (primary) WbcWorkbenchTokens.AccentActive else if (dark) WbcWorkbenchTokens.Border else WbcWorkbenchTokens.Edge,
                CellShapes.control(),
            )
            .clickable(interactionSource = interaction, indication = null, onClick = onClick)
            .padding(horizontal = 13.dp),
        contentAlignment = Alignment.Center,
    ) {
        Text(text, color = content, fontSize = 12.sp, fontWeight = FontWeight.Bold, maxLines = 1)
    }
}
