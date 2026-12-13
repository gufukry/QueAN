package com.wbc.kernel.ui.screen

import android.widget.Toast
import androidx.compose.animation.AnimatedContent
import androidx.compose.animation.core.FastOutSlowInEasing
import androidx.compose.animation.core.RepeatMode
import androidx.compose.animation.core.animateFloat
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
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.compose.ui.window.Dialog
import androidx.compose.ui.window.DialogProperties
import com.wbc.kernel.config.DriverCapabilities
import com.wbc.kernel.config.NativeBackgroundMode
import com.wbc.kernel.config.NativeDriverKind
import com.wbc.kernel.config.NativeDriverProbe
import com.wbc.kernel.config.NativeModelMode
import com.wbc.kernel.config.NativeRecordingMode
import com.wbc.kernel.config.NativeRenderEngine
import com.wbc.kernel.config.NativeRuntimeConfig
import com.wbc.kernel.config.NativeTwtGyroMethod
import com.wbc.kernel.ui.theme.WbcWorkbenchTokens
import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.launch
import kotlin.math.cos
import kotlin.math.sin

private val FormulaInk: Color get() = WbcWorkbenchTokens.Text
private val FormulaMuted: Color get() = WbcWorkbenchTokens.Muted
private val FormulaPaper: Color get() = WbcWorkbenchTokens.Surface
private val FormulaLine: Color get() = WbcWorkbenchTokens.Divider
private val FormulaRed: Color get() = WbcWorkbenchTokens.Accent
private val FormulaPurple: Color get() = WbcWorkbenchTokens.AccentHover
private val FormulaBlue: Color get() = WbcWorkbenchTokens.Membrane

private enum class FormulaStage(val number: String, val title: String) {
    Driver("01", "培养株接入"),
    Behavior("02", "活性行为"),
    Output("03", "输出链路"),
}

private data class FormulaOption<T>(val label: String, val value: T)

