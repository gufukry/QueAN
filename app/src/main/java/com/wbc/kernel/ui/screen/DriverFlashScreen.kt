package com.wbc.kernel.ui.screen

import androidx.activity.compose.BackHandler
import androidx.compose.animation.AnimatedContent
import androidx.compose.animation.fadeIn
import androidx.compose.animation.fadeOut
import androidx.compose.animation.slideInHorizontally
import androidx.compose.animation.slideOutHorizontally
import androidx.compose.animation.togetherWith
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Text
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.shadow
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.tooling.preview.Preview
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.compose.ui.window.Dialog
import com.wbc.kernel.config.NativeDriverKind
import com.wbc.kernel.util.ShellUtils
import com.wbc.kernel.ui.components.BioCommandButton
import com.wbc.kernel.ui.components.BioPageHeader
import com.wbc.kernel.ui.components.BioSectionLabel
import com.wbc.kernel.ui.components.CellShapes
import com.wbc.kernel.ui.theme.WbcWorkbenchTokens
import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.launch

private val FlashBg: Color get() = WbcWorkbenchTokens.Background
private val FlashText: Color get() = WbcWorkbenchTokens.Text
private val FlashSecondary: Color get() = WbcWorkbenchTokens.Muted
private val FlashTertiary: Color get() = WbcWorkbenchTokens.Faint
private val FlashSurface: Color get() = WbcWorkbenchTokens.SurfaceAlt
private val FlashDivider: Color get() = WbcWorkbenchTokens.Divider
private val FlashIconTint: Color get() = WbcWorkbenchTokens.Accent
private val FlashIconBg: Color get() = WbcWorkbenchTokens.AccentSoft

/**
 * Driver flashing browser. Two-level navigation:
 *  1. Category list (root).
 *  2. Driver entry list within the selected category, optionally split into named sections.
 *
 * Selecting an entry calls [onLaunchTerminal] with a [TerminalLaunch] that drives the shared
 * [TerminalScreen]; this screen does not run the script itself.
 */
private sealed interface FlashView {
    data object Categories : FlashView
    data object Smart : FlashView
    data class Detail(val categoryId: String) : FlashView
}

@Composable
fun DriverFlashScreen(
    onClose: () -> Unit,
    onLaunchTerminal: (TerminalLaunch) -> Unit
) {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    var view by remember { mutableStateOf<FlashView>(FlashView.Categories) }
    var pendingExport by remember { mutableStateOf<DriverEntry?>(null) }
    var exportState by remember { mutableStateOf<ManualExportState>(ManualExportState.Idle) }
    val selectedCategory = (view as? FlashView.Detail)?.categoryId?.let { DriverCatalog.byId(it) }

    BackHandler(enabled = view !is FlashView.Categories) {
        view = FlashView.Categories
    }

    AnimatedContent(
        targetState = view,
        transitionSpec = {
            val forward = targetState !is FlashView.Categories
            if (forward) {
                (slideInHorizontally { it / 3 } + fadeIn()) togetherWith
                    (slideOutHorizontally { -it / 3 } + fadeOut())
            } else {
                (slideInHorizontally { -it / 3 } + fadeIn()) togetherWith
                    (slideOutHorizontally { it / 3 } + fadeOut())
            }
        },
        label = "driver-flash",
        contentKey = { it::class }
    ) { current ->
        when (current) {
            FlashView.Categories -> CategoryListScreen(
                onClose = onClose,
                onPick = { view = FlashView.Detail(it.id) },
                onSmart = { view = FlashView.Smart }
            )
            FlashView.Smart -> SmartFlashScreen(
                onBack = { view = FlashView.Categories },
                onLaunchTerminal = onLaunchTerminal,
                onOpenManualCatalog = { view = FlashView.Categories }
            )
            is FlashView.Detail -> {
                val cat = selectedCategory
                if (cat == null) {
                    CategoryListScreen(
                        onClose = onClose,
                        onPick = { view = FlashView.Detail(it.id) },
                        onSmart = { view = FlashView.Smart }
                    )
                } else {
                    CategoryDetailScreen(
                        category = cat,
                        onBack = { view = FlashView.Categories },
                        onPick = { entry ->
                            val export = entry.manualExport
                            if (export != null) {
                                pendingExport = entry
                                exportState = ManualExportState.Idle
                            } else {
                                entry.build?.invoke()?.let(onLaunchTerminal)
                            }
                        }
                    )
                }
            }
        }
    }

    pendingExport?.let { entry ->
        ManualExportSheet(
            entry = entry,
            state = exportState,
            onDismiss = { pendingExport = null },
            onExport = {
                val export = entry.manualExport ?: return@ManualExportSheet
                exportState = ManualExportState.Working
                scope.launch {
                    exportState = try {
                        val path = ShellUtils.exportDriverAssets(
                            context = context,
                            assetFolder = export.folder,
                            files = export.files,
                            targetName = export.targetName
                        )
                        ShellUtils.selectNativeDriver(context, entry.driverKind)
                        ManualExportState.Done(path)
                    } catch (cancelled: CancellationException) {
                        throw cancelled
                    } catch (e: Exception) {
                        ManualExportState.Failed(e.message ?: "驱动样本释放失败")
                    }
                }
            }
        )
    }
}

