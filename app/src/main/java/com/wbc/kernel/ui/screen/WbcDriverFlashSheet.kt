package com.wbc.kernel.ui.screen

import androidx.compose.animation.AnimatedContent
import androidx.compose.animation.core.FastOutSlowInEasing
import androidx.compose.animation.core.RepeatMode
import androidx.compose.animation.core.animateFloat
import androidx.compose.animation.core.animateFloatAsState
import androidx.compose.animation.core.infiniteRepeatable
import androidx.compose.animation.core.rememberInfiniteTransition
import androidx.compose.animation.core.tween
import androidx.compose.animation.fadeIn
import androidx.compose.animation.fadeOut
import androidx.compose.animation.slideInHorizontally
import androidx.compose.animation.slideOutHorizontally
import androidx.compose.animation.togetherWith
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.navigationBarsPadding
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.statusBarsPadding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.LazyRow
import androidx.compose.foundation.lazy.itemsIndexed
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.compose.ui.window.Dialog
import androidx.compose.ui.window.DialogProperties
import com.wbc.kernel.ui.theme.WbcWorkbenchTokens
import kotlin.math.sin

private val FlashInk: Color get() = WbcWorkbenchTokens.Text
private val FlashMuted: Color get() = WbcWorkbenchTokens.Muted
private val FlashPaper: Color get() = WbcWorkbenchTokens.Surface
private val FlashLine: Color get() = WbcWorkbenchTokens.Divider
private val FlashRed: Color get() = WbcWorkbenchTokens.Accent
private val FlashPurple: Color get() = WbcWorkbenchTokens.AccentHover
private val FlashBlue: Color get() = WbcWorkbenchTokens.Membrane

@Composable
internal fun WbcDriverFlashSheet(
    onDismiss: () -> Unit,
    onPick: (TerminalLaunch) -> Unit,
    onManualExport: (DriverEntry) -> Unit,
) {
    val defaultCategory = remember { DriverCatalog.categories.first() }
    var selectedCategory by remember { mutableStateOf(defaultCategory) }

    Dialog(
        onDismissRequest = onDismiss,
        properties = DialogProperties(
            usePlatformDefaultWidth = false,
            decorFitsSystemWindows = false,
        ),
    ) {
        Box(
            modifier = Modifier
                .fillMaxSize()
                .background(FlashPaper),
        ) {
            FlashMembrane(modifier = Modifier.fillMaxSize())
            Column(
                modifier = Modifier
                    .fillMaxSize()
                    .statusBarsPadding()
                    .navigationBarsPadding(),
            ) {
                FlashHeader(category = selectedCategory, onClose = onDismiss)
                FlashCategoryRail(
                    selected = selectedCategory,
                    onSelect = { selectedCategory = it },
                )
                HorizontalDivider(color = FlashLine, thickness = 1.dp)
                AnimatedContent(
                    targetState = selectedCategory,
                    modifier = Modifier.weight(1f),
                    transitionSpec = {
                        (slideInHorizontally(tween(260, easing = FastOutSlowInEasing)) { it / 8 } +
                            fadeIn(tween(190))) togetherWith
                            (slideOutHorizontally(tween(180)) { -it / 12 } + fadeOut(tween(140)))
                    },
                    label = "wbc-driver-category",
                ) { category ->
                    DriverVersionLane(
                        category = category,
                        onPick = onPick,
                        onManualExport = onManualExport,
                    )
                }
                FlashFooter(category = selectedCategory)
            }
        }
    }
}