@Composable
internal fun WbcRuntimeConfigSheet(
    config: NativeRuntimeConfig,
    onDismiss: () -> Unit,
    onSave: suspend (NativeRuntimeConfig) -> String,
) {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    var draft by remember(config) { mutableStateOf(config) }
    var detectedKind by remember(config.driverKind) { mutableStateOf(config.driverKind) }
    var stage by remember { mutableStateOf(FormulaStage.Driver) }
    var saving by remember { mutableStateOf(false) }
    var saveError by remember { mutableStateOf<String?>(null) }

    LaunchedEffect(config.driverKind) {
        detectedKind = if (config.driverKind != NativeDriverKind.Unknown) {
            config.driverKind
        } else {
            NativeDriverProbe.detectCurrent()
        }
    }

    val selectedDriver = draft.driverKind.takeIf { it != NativeDriverKind.Unknown } ?: detectedKind
    val capabilities = remember(selectedDriver) { DriverCapabilities.of(selectedDriver) }

    Dialog(
        onDismissRequest = { if (!saving) onDismiss() },
        properties = DialogProperties(
            usePlatformDefaultWidth = false,
            decorFitsSystemWindows = false,
        ),
    ) {
        Box(
            modifier = Modifier
                .fillMaxSize()
                .background(FormulaPaper),
        ) {
            FormulaMembrane(modifier = Modifier.fillMaxSize())
            Column(
                modifier = Modifier
                    .fillMaxSize()
                    .statusBarsPadding()
                    .navigationBarsPadding(),
            ) {
                FormulaHeader(
                    selectedDriver = selectedDriver,
                    saving = saving,
                    onClose = onDismiss,
                )
                FormulaStageRail(selected = stage, onSelect = { stage = it })
                HorizontalDivider(color = FormulaLine, thickness = 1.dp)

                AnimatedContent(
                    targetState = stage,
                    modifier = Modifier.weight(1f),
                    transitionSpec = {
                        val forward = targetState.ordinal >= initialState.ordinal
                        (slideInHorizontally(tween(280, easing = FastOutSlowInEasing)) {
                            if (forward) it / 5 else -it / 5
                        } + fadeIn(tween(220))) togetherWith
                            (slideOutHorizontally(tween(220)) {
                                if (forward) -it / 8 else it / 8
                            } + fadeOut(tween(160)))
                    },
                    label = "runtime-formula-stage",
                ) { currentStage ->
                    when (currentStage) {
                        FormulaStage.Driver -> DriverFormulaPage(
                            draft = draft,
                            selected = selectedDriver,
                            capabilities = capabilities,
                            onSelect = {
                                draft = draft.copy(driverKind = it).withAutomaticInputChannels()
                                detectedKind = it
                                saveError = null
                            },
                            onChange = { draft = it },
                        )

                        FormulaStage.Behavior -> BehaviorFormulaPage(
                            draft = draft,
                            onChange = { draft = it },
                        )

                        FormulaStage.Output -> OutputFormulaPage(
                            draft = draft,
                            selectedDriver = selectedDriver,
                            onChange = { draft = it },
                        )
                    }
                }

                saveError?.let { message ->
                    Text(
                        text = message,
                        modifier = Modifier.padding(horizontal = 22.dp, vertical = 6.dp),
                        color = FormulaRed,
                        fontSize = 12.sp,
                        fontWeight = FontWeight.SemiBold,
                    )
                }

                FormulaCommitBar(
                    stage = stage,
                    saving = saving,
                    onPrevious = {
                        stage = FormulaStage.entries[(stage.ordinal - 1).coerceAtLeast(0)]
                    },
                    onNext = {
                        stage = FormulaStage.entries[(stage.ordinal + 1).coerceAtMost(FormulaStage.entries.lastIndex)]
                    },
                    onSave = {
                        if (selectedDriver == NativeDriverKind.Unknown) {
                            saveError = "请先接入驱动培养株"
                            stage = FormulaStage.Driver
                            return@FormulaCommitBar
                        }
                        saving = true
                        saveError = null
                        scope.launch {
                            runCatching {
                                onSave(
                                    draft.copy(driverKind = selectedDriver)
                                        .withAutomaticInputChannels(),
                                )
                            }.onSuccess { path ->
                                Toast.makeText(context, "细胞运行配方已接入：$path", Toast.LENGTH_SHORT).show()
                            }.onFailure { error ->
                                if (error is CancellationException) throw error
                                saveError = error.message ?: "细胞配方接入失败"
                                saving = false
                            }
                        }
                    },
                )
            }
        }
    }
}

@Composable
private fun FormulaHeader(
    selectedDriver: NativeDriverKind,
    saving: Boolean,
    onClose: () -> Unit,
) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .padding(horizontal = 20.dp, vertical = 15.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        FormulaMark(Modifier.size(42.dp))
        Spacer(Modifier.width(13.dp))
        Column(modifier = Modifier.weight(1f)) {
            Text(
                text = "细胞配方编排",
                color = FormulaInk,
                fontSize = 20.sp,
                fontWeight = FontWeight.Black,
            )
            Text(
                text = if (selectedDriver == NativeDriverKind.Unknown) "等待培养株接入" else "${selectedDriver.displayName} 培养株已接种",
                color = FormulaMuted,
                fontSize = 12.sp,
            )
        }
        Box(
            modifier = Modifier
                .size(42.dp)
                .clip(CircleShape)
                .clickable(enabled = !saving, onClick = onClose),
            contentAlignment = Alignment.Center,
        ) {
            Canvas(Modifier.size(18.dp).alpha(if (saving) 0.35f else 1f)) {
                drawLine(FormulaInk, Offset(2f, 2f), Offset(size.width - 2f, size.height - 2f), 2.dp.toPx())
                drawLine(FormulaInk, Offset(size.width - 2f, 2f), Offset(2f, size.height - 2f), 2.dp.toPx())
            }
        }
    }
}

