package com.wbc.kernel.ui.screen

import com.wbc.kernel.ui.theme.WbcWorkbenchTokens

import androidx.activity.compose.BackHandler
import androidx.compose.animation.core.LinearEasing
import androidx.compose.animation.core.RepeatMode
import androidx.compose.animation.core.animateFloat
import androidx.compose.animation.core.infiniteRepeatable
import androidx.compose.animation.core.rememberInfiniteTransition
import androidx.compose.animation.core.tween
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
import androidx.compose.ui.draw.rotate
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.wbc.kernel.util.KernelDetector
import com.wbc.kernel.util.KernelInfo
import com.wbc.kernel.ui.components.BioCommandButton
import com.wbc.kernel.ui.components.BioPageHeader
import com.wbc.kernel.ui.components.BioSectionLabel
import com.wbc.kernel.ui.components.CellShapes
import kotlinx.coroutines.launch

private val FlashBg = Color(0xEDFCF8FA)
private val FlashText = WbcWorkbenchTokens.Text
private val FlashSecondary = WbcWorkbenchTokens.Muted
private val FlashTertiary = Color(0xFF9E8D98)
private val FlashSurface = WbcWorkbenchTokens.SurfaceAlt
private val FlashDivider = WbcWorkbenchTokens.Divider
private val AccentGreen = WbcWorkbenchTokens.Accent
private val AccentRed = WbcWorkbenchTokens.Accent

/**
 * State machine for the smart-flash flow. Each branch corresponds to one
 * visible UI region (header card content + main body).
 */
private sealed interface SmartFlashState {
    data object Detecting : SmartFlashState
    data class Detected(
        val info: KernelInfo,
        val candidates: List<DriverCandidate>
    ) : SmartFlashState
    data class Failed(val message: String) : SmartFlashState
}

/**
 * 智能识别 + 自动刷入。流程:
 *  1. 通过 [KernelDetector.detect] 探测内核三元组与厂商。
 *  2. 通过 [DriverMatcher.match] 给出按置信度排序的候选驱动。
 *  3. 头部卡片显示设备/内核/系列;首选驱动作为 "自动刷入" 主按钮。
 *  4. "切换驱动" 进入候选列表,"手动刷入" 跳到完整目录,"重新检测" 回到第 1 步。
 */
@Composable
fun SmartFlashScreen(
    onBack: () -> Unit,
    onLaunchTerminal: (TerminalLaunch) -> Unit,
    onOpenManualCatalog: () -> Unit
) {
    var state by remember { mutableStateOf<SmartFlashState>(SmartFlashState.Detecting) }
    var showAllCandidates by remember { mutableStateOf(false) }
    val scope = rememberCoroutineScope()

    fun launchDetect() {
        state = SmartFlashState.Detecting
        showAllCandidates = false
        scope.launch {
            state = try {
                val info = KernelDetector.detect()
                if (info.major == 0) {
                    SmartFlashState.Failed("内核序列采集失败，请确认 Root 通道已接通。")
                } else {
                    SmartFlashState.Detected(info, DriverMatcher.match(info))
                }
            } catch (e: Exception) {
                SmartFlashState.Failed(e.message ?: "内核活性扫描失败")
            }
        }
    }

    LaunchedEffect(Unit) { launchDetect() }
    BackHandler(onBack = onBack)

    Column(
        modifier = Modifier
            .fillMaxSize()
            .statusBarsPadding()
            .navigationBarsPadding()
    ) {
        BioPageHeader(
            code = "SCAN / 04",
            title = "内核活性扫描",
            subtitle = when (state) {
                SmartFlashState.Detecting -> "正在采集设备指纹与内核序列"
                is SmartFlashState.Detected -> "取样完成，培养株已按适配度排列"
                is SmartFlashState.Failed -> "取样链路中断"
            },
            onBack = onBack,
            trailing = { BioCommandButton("重新取样", ::launchDetect) },
        )
        Column(
            modifier = Modifier
                .weight(1f)
                .verticalScroll(rememberScrollState())
                .padding(horizontal = 22.dp, vertical = 14.dp)
        ) {
            when (val s = state) {
                SmartFlashState.Detecting -> DetectingCard()
                is SmartFlashState.Failed -> FailedCard(
                    message = s.message,
                    onRetry = ::launchDetect,
                    onManual = onOpenManualCatalog
                )
                is SmartFlashState.Detected -> DetectedSection(
                    info = s.info,
                    candidates = s.candidates,
                    showAll = showAllCandidates,
                    onToggleAll = { showAllCandidates = !showAllCandidates },
                    onPick = { onLaunchTerminal(it.toLaunch()) },
                    onManual = onOpenManualCatalog,
                    onRedetect = ::launchDetect
                )
            }
            Spacer(Modifier.height(28.dp))
        }
    }
}