private sealed interface ManualExportState {
    data object Idle : ManualExportState
    data object Working : ManualExportState
    data class Done(val path: String) : ManualExportState
    data class Failed(val message: String) : ManualExportState
}

// ──────────────────────────────── Level 1: categories ────────────────────────────────

@Composable
private fun CategoryListScreen(
    onClose: () -> Unit,
    onPick: (DriverCategory) -> Unit,
    onSmart: () -> Unit
) {
    Column(
        modifier = Modifier
            .fillMaxSize()
            .statusBarsPadding()
            .navigationBarsPadding()
    ) {
        BioPageHeader(
            code = "LAB / 03",
            title = "培养株接种舱",
            subtitle = "扫描内核序列，匹配可接种的驱动培养株",
            onBack = onClose,
        )
        Column(
            modifier = Modifier
                .weight(1f)
                .verticalScroll(rememberScrollState())
                .padding(horizontal = 22.dp, vertical = 14.dp)
        ) {
            SmartHeroCard(onClick = onSmart)
            Spacer(Modifier.height(18.dp))
            BioSectionLabel(code = "MANUAL", title = "培养株谱系")
            Spacer(Modifier.height(10.dp))
            DriverCatalog.categories.chunked(2).forEach { rowCategories ->
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.spacedBy(10.dp),
                ) {
                    rowCategories.forEach { category ->
                        CategoryRow(
                            category = category,
                            onClick = { onPick(category) },
                            modifier = Modifier.weight(1f),
                        )
                    }
                    if (rowCategories.size == 1) Spacer(Modifier.weight(1f))
                }
                Spacer(Modifier.height(10.dp))
            }
            Spacer(Modifier.height(28.dp))
            Text(
                "驱动培养株待添加，接入后可在此直接接种。",
                fontSize = 11.sp,
                color = FlashSecondary,
                lineHeight = 16.sp
            )
        }
    }
}

@Composable
private fun SmartHeroCard(onClick: () -> Unit) {
    Column(
        modifier = Modifier
            .fillMaxWidth()
            .clip(CellShapes.panel(24.dp))
            .background(WbcWorkbenchTokens.Text)
            .clickable(onClick = onClick)
            .padding(20.dp)
    ) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Box(
                modifier = Modifier
                    .size(44.dp)
                    .clip(CellShapes.icon)
                    .background(FlashIconBg),
                contentAlignment = Alignment.Center
            ) {
                Canvas(modifier = Modifier.size(20.dp)) {
                    val w = size.width; val h = size.height
                    val stroke = 1.7.dp.toPx()
                    drawCircle(
                        color = FlashIconTint,
                        radius = w * 0.36f,
                        center = Offset(w / 2f, h / 2f),
                        style = Stroke(width = stroke)
                    )
                    drawSmartDriverGlyph(FlashIconTint)
                }
            }
            Spacer(Modifier.width(14.dp))
            Column(modifier = Modifier.weight(1f)) {
                Text("内核取样 · 智能接种", color = Color.White, fontSize = 17.sp, fontWeight = FontWeight.ExtraBold)
                Spacer(Modifier.height(3.dp))
                Text(
                    "解析内核序列并排列适配培养株",
                    color = Color(0xCCFFFFFF),
                    fontSize = 12.sp
                )
            }
            Box(
                modifier = Modifier
                    .clip(CellShapes.control(12.dp))
                    .background(Color.White)
                    .padding(horizontal = 14.dp, vertical = 8.dp)
            ) {
                Text("开始取样", color = WbcWorkbenchTokens.Text, fontSize = 12.sp, fontWeight = FontWeight.Bold)
            }
        }
        Spacer(Modifier.height(16.dp))
        Row {
            HeroChip(text = "4.x 内核谱系")
            Spacer(Modifier.width(8.dp))
            HeroChip(text = "5.x 内核谱系")
            Spacer(Modifier.width(8.dp))
            HeroChip(text = "6.x 内核谱系")
            Spacer(Modifier.width(8.dp))
            HeroChip(text = "ColorOS")
        }
    }
}