@Composable
private fun FormulaStageRail(selected: FormulaStage, onSelect: (FormulaStage) -> Unit) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .padding(horizontal = 16.dp),
    ) {
        FormulaStage.entries.forEach { stage ->
            val active = selected == stage
            Column(
                modifier = Modifier
                    .weight(1f)
                    .clickable { onSelect(stage) }
                    .padding(horizontal = 6.dp, vertical = 10.dp),
            ) {
                Text(
                    text = stage.number,
                    color = if (active) FormulaRed else FormulaMuted.copy(alpha = 0.5f),
                    fontSize = 10.sp,
                    fontWeight = FontWeight.Bold,
                )
                Spacer(Modifier.height(4.dp))
                Text(
                    text = stage.title,
                    color = if (active) FormulaInk else FormulaMuted,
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
                        .background(if (active) FormulaRed else FormulaLine),
                )
            }
        }
    }
}

@Composable
private fun DriverFormulaPage(
    draft: NativeRuntimeConfig,
    selected: NativeDriverKind,
    capabilities: DriverCapabilities,
    onSelect: (NativeDriverKind) -> Unit,
    onChange: (NativeRuntimeConfig) -> Unit,
) {
    val options = listOf(
        FormulaOption("待添加", NativeDriverKind.Paradise),
        FormulaOption("待添加", NativeDriverKind.Hook),
        FormulaOption("待添加", NativeDriverKind.RtHookNoBuffer),
        FormulaOption("待添加", NativeDriverKind.TWT),
    )
    LazyColumn(
        modifier = Modifier.fillMaxSize(),
        contentPadding = PaddingValues(vertical = 18.dp),
    ) {
        item {
            FormulaSectionLead("接入驱动培养株", "培养株决定细胞核心与输入链路的连接方式")
            LazyRow(
                contentPadding = PaddingValues(horizontal = 20.dp),
                horizontalArrangement = Arrangement.spacedBy(13.dp),
            ) {
                items(options) { option ->
                    DriverNode(
                        label = option.label,
                        selected = option.value == selected,
                        onClick = { onSelect(option.value) },
                    )
                }
            }
        }
        item {
            Spacer(Modifier.height(26.dp))
            FormulaTrace(
                eyebrow = "AUTO ROUTE",
                title = if (selected == NativeDriverKind.Unknown) "尚未接种培养株" else "${selected.displayName} 自动路由",
                lines = listOf(
                    "陀螺培养链路  ${formulaGyroRoute(selected)}",
                    "触摸注入轨道  ${formulaTouchRoute(selected)}",
                    capabilities.recommendation,
                ),
            )
        }
        if (selected == NativeDriverKind.TWT) {
            item {
                FormulaChoiceBand(
                    index = "G",
                    title = "陀螺仪方式",
                    options = NativeTwtGyroMethod.values().map {
                        FormulaOption(it.label, it)
                    },
                    selected = draft.twtGyroMethod,
                    onSelect = { onChange(draft.copy(twtGyroMethod = it)) },
                )
            }
        }
    }
}

@Composable
private fun BehaviorFormulaPage(
    draft: NativeRuntimeConfig,
    onChange: (NativeRuntimeConfig) -> Unit,
) {
    LazyColumn(
        modifier = Modifier.fillMaxSize(),
        contentPadding = PaddingValues(vertical = 18.dp),
    ) {
        item { FormulaSectionLead("调节细胞活性", "这些参数将融合为一份 WBC 运行配方") }
        item {
            FormulaChoiceBand(
                index = "A",
                title = "后台活性",
                options = listOf(
                    FormulaOption("持续驻留", NativeBackgroundMode.Background),
                    FormulaOption("前台活跃", NativeBackgroundMode.NoBackground),
                ),
                selected = draft.backgroundMode,
                onSelect = { onChange(draft.copy(backgroundMode = it)) },
            )
        }
        item {
            FormulaChoiceBand(
                index = "B",
                title = "画布屏障",
                options = listOf(
                    FormulaOption("开放采集", NativeRecordingMode.Recordable),
                    FormulaOption("隐匿画布", NativeRecordingMode.Protected),
                ),
                selected = draft.recordingMode,
                onSelect = { onChange(draft.copy(recordingMode = it)) },
            )
        }
        item {
            FormulaChoiceBand(
                index = "C",
                title = "模型活性",
                options = listOf(
                    FormulaOption("接种模型", NativeModelMode.Enabled),
                    FormulaOption("模型休眠", NativeModelMode.Disabled),
                ),
                selected = draft.modelMode,
                onSelect = { onChange(draft.copy(modelMode = it)) },
            )
        }
    }
}