@Composable
private fun DetectingCard() {
    DiagnosticPanel(reverse = true) {
        BioSectionLabel(code = "01", title = "采集内核样本")
        Spacer(Modifier.height(16.dp))
        Row(verticalAlignment = Alignment.CenterVertically) {
            SpinnerDot()
            Spacer(Modifier.width(14.dp))
            Column(modifier = Modifier.weight(1f)) {
                Text("正在解析内核序列", fontSize = 17.sp, fontWeight = FontWeight.ExtraBold, color = FlashText)
                Spacer(Modifier.height(3.dp))
                Text(
                    "采集设备厂商与 uname -r，正在建立样本…",
                    fontSize = 12.sp,
                    color = FlashSecondary,
                    lineHeight = 17.sp
                )
            }
        }
    }
}

@Composable
private fun FailedCard(message: String, onRetry: () -> Unit, onManual: () -> Unit) {
    DiagnosticPanel(reverse = true) {
        BioSectionLabel(code = "ERR", title = "取样链路异常")
        Spacer(Modifier.height(16.dp))
        Row(verticalAlignment = Alignment.Top) {
            BadgeDot(color = AccentRed)
            Spacer(Modifier.width(14.dp))
            Column(modifier = Modifier.weight(1f)) {
                Text("内核样本无法解析", fontSize = 17.sp, fontWeight = FontWeight.ExtraBold, color = FlashText)
                Spacer(Modifier.height(4.dp))
                Text(message, fontSize = 12.sp, color = FlashSecondary, lineHeight = 17.sp)
            }
        }
        Spacer(Modifier.height(18.dp))
        BioCommandButton(text = "重新采样", onClick = onRetry, modifier = Modifier.fillMaxWidth(), primary = true)
        Spacer(Modifier.height(10.dp))
        BioCommandButton(text = "查看培养株谱系", onClick = onManual, modifier = Modifier.fillMaxWidth())
    }
}

@Composable
private fun DetectedSection(
    info: KernelInfo,
    candidates: List<DriverCandidate>,
    showAll: Boolean,
    onToggleAll: () -> Unit,
    onPick: (DriverCandidate) -> Unit,
    onManual: () -> Unit,
    onRedetect: () -> Unit
) {
    val first = candidates.firstOrNull()
    BioSectionLabel(code = "01", title = "内核样本指纹")
    Spacer(Modifier.height(10.dp))
    DiagnosticPanel(reverse = true) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            BadgeDot(color = if (first != null) AccentGreen else FlashTertiary)
            Spacer(Modifier.width(14.dp))
            Column(modifier = Modifier.weight(1f)) {
                Text(info.deviceLabel, fontSize = 17.sp, fontWeight = FontWeight.ExtraBold, color = FlashText)
                Spacer(Modifier.height(3.dp))
                Text(
                    "${info.seriesLabel} · 核心谱系 ${info.versionLabel} · Android ${info.androidRelease}",
                    fontSize = 12.sp,
                    color = FlashSecondary
                )
            }
        }
        Spacer(Modifier.height(14.dp))
        InfoStrip(info = info, matchCount = candidates.size)

        if (first != null) {
            Spacer(Modifier.height(18.dp))
            BioSectionLabel(code = "02", title = "优先接种株")
            Spacer(Modifier.height(6.dp))
            CandidatePrimaryRow(candidate = first)
            Spacer(Modifier.height(14.dp))
            BioCommandButton(
                text = "直接接种 · ${first.pack}",
                onClick = { onPick(first) },
                modifier = Modifier.fillMaxWidth(),
                primary = true,
            )
            Spacer(Modifier.height(10.dp))
            Row(modifier = Modifier.fillMaxWidth()) {
                BioCommandButton(
                    text = if (showAll) "收束备选株" else "更换培养株",
                    onClick = onToggleAll,
                    modifier = Modifier.weight(1f)
                )
                Spacer(Modifier.width(10.dp))
                BioCommandButton(
                    text = "培养株谱系",
                    onClick = onManual,
                    modifier = Modifier.weight(1f)
                )
            }
        } else {
            Spacer(Modifier.height(16.dp))
            Text(
                "当前内核样本没有匹配培养株，可重新取样或进入谱系手动选择。",
                fontSize = 12.sp,
                color = FlashSecondary,
                lineHeight = 17.sp
            )
            Spacer(Modifier.height(14.dp))
            BioCommandButton(text = "查看培养株谱系", onClick = onManual, modifier = Modifier.fillMaxWidth(), primary = true)
            Spacer(Modifier.height(10.dp))
            BioCommandButton(text = "重新采样", onClick = onRedetect, modifier = Modifier.fillMaxWidth())
        }
    }

    if (first != null && showAll) {
        Spacer(Modifier.height(18.dp))
        BioSectionLabel(code = "03", title = "备用接种株")
        Spacer(Modifier.height(10.dp))
        AltCandidatesList(candidates = candidates.drop(1).take(8), onPick = onPick)
    }
}