@Composable
private fun HeroChip(text: String) {
    Box(
        modifier = Modifier
            .clip(CellShapes.control(10.dp))
            .background(Color(0x22FFFFFF))
            .padding(horizontal = 10.dp, vertical = 5.dp)
    ) {
        Text(text, color = Color.White, fontSize = 10.sp, fontWeight = FontWeight.Medium)
    }
}

@Composable
private fun CategoryRow(
    category: DriverCategory,
    onClick: () -> Unit,
    modifier: Modifier = Modifier,
) {
    Column(
        modifier = modifier
            .height(122.dp)
            .clip(CellShapes.reversePanel(20.dp))
            .background(Color.White.copy(alpha = 0.76f))
            .border(1.dp, FlashIconTint.copy(alpha = 0.18f), CellShapes.reversePanel(20.dp))
            .clickable(onClick = onClick)
            .padding(13.dp),
    ) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            IconBubble(
                kind = category.groups.firstNotNullOfOrNull { it.entries.firstOrNull()?.driverKind }
                    ?: NativeDriverKind.Unknown,
                small = true,
            )
            Spacer(Modifier.weight(1f))
            Text("${category.totalEntries}", color = FlashIconTint, fontSize = 11.sp, fontWeight = FontWeight.ExtraBold)
        }
        Spacer(Modifier.weight(1f))
        Text(category.title, fontSize = 15.sp, fontWeight = FontWeight.ExtraBold, color = FlashText, maxLines = 1)
        Text(category.subtitle, fontSize = 10.sp, color = FlashSecondary, maxLines = 1)
    }
}

// ──────────────────────────────── Level 2: entries ────────────────────────────────

@Composable
private fun CategoryDetailScreen(
    category: DriverCategory,
    onBack: () -> Unit,
    onPick: (DriverEntry) -> Unit
) {
    Column(
        modifier = Modifier
            .fillMaxSize()
            .statusBarsPadding()
            .navigationBarsPadding()
    ) {
        BioPageHeader(
            code = "SERIES",
            title = category.title,
            subtitle = "${category.totalEntries} 个接种节点 · 手动株先释放载体文件",
            onBack = onBack,
        )
        Column(
            modifier = Modifier
                .weight(1f)
                .verticalScroll(rememberScrollState())
                .padding(horizontal = 22.dp, vertical = 12.dp)
        ) {
            category.groups.forEachIndexed { gi, group ->
                if (group.title != null) {
                    if (gi > 0) Spacer(Modifier.height(20.dp))
                    BioSectionLabel(code = "GROUP ${gi + 1}", title = group.title)
                    Spacer(Modifier.height(8.dp))
                }
                group.entries.chunked(2).forEach { rowEntries ->
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.spacedBy(10.dp),
                    ) {
                        rowEntries.forEach { entry ->
                            EntryRow(
                                category = category,
                                entry = entry,
                                onClick = { onPick(entry) },
                                modifier = Modifier.weight(1f),
                            )
                        }
                        if (rowEntries.size == 1) Spacer(Modifier.weight(1f))
                    }
                    Spacer(Modifier.height(10.dp))
                }
            }
            Spacer(Modifier.height(20.dp))
        }
    }
}

@Composable
private fun EntryRow(
    @Suppress("UNUSED_PARAMETER") category: DriverCategory,
    entry: DriverEntry,
    onClick: () -> Unit,
    modifier: Modifier = Modifier,
) {
    Column(
        modifier = modifier
            .height(104.dp)
            .clip(CellShapes.panel(18.dp))
            .background(Color.White.copy(alpha = 0.74f))
            .border(1.dp, FlashDivider, CellShapes.panel(18.dp))
            .clickable(onClick = onClick)
            .padding(12.dp),
    ) {
        IconBubble(kind = entry.driverKind, small = true)
        Spacer(Modifier.weight(1f))
        Text(entry.title, fontSize = 13.sp, fontWeight = FontWeight.ExtraBold, color = FlashText, maxLines = 1)
        Text(entry.subtitle, fontSize = 10.sp, color = FlashSecondary, maxLines = 1)
    }
}