@Composable
private fun OutputFormulaPage(
    draft: NativeRuntimeConfig,
    selectedDriver: NativeDriverKind,
    onChange: (NativeRuntimeConfig) -> Unit,
) {
    LazyColumn(
        modifier = Modifier.fillMaxSize(),
        contentPadding = PaddingValues(vertical = 18.dp),
    ) {
        item { FormulaSectionLead("编排输出链路", "渲染参数会在细胞核心唤醒前写入") }
        item {
            FormulaChoiceBand(
                index = "R",
                title = "渲染培养基",
                options = listOf(
                    FormulaOption("OpenGL", NativeRenderEngine.OpenGL),
                    FormulaOption("Vulkan", NativeRenderEngine.Vulkan),
                    FormulaOption("CPU", NativeRenderEngine.CPU),
                ),
                selected = draft.renderEngine,
                enabled = { it != NativeRenderEngine.CPU },
                onSelect = { onChange(draft.copy(renderEngine = it)) },
            )
        }
        item {
            FormulaTrace(
                eyebrow = "OUTPUT CONTRACT",
                title = "WBC 配方融合结果",
                lines = listOf(
                    "视觉培养层  ${draft.renderEngine.name}",
                    "画布采集  ${if (draft.recordingMode == NativeRecordingMode.Protected) "隐藏" else "允许"}",
                    "配方载体  wbc_config.json",
                ),
            )
        }
    }
}

@Composable
private fun FormulaSectionLead(title: String, subtitle: String) {
    Column(Modifier.padding(horizontal = 20.dp, vertical = 8.dp)) {
        Text(title, color = FormulaInk, fontSize = 24.sp, fontWeight = FontWeight.Black)
        Spacer(Modifier.height(5.dp))
        Text(subtitle, color = FormulaMuted, fontSize = 12.sp)
    }
    Spacer(Modifier.height(16.dp))
}