@Composable
private fun InfoStrip(info: KernelInfo, matchCount: Int) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .clip(CellShapes.control(10.dp))
            .background(FlashSurface)
            .padding(horizontal = 14.dp, vertical = 12.dp)
    ) {
        InfoCol(label = "谱系", value = "${info.major}", modifier = Modifier.weight(1f))
        InfoCol(label = "核心谱系", value = info.versionLabel, modifier = Modifier.weight(1.4f))
        InfoCol(
            label = "厂商培养支",
            value = when {
                info.isPixel -> "Pixel"
                info.isOppoFamily -> "ColorOS"
                info.brand.isNotBlank() -> info.brand
                else -> "宽域"
            },
            modifier = Modifier.weight(1.2f)
        )
        InfoCol(label = "适配株", value = "$matchCount", modifier = Modifier.weight(0.8f))
    }
}

@Composable
private fun InfoCol(label: String, value: String, modifier: Modifier = Modifier) {
    Column(modifier = modifier) {
        Text(label, fontSize = 10.sp, color = FlashSecondary, fontWeight = FontWeight.Medium)
        Spacer(Modifier.height(3.dp))
        Text(value, fontSize = 13.sp, color = FlashText, fontWeight = FontWeight.SemiBold)
    }
}

@Composable
private fun CandidatePrimaryRow(candidate: DriverCandidate) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .clip(CellShapes.control(10.dp))
            .border(0.6.dp, FlashDivider, CellShapes.control(10.dp))
            .padding(horizontal = 14.dp, vertical = 12.dp),
        verticalAlignment = Alignment.CenterVertically
    ) {
        Column(modifier = Modifier.weight(1f)) {
            Text(candidate.title, fontSize = 14.sp, fontWeight = FontWeight.SemiBold, color = FlashText)
            Spacer(Modifier.height(2.dp))
            Text(candidate.reason, fontSize = 11.sp, color = FlashSecondary)
        }
        ConfidenceTag(candidate = candidate)
    }
}

@Composable
private fun ConfidenceTag(candidate: DriverCandidate) {
    val bg = when {
        candidate.confidence >= 90 -> Color(0xFFE8F4EC)
        candidate.confidence >= 70 -> Color(0xFFEFEFEF)
        else -> Color(0xFFF6F6F6)
    }
    val fg = when {
        candidate.confidence >= 90 -> AccentGreen
        candidate.confidence >= 70 -> FlashText
        else -> FlashSecondary
    }
    Box(
        modifier = Modifier
            .clip(CellShapes.control(8.dp))
            .background(bg)
            .padding(horizontal = 10.dp, vertical = 5.dp)
    ) {
        Text(candidate.confidenceLabel, fontSize = 10.sp, color = fg, fontWeight = FontWeight.SemiBold)
    }
}

