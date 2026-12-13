package com.wbc.kernel.ui.screen

import androidx.compose.animation.AnimatedVisibility
import androidx.compose.animation.core.FastOutSlowInEasing
import androidx.compose.animation.core.animateFloatAsState
import androidx.compose.animation.core.spring
import androidx.compose.animation.core.tween
import androidx.compose.animation.expandVertically
import androidx.compose.animation.fadeIn
import androidx.compose.animation.fadeOut
import androidx.compose.animation.shrinkVertically
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.interaction.collectIsPressedAsState
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ColumnScope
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
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.scale
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.compose.ui.window.Dialog
import com.wbc.kernel.util.ShellUtils
import com.wbc.kernel.ui.components.BioCommandButton
import com.wbc.kernel.ui.components.BioPageHeader
import com.wbc.kernel.ui.components.BioSectionLabel
import com.wbc.kernel.ui.components.CellShapes
import com.wbc.kernel.ui.theme.WbcWorkbenchTokens
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext

private val ManagerBg: Color get() = WbcWorkbenchTokens.Background
private val ManagerText: Color get() = WbcWorkbenchTokens.Text
private val ManagerSubText: Color get() = WbcWorkbenchTokens.Muted
private val ManagerBlue: Color get() = WbcWorkbenchTokens.Accent
private val ManagerGreen: Color get() = WbcWorkbenchTokens.Success

private data class RootConfigFile(
    val name: String,
    val path: String,
    val sizeBytes: Long,
    val modified: String,
) {
    val shortSize: String
        get() = when {
            sizeBytes >= 1024 * 1024 -> "%.1f MB".format(sizeBytes / 1024f / 1024f)
            sizeBytes >= 1024 -> "%.1f KB".format(sizeBytes / 1024f)
            else -> "$sizeBytes B"
        }
}

private val RUNTIME_ROOT_DIR = ShellUtils.TITAN_ROOT_DIR

@Composable
fun ConfigManagerScreen(
    onClose: () -> Unit,
    modifier: Modifier = Modifier,
) {
    val scope = rememberCoroutineScope()
    var files by remember { mutableStateOf<List<RootConfigFile>>(emptyList()) }
    var loading by remember { mutableStateOf(true) }
    var notice by remember { mutableStateOf<String?>(null) }
    var previewFile by remember { mutableStateOf<RootConfigFile?>(null) }
    var previewText by remember { mutableStateOf<String?>(null) }
    var previewRequestId by remember { mutableIntStateOf(0) }
    var reloadToken by remember { mutableIntStateOf(0) }

    LaunchedEffect(reloadToken) {
        loading = true
        files = runCatching {
            withContext(Dispatchers.IO) { RootConfigManager.listFiles() }
        }.getOrElse {
            notice = it.message ?: "样本采集失败"
            emptyList()
        }
        loading = false
    }

    LaunchedEffect(notice) {
        if (notice != null) {
            delay(3200)
            notice = null
        }
    }

    Box(
        modifier = modifier
            .fillMaxSize()
            .statusBarsPadding()
            .navigationBarsPadding(),
    ) {
        LazyColumn(
            modifier = Modifier.fillMaxSize(),
            contentPadding = PaddingValues(start = 20.dp, top = 6.dp, end = 20.dp, bottom = 30.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp),
        ) {
            item {
                BioPageHeader(
                    code = "LAB / 02",
                    title = "配方培养皿",
                    subtitle = if (loading) "正在扫描细胞运行区" else "已收录 ${files.size} 份配方样本",
                    onBack = onClose,
                    trailing = {
                        BioCommandButton(text = "重新采样", onClick = { reloadToken++ })
                    },
                )
            }
            item {
                AnimatedVisibility(
                    visible = notice != null,
                    enter = expandVertically(animationSpec = spring(stiffness = 420f, dampingRatio = 0.88f)) +
                        fadeIn(animationSpec = tween(160, easing = FastOutSlowInEasing)),
                    exit = shrinkVertically(animationSpec = spring(stiffness = 420f, dampingRatio = 0.88f)) +
                        fadeOut(animationSpec = tween(140, easing = FastOutSlowInEasing)),
                ) {
                    NoticeCard(notice ?: "", ManagerBlue)
                }
            }
            item {
                RootPathCard()
            }
            item {
                BioSectionLabel(code = "SAMPLES", title = "配方样本序列")
            }
            if (loading) {
                item {
                    EmptyManagerCard("正在采集 Root 配方区...")
                }
            } else if (files.isEmpty()) {
                item {
                    EmptyManagerCard("当前培养区尚无配方样本")
                }
            } else {
                items(files.chunked(2), key = { row -> row.joinToString("|") { it.path } }) { rowFiles ->
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.spacedBy(10.dp),
                    ) {
                        rowFiles.forEach { file ->
                            ConfigFileRow(
                                file = file,
                                accent = ManagerBlue,
                                onPreview = {
                                    val requestId = ++previewRequestId
                                    previewFile = file
                                    previewText = null
                                    scope.launch {
                                        val loadedText = withContext(Dispatchers.IO) {
                                            RootConfigManager.preview(file)
                                        }
                                        if (previewRequestId == requestId && previewFile?.path == file.path) {
                                            previewText = loadedText
                                        }
                                    }
                                },
                                onExport = {
                                    scope.launch {
                                        notice = runCatching {
                                            withContext(Dispatchers.IO) { RootConfigManager.exportToDownloads(file) }
                                        }.fold(
                                            onSuccess = { "样本已释放：$it" },
                                            onFailure = { it.message ?: "样本释放失败" },
                                        )
                                    }
                                },
                                modifier = Modifier.weight(1f),
                            )
                        }
                        if (rowFiles.size == 1) Spacer(Modifier.weight(1f))
                    }
                }
            }
        }

        previewFile?.let { file ->
            Dialog(
                onDismissRequest = {
                    previewRequestId++
                    previewFile = null
                    previewText = null
                },
            ) {
                PreviewCard(
                    file = file,
                    text = previewText,
                    accent = ManagerBlue,
                    onClose = {
                        previewRequestId++
                        previewFile = null
                        previewText = null
                    },
                )
            }
        }
    }
}