@Composable
private fun DriverNode(label: String, selected: Boolean, onClick: () -> Unit) {
    Column(
        modifier = Modifier
            .width(78.dp)
            .clickable(onClick = onClick)
            .padding(vertical = 4.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
    ) {
        Box(contentAlignment = Alignment.Center) {
            Canvas(Modifier.size(58.dp)) {
                drawCircle(
                    color = if (selected) FormulaRed.copy(alpha = 0.10f) else FormulaLine.copy(alpha = 0.55f),
                    radius = size.minDimension / 2f,
                )
                drawCircle(
                    color = if (selected) FormulaRed else FormulaMuted.copy(alpha = 0.35f),
                    radius = size.minDimension * 0.36f,
                    style = Stroke(width = if (selected) 3.dp.toPx() else 1.dp.toPx()),
                )
                drawCircle(
                    color = if (selected) FormulaPurple else FormulaMuted.copy(alpha = 0.42f),
                    radius = size.minDimension * 0.11f,
                    center = Offset(size.width * 0.42f, size.height * 0.47f),
                )
                drawCircle(
                    color = if (selected) FormulaRed else FormulaMuted.copy(alpha = 0.30f),
                    radius = size.minDimension * 0.07f,
                    center = Offset(size.width * 0.60f, size.height * 0.58f),
                )
            }
            if (selected) {
                Box(
                    Modifier
                        .size(8.dp)
                        .clip(CircleShape)
                        .background(FormulaRed),
                )
            }
        }
        Spacer(Modifier.height(8.dp))
        Text(
            text = label,
            color = if (selected) FormulaInk else FormulaMuted,
            fontSize = 12.sp,
            fontWeight = if (selected) FontWeight.ExtraBold else FontWeight.Medium,
            maxLines = 1,
        )
    }
}

@Composable
private fun <T> FormulaChoiceBand(
    index: String,
    title: String,
    options: List<FormulaOption<T>>,
    selected: T,
    enabled: (T) -> Boolean = { true },
    onSelect: (T) -> Unit,
) {
    Column(
        modifier = Modifier
            .fillMaxWidth()
            .padding(top = 10.dp),
    ) {
        Row(
            modifier = Modifier.padding(horizontal = 20.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Text(index, color = FormulaRed, fontSize = 11.sp, fontWeight = FontWeight.Black)
            Spacer(Modifier.width(12.dp))
            Text(title, color = FormulaInk, fontSize = 16.sp, fontWeight = FontWeight.ExtraBold)
        }
        LazyRow(
            modifier = Modifier.padding(top = 10.dp),
            contentPadding = PaddingValues(horizontal = 20.dp),
            horizontalArrangement = Arrangement.spacedBy(22.dp),
        ) {
            items(options) { option ->
                val active = option.value == selected
                val available = enabled(option.value)
                Column(
                    modifier = Modifier
                        .width(104.dp)
                        .alpha(if (available) 1f else 0.32f)
                        .clickable(enabled = available) { onSelect(option.value) }
                        .padding(vertical = 8.dp),
                ) {
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        Box(
                            modifier = Modifier
                                .size(16.dp)
                                .clip(CircleShape)
                                .background(if (active) FormulaRed else FormulaLine),
                            contentAlignment = Alignment.Center,
                        ) {
                            if (active) Box(Modifier.size(6.dp).clip(CircleShape).background(Color.White))
                        }
                        Spacer(Modifier.width(8.dp))
                        Text(
                            option.label,
                            color = if (active) FormulaInk else FormulaMuted,
                            fontSize = 13.sp,
                            fontWeight = if (active) FontWeight.Bold else FontWeight.Medium,
                            maxLines = 1,
                            overflow = TextOverflow.Ellipsis,
                        )
                    }
                    Spacer(Modifier.height(9.dp))
                    Box(
                        Modifier
                            .fillMaxWidth()
                            .height(if (active) 3.dp else 1.dp)
                            .background(if (active) FormulaRed else FormulaLine),
                    )
                }
            }
        }
        Spacer(Modifier.height(12.dp))
        HorizontalDivider(color = FormulaLine, thickness = 1.dp)
    }
}

@Composable
private fun FormulaTrace(eyebrow: String, title: String, lines: List<String>) {
    Column(
        modifier = Modifier
            .fillMaxWidth()
            .background(FormulaInk)
            .padding(horizontal = 22.dp, vertical = 20.dp),
    ) {
        Text(eyebrow, color = FormulaBlue, fontSize = 10.sp, fontWeight = FontWeight.Bold)
        Spacer(Modifier.height(7.dp))
        Text(title, color = Color.White, fontSize = 17.sp, fontWeight = FontWeight.ExtraBold)
        Spacer(Modifier.height(14.dp))
        lines.forEachIndexed { index, line ->
            Row(verticalAlignment = Alignment.Top) {
                Text("${index + 1}", color = FormulaRed, fontSize = 11.sp, fontWeight = FontWeight.Black)
                Spacer(Modifier.width(12.dp))
                Text(line, color = Color.White.copy(alpha = 0.76f), fontSize = 12.sp)
            }
            if (index != lines.lastIndex) Spacer(Modifier.height(8.dp))
        }
    }
}

@Composable
private fun FormulaCommitBar(
    stage: FormulaStage,
    saving: Boolean,
    onPrevious: () -> Unit,
    onNext: () -> Unit,
    onSave: () -> Unit,
) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .background(Color.White.copy(alpha = 0.94f))
            .padding(horizontal = 18.dp, vertical = 13.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        if (stage != FormulaStage.Driver) {
            Text(
                text = "返回上一阶段",
                modifier = Modifier.clickable(enabled = !saving, onClick = onPrevious).padding(10.dp),
                color = FormulaMuted,
                fontSize = 13.sp,
                fontWeight = FontWeight.SemiBold,
            )
        }
        Spacer(Modifier.weight(1f))
        if (stage != FormulaStage.Output) {
            Text(
                text = "进入下一阶段",
                modifier = Modifier.clickable(enabled = !saving, onClick = onNext).padding(10.dp),
                color = FormulaInk,
                fontSize = 13.sp,
                fontWeight = FontWeight.Bold,
            )
        } else {
            Row(
                modifier = Modifier
                    .background(if (saving) FormulaMuted else FormulaRed)
                    .clickable(enabled = !saving, onClick = onSave)
                    .padding(horizontal = 20.dp, vertical = 12.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Canvas(Modifier.size(16.dp)) {
                    val path = Path().apply {
                        moveTo(size.width * 0.16f, size.height * 0.52f)
                        lineTo(size.width * 0.41f, size.height * 0.76f)
                        lineTo(size.width * 0.85f, size.height * 0.22f)
                    }
                    drawPath(path, Color.White, style = Stroke(width = 2.dp.toPx()))
                }
                Spacer(Modifier.width(9.dp))
                Text(
                    text = if (saving) "正在融合配方" else "接入细胞配方",
                    color = Color.White,
                    fontSize = 13.sp,
                    fontWeight = FontWeight.Bold,
                )
            }
        }
    }
}

@Composable
private fun FormulaMark(modifier: Modifier = Modifier) {
    Canvas(modifier) {
        val center = Offset(size.width / 2f, size.height / 2f)
        drawCircle(FormulaBlue.copy(alpha = 0.42f), size.minDimension * 0.46f, center)
        drawCircle(FormulaRed, size.minDimension * 0.34f, center, style = Stroke(2.dp.toPx()))
        drawCircle(FormulaPurple, size.minDimension * 0.12f, center + Offset(-4.dp.toPx(), 1.dp.toPx()))
        drawCircle(FormulaRed, size.minDimension * 0.07f, center + Offset(5.dp.toPx(), 4.dp.toPx()))
    }
}

@Composable
private fun FormulaMembrane(modifier: Modifier = Modifier) {
    val motion = rememberInfiniteTransition(label = "formula-membrane")
    val phase by motion.animateFloat(
        initialValue = 0f,
        targetValue = 1f,
        animationSpec = infiniteRepeatable(tween(7000), repeatMode = RepeatMode.Restart),
        label = "formula-membrane-phase",
    )
    Canvas(modifier.alpha(0.32f)) {
        repeat(3) { lane ->
            val y = size.height * (0.23f + lane * 0.25f)
            val path = Path().apply {
                moveTo(0f, y)
                repeat(12) { point ->
                    val x = size.width * (point + 1) / 12f
                    val wave = sin((point / 2f + phase * 2f + lane) * Math.PI).toFloat()
                    lineTo(x, y + wave * 8.dp.toPx())
                }
            }
            drawPath(path, if (lane == 1) FormulaBlue else FormulaLine, style = Stroke(1.dp.toPx()))
        }
    }
}

private fun formulaGyroRoute(kind: NativeDriverKind): String =
    when (kind) {
        NativeDriverKind.Paradise, NativeDriverKind.Hook, NativeDriverKind.TWT,
        NativeDriverKind.RtHookNoBuffer -> "驱动陀螺链路"
        NativeDriverKind.Unknown -> "等待驱动选择"
    }

private fun formulaTouchRoute(kind: NativeDriverKind): String =
    when (kind) {
        NativeDriverKind.Paradise, NativeDriverKind.Hook -> "驱动触摸链路"
        NativeDriverKind.RtHookNoBuffer -> "当前驱动不支持触摸"
        NativeDriverKind.TWT -> "驱动触摸链路"
        NativeDriverKind.Unknown -> "等待驱动选择"
    }