@Composable
private fun ManualExportSheet(
    entry: DriverEntry,
    state: ManualExportState,
    onDismiss: () -> Unit,
    onExport: () -> Unit
) {
    val export = entry.manualExport ?: return
    Dialog(onDismissRequest = onDismiss) {
        Box(
            modifier = Modifier
                .fillMaxSize()
                .padding(horizontal = 12.dp, vertical = 12.dp),
            contentAlignment = Alignment.Center,
        ) {
            Column(
                modifier = Modifier
                    .widthIn(max = 440.dp)
                    .fillMaxWidth()
                    .shadow(22.dp, CellShapes.reversePanel(26.dp))
                    .clip(CellShapes.reversePanel(26.dp))
                    .background(Color.White)
                    .border(1.dp, Color(0x229C233B), CellShapes.reversePanel(26.dp))
                    .padding(20.dp)
            ) {
                BioSectionLabel(code = "EXPORT", title = "驱动培养株释放")
                Spacer(Modifier.height(16.dp))
                Row(verticalAlignment = Alignment.CenterVertically) {
                    IconBubble(kind = entry.driverKind)
                    Spacer(Modifier.width(14.dp))
                    Column(modifier = Modifier.weight(1f)) {
                        Text(entry.title, fontSize = 18.sp, fontWeight = FontWeight.ExtraBold, color = FlashText)
                        Spacer(Modifier.height(3.dp))
                        Text("该培养株已接入当前配方；释放后请自行植入", fontSize = 12.sp, color = FlashSecondary)
                    }
                }
                Spacer(Modifier.height(16.dp))
                Text(export.notice, fontSize = 13.sp, color = FlashText, lineHeight = 19.sp)
                Spacer(Modifier.height(12.dp))
                Text(
                    "样本释放区：/data/local/tmp/duobaan/manual_drivers/${export.targetName}",
                    fontSize = 12.sp,
                    color = FlashSecondary,
                    lineHeight = 17.sp
                )
                when (state) {
                    ManualExportState.Idle -> Unit
                    ManualExportState.Working -> {
                        Spacer(Modifier.height(12.dp))
                        Text("正在释放驱动载体…", fontSize = 12.sp, color = FlashSecondary)
                    }
                    is ManualExportState.Done -> {
                        Spacer(Modifier.height(12.dp))
                        Text(
                            "培养株已释放并接入当前配方：${entry.driverKind.displayName}\n${state.path}",
                            fontSize = 12.sp,
                            color = WbcWorkbenchTokens.Accent,
                            lineHeight = 17.sp
                        )
                    }
                    is ManualExportState.Failed -> {
                        Spacer(Modifier.height(12.dp))
                        Text(state.message, fontSize = 12.sp, color = WbcWorkbenchTokens.Accent, lineHeight = 17.sp)
                    }
                }
                Spacer(Modifier.height(18.dp))
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp), modifier = Modifier.fillMaxWidth()) {
                    BioCommandButton(
                        text = "收束",
                        onClick = onDismiss,
                        modifier = Modifier.weight(1f),
                    )
                    BioCommandButton(
                        text = if (state is ManualExportState.Done) "再次释放" else "释放载体",
                        onClick = { if (state !is ManualExportState.Working) onExport() },
                        modifier = Modifier.weight(1f),
                        primary = true,
                    )
                }
            }
        }
    }
}

@Composable
private fun IconBubble(kind: NativeDriverKind, small: Boolean = false) {
    val outer = if (small) 38.dp else 44.dp
    val inner = if (small) 18.dp else 22.dp
    Box(
        modifier = Modifier
            .size(outer)
            .clip(CellShapes.icon)
            .background(FlashIconBg),
        contentAlignment = Alignment.Center
    ) {
        DriverFamilyFigure(kind = kind, modifier = Modifier.size(inner))
    }
}

// ──────────────────────────────── Local figure glyphs ────────────────────────────────

private fun androidx.compose.ui.graphics.drawscope.DrawScope.drawSmartDriverGlyph(tint: Color) {
    val center = Offset(size.width / 2f, size.height / 2f)
    val radius = size.minDimension * 0.34f
    drawCircle(tint.copy(alpha = 0.13f), radius * 1.55f, center)
    drawCircle(tint, radius, center, style = Stroke(width = radius * 0.12f))
    drawCircle(WbcWorkbenchTokens.Accent, radius * 0.38f, center)
    drawCircle(WbcWorkbenchTokens.Accent, radius * 0.17f, center)
    drawLine(tint, Offset(center.x - radius * 1.45f, center.y), Offset(center.x - radius * 0.82f, center.y), radius * 0.10f)
    drawLine(tint, Offset(center.x + radius * 0.82f, center.y), Offset(center.x + radius * 1.45f, center.y), radius * 0.10f)
    drawLine(tint, Offset(center.x, center.y - radius * 1.45f), Offset(center.x, center.y - radius * 0.82f), radius * 0.10f)
    drawLine(tint, Offset(center.x, center.y + radius * 0.82f), Offset(center.x, center.y + radius * 1.45f), radius * 0.10f)
}