@Composable
private fun FlashHeader(category: DriverCategory, onClose: () -> Unit) {
    val motion = rememberInfiniteTransition(label = "flash-header-motion")
    val phase by motion.animateFloat(
        initialValue = 0f,
        targetValue = 1f,
        animationSpec = infiniteRepeatable(tween(2600), repeatMode = RepeatMode.Reverse),
        label = "flash-header-phase",
    )
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .padding(horizontal = 20.dp, vertical = 15.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Box(modifier = Modifier.size(52.dp), contentAlignment = Alignment.Center) {
            Canvas(Modifier.fillMaxSize()) {
                drawCircle(FlashBlue.copy(alpha = 0.42f), size.minDimension * 0.46f)
                drawCircle(
                    FlashRed.copy(alpha = 0.58f + phase * 0.18f),
                    size.minDimension * (0.30f + phase * 0.025f),
                    style = Stroke(2.dp.toPx()),
                )
                drawCircle(FlashPurple, size.minDimension * 0.10f, Offset(size.width * 0.42f, size.height * 0.45f))
                drawCircle(FlashRed, size.minDimension * 0.06f, Offset(size.width * 0.60f, size.height * 0.58f))
            }
        }
        Spacer(Modifier.width(13.dp))
        Column(modifier = Modifier.weight(1f)) {
            Text("培养株接种舱", color = FlashInk, fontSize = 21.sp, fontWeight = FontWeight.Black)
            Spacer(Modifier.height(4.dp))
            Text(
                "${category.title} · ${category.totalEntries} 个接种节点",
                color = FlashMuted,
                fontSize = 12.sp,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
            )
        }
        Box(
            modifier = Modifier
                .size(42.dp)
                .clip(CircleShape)
                .clickable(onClick = onClose),
            contentAlignment = Alignment.Center,
        ) {
            Canvas(Modifier.size(18.dp)) {
                drawLine(FlashInk, Offset(2f, 2f), Offset(size.width - 2f, size.height - 2f), 2.dp.toPx())
                drawLine(FlashInk, Offset(size.width - 2f, 2f), Offset(2f, size.height - 2f), 2.dp.toPx())
            }
        }
    }
}

@Composable
private fun FlashCategoryRail(selected: DriverCategory, onSelect: (DriverCategory) -> Unit) {
    LazyRow(
        modifier = Modifier.fillMaxWidth(),
        contentPadding = PaddingValues(horizontal = 20.dp),
        horizontalArrangement = Arrangement.spacedBy(24.dp),
    ) {
        itemsIndexed(DriverCatalog.categories, key = { _, category -> category.id }) { index, category ->
            val active = category.id == selected.id
            Column(
                modifier = Modifier
                    .width(112.dp)
                    .clickable { onSelect(category) }
                    .padding(top = 7.dp),
            ) {
                Text(
                    text = "${(index + 1).toString().padStart(2, '0')}",
                    color = if (active) FlashRed else FlashMuted.copy(alpha = 0.52f),
                    fontSize = 10.sp,
                    fontWeight = FontWeight.Black,
                )
                Spacer(Modifier.height(5.dp))
                Text(
                    text = category.title,
                    color = if (active) FlashInk else FlashMuted,
                    fontSize = 13.sp,
                    fontWeight = if (active) FontWeight.ExtraBold else FontWeight.Medium,
                    maxLines = 1,
                    overflow = TextOverflow.Ellipsis,
                )
                Spacer(Modifier.height(8.dp))
                Box(
                    Modifier
                        .fillMaxWidth()
                        .height(if (active) 3.dp else 1.dp)
                        .background(if (active) FlashRed else FlashLine),
                )
            }
        }
    }
}

@Composable
private fun DriverVersionLane(
    category: DriverCategory,
    onPick: (TerminalLaunch) -> Unit,
    onManualExport: (DriverEntry) -> Unit,
) {
    val entries = remember(category) { category.groups.flatMap { it.entries } }
    LazyColumn(
        modifier = Modifier.fillMaxSize(),
        contentPadding = PaddingValues(horizontal = 20.dp, vertical = 18.dp),
    ) {
        item {
            Text(category.subtitle, color = FlashMuted, fontSize = 12.sp)
            Spacer(Modifier.height(12.dp))
            Text("选择接种节点", color = FlashInk, fontSize = 24.sp, fontWeight = FontWeight.Black)
            Spacer(Modifier.height(4.dp))
            Text("选择匹配版本，将培养株植入 WBC 运行环境", color = FlashMuted, fontSize = 12.sp)
            Spacer(Modifier.height(14.dp))
        }
        itemsIndexed(entries, key = { _, entry -> "${category.id}:${entry.title}" }) { index, entry ->
            FlashEntryNode(
                index = index,
                entry = entry,
                onClick = {
                    val export = entry.manualExport
                    if (export != null) onManualExport(entry) else entry.build?.invoke()?.let(onPick)
                },
            )
        }
    }
}