@Composable
private fun RootPathCard() {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .clip(CellShapes.reversePanel(18.dp))
            .background(Color.White.copy(alpha = 0.72f))
            .border(1.dp, ManagerBlue.copy(alpha = 0.20f), CellShapes.reversePanel(18.dp))
            .padding(horizontal = 15.dp, vertical = 13.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        FolderIcon(Modifier.size(24.dp), ManagerBlue)
        Spacer(Modifier.width(12.dp))
        Column(modifier = Modifier.weight(1f)) {
            Text("细胞运行区", color = ManagerSubText, fontSize = 10.sp, fontWeight = FontWeight.Bold)
            Spacer(Modifier.height(3.dp))
            Text(RUNTIME_ROOT_DIR, color = ManagerText, fontSize = 13.sp, fontWeight = FontWeight.ExtraBold)
        }
        Text("JSON / LOG / PID", color = ManagerBlue, fontSize = 10.sp, fontWeight = FontWeight.Bold)
    }
}

@Composable
private fun ConfigFileRow(
    file: RootConfigFile,
    accent: Color,
    onPreview: () -> Unit,
    onExport: () -> Unit,
    modifier: Modifier = Modifier,
) {
    Column(
        modifier = modifier
            .height(154.dp)
            .clip(CellShapes.panel(22.dp))
            .background(Color.White.copy(alpha = 0.78f))
            .border(1.dp, accent.copy(alpha = 0.22f), CellShapes.panel(22.dp))
            .padding(13.dp),
    ) {
        FileIcon(Modifier.size(24.dp), accent)
        Spacer(Modifier.height(10.dp))
        Text(
            file.name,
            color = ManagerText,
            fontSize = 14.sp,
            fontWeight = FontWeight.ExtraBold,
            maxLines = 1,
            overflow = TextOverflow.Ellipsis,
        )
        Text("${file.shortSize} · ${file.modified}", color = ManagerSubText, fontSize = 10.sp, maxLines = 1)
        Spacer(Modifier.weight(1f))
        Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
            BioCommandButton("观察", onPreview, Modifier.weight(1f))
            BioCommandButton("释放", onExport, Modifier.weight(1f), primary = true)
        }
    }
}

@Composable
private fun PreviewCard(
    file: RootConfigFile,
    text: String?,
    accent: Color,
    onClose: () -> Unit,
) {
    ConfigCellPanel {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Text(file.name, modifier = Modifier.weight(1f), color = ManagerText, fontSize = 18.sp, fontWeight = FontWeight.ExtraBold)
            BioCommandButton("收束", onClose)
        }
        Spacer(Modifier.height(12.dp))
        Box(
            modifier = Modifier
                .fillMaxWidth()
                .clip(CellShapes.reversePanel(18.dp))
                .background(Color(0xFFF8FAFC))
                .border(1.dp, accent.copy(alpha = 0.16f), CellShapes.reversePanel(18.dp))
                .padding(14.dp),
        ) {
            Text(
                text ?: "正在解析样本...",
                color = ManagerText,
                fontSize = 12.sp,
                lineHeight = 18.sp,
            )
        }
    }
}

@Composable
private fun NoticeCard(message: String, accent: Color) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .clip(CellShapes.reversePanel(18.dp))
            .background(accent.copy(alpha = 0.10f))
            .border(1.dp, accent.copy(alpha = 0.20f), CellShapes.reversePanel(18.dp))
            .padding(horizontal = 14.dp, vertical = 12.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Box(
            modifier = Modifier
                .size(8.dp)
                .clip(CircleShape)
                .background(accent),
        )
        Spacer(Modifier.width(10.dp))
        Text(message, color = ManagerText, fontSize = 13.sp, fontWeight = FontWeight.Bold)
    }
}

@Composable
private fun EmptyManagerCard(text: String) {
    ConfigCellPanel {
        Text(text, color = ManagerSubText, fontSize = 14.sp, fontWeight = FontWeight.SemiBold)
    }
}