private fun androidx.compose.ui.graphics.drawscope.DrawScope.drawDriverFamilyGlyph(
    kind: NativeDriverKind,
    tint: Color,
) {
    val w = size.width
    val h = size.height
    val center = Offset(w / 2f, h / 2f)
    val membrane = Path().apply {
        moveTo(w * 0.50f, h * 0.08f)
        cubicTo(w * 0.68f, h * 0.02f, w * 0.77f, h * 0.16f, w * 0.86f, h * 0.22f)
        cubicTo(w * 0.96f, h * 0.32f, w * 0.88f, h * 0.45f, w * 0.92f, h * 0.56f)
        cubicTo(w * 0.86f, h * 0.77f, w * 0.68f, h * 0.91f, w * 0.53f, h * 0.86f)
        cubicTo(w * 0.34f, h * 0.96f, w * 0.20f, h * 0.82f, w * 0.14f, h * 0.68f)
        cubicTo(w * 0.03f, h * 0.54f, w * 0.15f, h * 0.40f, w * 0.11f, h * 0.28f)
        cubicTo(w * 0.23f, h * 0.12f, w * 0.36f, h * 0.16f, w * 0.50f, h * 0.08f)
        close()
    }
    drawPath(membrane, tint.copy(alpha = 0.10f))
    drawPath(membrane, tint, style = Stroke(width = 1.8.dp.toPx()))
    val deep = WbcWorkbenchTokens.Text
    val pulse = WbcWorkbenchTokens.Accent
    when (kind) {
        NativeDriverKind.Paradise -> {
            drawCircle(deep, w * 0.18f, Offset(w * 0.43f, h * 0.45f))
            drawCircle(pulse, w * 0.11f, Offset(w * 0.43f, h * 0.45f))
            drawCircle(deep, w * 0.13f, Offset(w * 0.64f, h * 0.34f))
            drawCircle(pulse, w * 0.08f, Offset(w * 0.64f, h * 0.34f))
            drawCircle(deep, w * 0.13f, Offset(w * 0.62f, h * 0.67f))
            drawCircle(pulse, w * 0.08f, Offset(w * 0.62f, h * 0.67f))
        }
        NativeDriverKind.Hook -> {
            drawLine(deep, Offset(w * 0.28f, h * 0.30f), Offset(w * 0.72f, h * 0.70f), w * 0.11f)
            drawLine(deep, Offset(w * 0.72f, h * 0.30f), Offset(w * 0.28f, h * 0.70f), w * 0.11f)
            drawCircle(pulse, w * 0.13f, center)
        }
        NativeDriverKind.RtHookNoBuffer -> {
            drawCircle(deep, w * 0.21f, center, style = Stroke(width = w * 0.08f))
            drawLine(pulse, Offset(w * 0.28f, h * 0.70f), Offset(w * 0.72f, h * 0.30f), w * 0.08f)
        }
        NativeDriverKind.TWT -> {
            drawCircle(deep, w * 0.18f, center)
            drawCircle(pulse, w * 0.09f, center)
            drawLine(pulse, Offset(w * 0.25f, h * 0.72f), Offset(w * 0.75f, h * 0.28f), w * 0.06f)
        }
        NativeDriverKind.Unknown -> drawCircle(deep, w * 0.14f, center)
    }
}

@Composable
private fun DriverFamilyFigure(kind: NativeDriverKind, modifier: Modifier = Modifier) {
    Canvas(modifier = modifier) {
        drawDriverFamilyGlyph(kind, FlashIconTint)
    }
}

@Preview(showBackground = true, showSystemUi = true)
@Composable
fun DriverFlashScreenPreview() {
    DriverFlashScreen(onClose = {}, onLaunchTerminal = {})
}

@Preview(showBackground = true, showSystemUi = true, name = "Smart Hero Card")
@Composable
fun SmartHeroCardPreview() {
    Column(
        modifier = Modifier
            .fillMaxSize()
            .background(FlashBg)
            .padding(22.dp)
    ) {
        SmartHeroCard(onClick = {})
    }
}