@Composable
private fun FlashEntryNode(index: Int, entry: DriverEntry, onClick: () -> Unit) {
    val appeared by animateFloatAsState(
        targetValue = 1f,
        animationSpec = tween(360, delayMillis = (index * 26).coerceAtMost(420), easing = FastOutSlowInEasing),
        label = "flash-entry-appear",
    )
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .alpha(appeared)
            .clickable(onClick = onClick)
            .padding(vertical = 10.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Column(modifier = Modifier.width(34.dp), horizontalAlignment = Alignment.CenterHorizontally) {
            Box(
                Modifier
                    .size(if (index == 0) 14.dp else 10.dp)
                    .clip(CircleShape)
                    .background(if (index == 0) FlashRed else FlashLine),
            )
            if (index != 0) {
                Spacer(Modifier.height(6.dp))
                Box(Modifier.width(1.dp).height(25.dp).background(FlashLine))
            }
        }
        Spacer(Modifier.width(12.dp))
        Column(modifier = Modifier.weight(1f)) {
            Text(entry.title, color = FlashInk, fontSize = 15.sp, fontWeight = FontWeight.Bold)
            Spacer(Modifier.height(3.dp))
            Text(entry.subtitle, color = FlashMuted, fontSize = 12.sp, maxLines = 1, overflow = TextOverflow.Ellipsis)
        }
        Text(
            text = if (entry.manualExport != null) "释放" else "接种",
            color = FlashRed,
            fontSize = 12.sp,
            fontWeight = FontWeight.Bold,
        )
        Spacer(Modifier.width(10.dp))
        Canvas(Modifier.size(17.dp)) {
            drawLine(FlashRed, Offset(2f, size.height / 2f), Offset(size.width - 3f, size.height / 2f), 2.dp.toPx())
            drawLine(FlashRed, Offset(size.width - 6f, size.height / 2f - 4.dp.toPx()), Offset(size.width - 2f, size.height / 2f), 2.dp.toPx())
            drawLine(FlashRed, Offset(size.width - 6f, size.height / 2f + 4.dp.toPx()), Offset(size.width - 2f, size.height / 2f), 2.dp.toPx())
        }
    }
    HorizontalDivider(color = FlashLine, thickness = 1.dp)
}

@Composable
private fun FlashFooter(category: DriverCategory) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .background(Color.White.copy(alpha = 0.94f))
            .padding(horizontal = 20.dp, vertical = 13.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Box(Modifier.size(8.dp).clip(CircleShape).background(FlashRed))
        Spacer(Modifier.width(9.dp))
        Text(
            text = "WBC 培养舱活性在线 · ${category.title}",
            color = FlashMuted,
            fontSize = 11.sp,
            maxLines = 1,
            overflow = TextOverflow.Ellipsis,
        )
    }
}

@Composable
private fun FlashMembrane(modifier: Modifier = Modifier) {
    val motion = rememberInfiniteTransition(label = "flash-membrane-motion")
    val phase by motion.animateFloat(
        initialValue = 0f,
        targetValue = 1f,
        animationSpec = infiniteRepeatable(tween(7200), repeatMode = RepeatMode.Restart),
        label = "flash-membrane-phase",
    )
    Canvas(modifier.alpha(0.32f)) {
        val y = size.height * 0.30f
        val path = Path().apply {
            moveTo(0f, y)
            repeat(14) { point ->
                val x = size.width * (point + 1) / 14f
                lineTo(x, y + sin((point / 2f + phase * 2f) * Math.PI).toFloat() * 8.dp.toPx())
            }
        }
        drawPath(path, FlashBlue, style = Stroke(1.dp.toPx()))
    }
}