@Composable
private fun ConfigCellPanel(
    modifier: Modifier = Modifier,
    padding: androidx.compose.ui.unit.Dp = 16.dp,
    content: @Composable ColumnScope.() -> Unit,
) {
    Column(
        modifier = modifier
            .fillMaxWidth()
            .clip(CellShapes.panel(26.dp))
            .background(
                Brush.linearGradient(
                    listOf(
                        Color.White.copy(alpha = 0.92f),
                        Color(0xFFF8FAFC).copy(alpha = 0.78f),
                    ),
                ),
            )
            .border(1.dp, Color.White.copy(alpha = 0.76f), CellShapes.panel(26.dp))
            .border(1.dp, Color(0x11101010), CellShapes.panel(26.dp))
            .padding(padding),
        content = content,
    )
}

@Composable
private fun FolderIcon(modifier: Modifier, tint: Color) {
    Canvas(modifier = modifier) {
        val p = Path().apply {
            moveTo(size.width * 0.08f, size.height * 0.28f)
            lineTo(size.width * 0.38f, size.height * 0.28f)
            lineTo(size.width * 0.48f, size.height * 0.40f)
            lineTo(size.width * 0.92f, size.height * 0.40f)
            lineTo(size.width * 0.92f, size.height * 0.82f)
            lineTo(size.width * 0.08f, size.height * 0.82f)
            close()
        }
        drawPath(p, tint.copy(alpha = 0.18f))
        drawPath(p, tint, style = Stroke(width = size.minDimension * 0.07f))
    }
}

@Composable
private fun FileIcon(modifier: Modifier, tint: Color) {
    Canvas(modifier = modifier) {
        val p = Path().apply {
            moveTo(size.width * 0.24f, size.height * 0.10f)
            lineTo(size.width * 0.62f, size.height * 0.10f)
            lineTo(size.width * 0.82f, size.height * 0.30f)
            lineTo(size.width * 0.82f, size.height * 0.90f)
            lineTo(size.width * 0.24f, size.height * 0.90f)
            close()
        }
        drawPath(p, tint.copy(alpha = 0.16f))
        drawPath(p, tint, style = Stroke(width = size.minDimension * 0.065f))
        drawLine(tint, Offset(size.width * 0.34f, size.height * 0.50f), Offset(size.width * 0.68f, size.height * 0.50f), strokeWidth = size.minDimension * 0.055f)
        drawLine(tint, Offset(size.width * 0.34f, size.height * 0.66f), Offset(size.width * 0.64f, size.height * 0.66f), strokeWidth = size.minDimension * 0.055f)
    }
}

private object RootConfigManager {
    suspend fun listFiles(): List<RootConfigFile> {
        val command =
            "mkdir -p ${RUNTIME_ROOT_DIR.sq()} && " +
                "find ${RUNTIME_ROOT_DIR.sq()} -maxdepth 1 -type f 2>/dev/null | sort | while IFS= read -r f; do " +
                "name=\$(basename \"\$f\"); " +
                "case \"\$name\" in ${ShellUtils.TITAN_CONFIG_NAME}) ;; *) continue;; esac; " +
                "size=\$(wc -c < \"\$f\" 2>/dev/null || echo 0); " +
                "mod=\$(date -r \"\$f\" '+%Y-%m-%d %H:%M' 2>/dev/null || echo '-'); " +
                "printf '%s\\t%s\\t%s\\t%s\\n' \"\$name\" \"\$f\" \"\$size\" \"\$mod\"; " +
                "done"
        val result = ShellUtils.execRoot(command)
        if (result.exitCode != 0) throw IllegalStateException(result.stderr.ifBlank { "无法采集细胞运行区 $RUNTIME_ROOT_DIR" })
        return result.stdout
            .lineSequence()
            .mapNotNull { line ->
                val parts = line.split('\t')
                if (parts.size < 4) null else RootConfigFile(
                    name = parts[0],
                    path = parts[1],
                    sizeBytes = parts[2].toLongOrNull() ?: 0L,
                    modified = parts[3],
                )
            }
            .toList()
    }

    suspend fun preview(file: RootConfigFile): String {
        val result = ShellUtils.execRoot("sed -n '1,220p' ${file.path.sq()} 2>/dev/null")
        if (result.exitCode != 0) return result.stderr.ifBlank { "无法解析配方样本" }
        return result.stdout.take(9000).ifBlank { "(样本内容为空)" }
    }

    suspend fun exportToDownloads(file: RootConfigFile): String {
        val targetDir = "/storage/emulated/0/Download/白细胞/运行"
        val target = "$targetDir/${file.name}"
        val result = ShellUtils.execRoot(
            "mkdir -p ${targetDir.sq()} && " +
                "cp ${file.path.sq()} ${target.sq()} && " +
                "chmod 644 ${target.sq()}",
        )
        if (result.exitCode != 0) throw IllegalStateException(result.stderr.ifBlank { "样本释放失败" })
        return target
    }

}

private fun String.sq(): String = with(ShellUtils) { shellQuote() }