@Composable
private fun AltCandidatesList(candidates: List<DriverCandidate>, onPick: (DriverCandidate) -> Unit) {
    Column(verticalArrangement = Arrangement.spacedBy(10.dp)) {
        candidates.chunked(2).forEach { rowCandidates ->
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.spacedBy(10.dp),
            ) {
                rowCandidates.forEach { candidate ->
                    Column(
                        modifier = Modifier
                            .weight(1f)
                            .height(100.dp)
                            .clip(CellShapes.panel(18.dp))
                            .background(Color.White.copy(alpha = 0.76f))
                            .border(1.dp, FlashDivider, CellShapes.panel(18.dp))
                            .clickable { onPick(candidate) }
                            .padding(12.dp),
                    ) {
                        ConfidenceTag(candidate)
                        Spacer(Modifier.weight(1f))
                        Text(candidate.title, fontSize = 12.sp, fontWeight = FontWeight.ExtraBold, color = FlashText, maxLines = 1)
                        Text(candidate.matchedVersion, fontSize = 10.sp, color = FlashSecondary, maxLines = 1)
                    }
                }
                if (rowCandidates.size == 1) Spacer(Modifier.weight(1f))
            }
        }
    }
}

@Composable
private fun DiagnosticPanel(
    reverse: Boolean = false,
    content: @Composable ColumnScope.() -> Unit,
) {
    val shape = if (reverse) CellShapes.reversePanel(24.dp) else CellShapes.panel(24.dp)
    Column(
        modifier = Modifier
            .fillMaxWidth()
            .clip(shape)
            .background(Color.White)
            .border(0.6.dp, FlashDivider, shape)
            .padding(20.dp),
        content = content
    )
}

@Composable
private fun BadgeDot(color: Color) {
    Box(
        modifier = Modifier
            .size(46.dp)
            .clip(CircleShape)
            .background(FlashSurface),
        contentAlignment = Alignment.Center
    ) {
        Box(
            modifier = Modifier
                .size(14.dp)
                .clip(CircleShape)
                .background(color)
        )
    }
}

@Composable
private fun SpinnerDot() {
    val transition = rememberInfiniteTransition(label = "smart-spin")
    val angle by transition.animateFloat(
        initialValue = 0f,
        targetValue = 360f,
        animationSpec = infiniteRepeatable(
            animation = tween(durationMillis = 900, easing = LinearEasing),
            repeatMode = RepeatMode.Restart
        ),
        label = "smart-spin-angle"
    )
    Box(
        modifier = Modifier
            .size(46.dp)
            .clip(CircleShape)
            .background(FlashSurface),
        contentAlignment = Alignment.Center
    ) {
        Canvas(modifier = Modifier
            .size(20.dp)
            .rotate(angle)
        ) {
            val w = size.width
            val h = size.height
            val center = Offset(w / 2f, h / 2f)
            val membrane = Path().apply {
                moveTo(w * 0.50f, h * 0.08f)
                cubicTo(w * 0.72f, h * 0.04f, w * 0.84f, h * 0.20f, w * 0.90f, h * 0.38f)
                cubicTo(w * 0.97f, h * 0.58f, w * 0.80f, h * 0.82f, w * 0.60f, h * 0.88f)
                cubicTo(w * 0.38f, h * 0.97f, w * 0.17f, h * 0.82f, w * 0.11f, h * 0.62f)
                cubicTo(w * 0.02f, h * 0.42f, w * 0.18f, h * 0.18f, w * 0.50f, h * 0.08f)
                close()
            }
            drawPath(membrane, WbcWorkbenchTokens.Accent.copy(alpha = 0.13f))
            drawPath(membrane, WbcWorkbenchTokens.Accent, style = Stroke(width = 1.5.dp.toPx()))
            drawCircle(WbcWorkbenchTokens.Text, w * 0.15f, center)
            drawCircle(WbcWorkbenchTokens.Accent, w * 0.07f, center)
            drawCircle(WbcWorkbenchTokens.AccentHover, w * 0.055f, Offset(w * 0.24f, h * 0.30f))
            drawCircle(WbcWorkbenchTokens.Accent, w * 0.055f, Offset(w * 0.76f, h * 0.27f))
            drawCircle(WbcWorkbenchTokens.AccentHover, w * 0.055f, Offset(w * 0.72f, h * 0.76f))
        }
    }
}
