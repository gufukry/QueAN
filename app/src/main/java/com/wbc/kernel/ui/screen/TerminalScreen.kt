package com.wbc.kernel.ui.screen

import android.content.ClipData
import android.content.ClipboardManager
import android.content.Context
import android.util.Base64
import android.widget.Toast
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.text.BasicTextField
import androidx.compose.foundation.text.KeyboardActions
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Text
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.focus.FocusRequester
import androidx.compose.ui.focus.focusRequester
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.platform.LocalSoftwareKeyboardController
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.ImeAction
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.wbc.kernel.config.NativeDriverKind
import com.wbc.kernel.config.NativeRuntimeConfig
import com.wbc.kernel.util.InteractiveShell
import com.wbc.kernel.util.ShellUtils
import com.wbc.kernel.ui.components.WhiteCellMotionBackground
import com.wbc.kernel.ui.components.BioCommandButton
import com.wbc.kernel.ui.components.BioPageHeader
import com.wbc.kernel.ui.components.BioSectionLabel
import com.wbc.kernel.ui.components.CellShapes
import com.wbc.kernel.ui.theme.WbcWorkbenchTokens
import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.Job
import kotlinx.coroutines.delay
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock
import kotlinx.coroutines.withTimeoutOrNull

class TerminalLaunch(
    val title: String,
    val mode: TerminalMode = TerminalMode.Interactive,
    val logPath: String = ShellUtils.NATIVE_RUN_LOG_PATH,
    val pidPath: String = ShellUtils.NATIVE_PID_PATH,
    val processName: String = ShellUtils.TITAN_BINARY_NAME,
    val driverKind: NativeDriverKind? = null,
    val prepare: suspend (Context) -> String
) {
    companion object {
        fun titanExecutable(config: NativeRuntimeConfig = NativeRuntimeConfig()): TerminalLaunch {
            val effective = config.withAutomaticInputChannels()
            return TerminalLaunch(
                title = "唤醒细胞核心",
                mode = TerminalMode.Detached,
                logPath = ShellUtils.TITAN_ROOT_RUN_LOG_PATH,
                pidPath = ShellUtils.TITAN_ROOT_PID_PATH,
                driverKind = effective.driverKind,
                prepare = { ctx ->
                    val path = ShellUtils.prepareTitanExecutable(ctx)
                    ShellUtils.saveTitanNativeConfig(ctx, effective)
                    ShellUtils.prepareTitanFont(ctx)
                    ShellUtils.prepareCodvEspAssets(ctx)
                    val pathArg = "'" + path.replace("'", "'\\''") + "'"
                    "exec $pathArg ${effective.recordingMode.arg} --renderer=${effective.renderEngine.configValue}"
                }
            )
        }

        fun singleAsset(
            title: String,
            assetName: String,
            runAsBinary: Boolean = false,
            driverKind: NativeDriverKind? = null,
            detached: Boolean = false,
        ): TerminalLaunch = TerminalLaunch(
            title = title,
            mode = if (detached) TerminalMode.DetachedFlash else TerminalMode.Interactive,
            driverKind = driverKind,
            prepare = { ctx ->
                val path = ShellUtils.prepareAssetExecutable(ctx, assetName)
                val q = "'" + path.replace("'", "'\\''") + "'"
                if (runAsBinary) q else "sh $q"
            }
        )

        fun scriptSequence(
            title: String,
            assets: List<String>,
            driverKind: NativeDriverKind? = null,
            detached: Boolean = false,
        ): TerminalLaunch = TerminalLaunch(
            title = title,
            mode = if (detached) TerminalMode.DetachedFlash else TerminalMode.Interactive,
            driverKind = driverKind,
            prepare = { ctx ->
                assets.mapIndexed { index, assetName ->
                    val path = ShellUtils.prepareAssetExecutable(ctx, assetName)
                    val q = "'" + path.replace("'", "'\\''") + "'"
                    val label = assetName.substringAfterLast('/')
                    "echo '==> [$index] $label' && sh $q"
                }.joinToString(" && ")
            }
        )

    }
}

enum class TerminalMode {
    Interactive,
    Detached,
    DetachedFlash
}

private val TermBg: Color get() = Color(0xF20C1726)
private val TermSurface: Color get() = WbcWorkbenchTokens.Text
private val TermBorder: Color get() = WbcWorkbenchTokens.Border
private val TermText: Color get() = WbcWorkbenchTokens.AccentInk
private val TermDim: Color get() = WbcWorkbenchTokens.Faint
private val TermAccent: Color get() = WbcWorkbenchTokens.AccentHover

// 刷入脚本成功(exitCode==0)后记录当前驱动。DetachedFlash 与 Interactive 两条
// 刷入成功后只记录驱动 kind；输入通道做兼容重映射，绝不回退默认，避免换驱动丢配置。
private suspend fun recordDriverOnFlashSuccess(
    context: Context,
    driverKind: NativeDriverKind?,
    exitCode: Int?,
    appendOutput: (String) -> Unit,
) {
    if (exitCode != 0) return
    val kind = driverKind?.takeIf { it != NativeDriverKind.Unknown } ?: return
    try {
        ShellUtils.selectNativeDriver(
            context = context,
            kind = kind,
        )
        appendOutput(
            "\n[培养株] 植入序列完成，当前培养株：${kind.displayName}\n" +
                "[培养株] 唯一运行配方已写入：${ShellUtils.NATIVE_CONFIG_PATH}\n"
        )
    } catch (cancelled: CancellationException) {
        throw cancelled
    } catch (err: Exception) {
        appendOutput(
            "\n[培养株] 植入序列完成，但配方接入失败：${err.message ?: "unknown"}\n"
        )
    }
}

@Composable
fun TerminalScreen(
    launch: TerminalLaunch,
    onClose: () -> Unit
) {
    val context = LocalContext.current
    val keyboardController = LocalSoftwareKeyboardController.current
    val scope = rememberCoroutineScope()
    val scrollState = rememberScrollState()
    val inputFocusRequester = remember { FocusRequester() }

    val title = launch.title
    val outputBuffer = remember(launch) { mutableStateOf("") }
    val statusText = remember { mutableStateOf("正在构建激活序列…") }
    val isReady = remember { mutableStateOf(false) }
    val inputSending = remember { mutableStateOf(false) }
    val inputText = remember { mutableStateOf("") }
    val shellRef = remember { mutableStateOf<InteractiveShell?>(null) }
    val tailJobRef = remember { mutableStateOf<Job?>(null) }
    val nativeOutputOnly = launch.mode == TerminalMode.Detached
    val nativeOutputReader = remember(launch) { NativeOutputReader(launch.logPath) }
    val nativeOutputStarted = remember(launch) { mutableStateOf(false) }

    suspend fun collectNativeOutput(): Boolean = nativeOutputReader.collectAvailable { chunk ->
        outputBuffer.value += stripAnsi(chunk)
    }

    suspend fun collectExportLog(): String {
        if (nativeOutputOnly && nativeOutputStarted.value) {
            collectNativeOutput()
        }
        return outputBuffer.value
    }

    DisposableEffect(launch) {
        val job = scope.launch {
            try {
                if (!nativeOutputOnly) {
                    outputBuffer.value = outputBuffer.value +
                        "白细胞需要接通 Root 通道才能释放并唤醒核心载体。\n" +
                        "若系统弹出 Root 授权，请允许 WBC 接通核心权限链路。\n\n"
                }
                statusText.value = "正在建立 Root 通道…"
                val rootCheck = ShellUtils.execRoot("id -u")
                with(ShellUtils) { rootCheck.requireSuccess("建立 Root 通道") }
                val uid = rootCheck.stdout.lineSequence().firstOrNull()?.trim().orEmpty()
                if (uid != "0") {
                    throw IllegalStateException(
                        "Root 通道建立失败。\n" +
                            "核心权限链路返回 uid=$uid，尚未达到 root(uid=0) 活性。\n" +
                            "请在 Root 管理器中允许 com.wbc.kernel 后重新唤醒。"
                    )
                }
                if (!nativeOutputOnly) outputBuffer.value += "Root 通道已接通，正在释放核心载体…\n"
                statusText.value = "正在释放核心载体…"
                launch.driverKind?.takeIf { !nativeOutputOnly && it != NativeDriverKind.Unknown }?.let { kind ->
                    outputBuffer.value = outputBuffer.value + "[培养株] 预期接种株：${kind.displayName}\n"
                }
                val command = launch.prepare(context)
                statusText.value = "核心载体就绪，正在唤醒…"
                if (!nativeOutputOnly) outputBuffer.value += "核心载体已释放，正在唤醒细胞核心…\n激活序列准备完成。\n\n"
                if (launch.mode == TerminalMode.Detached) {
                    statusText.value = "后台激活中"
                    val start = ShellUtils.startDetachedCommand(
                        command = command,
                        logPath = launch.logPath,
                        pidPath = launch.pidPath
                    )
                    nativeOutputStarted.value = true
                    collectNativeOutput()
                    if (start.exitCode != 0) {
                        throw IllegalStateException(start.stderr.ifBlank { start.stdout }.ifBlank { "后台激活失败" })
                    }
                    val pid = start.stdout.lineSequence().firstOrNull()?.trim().orEmpty()
                    statusText.value = if (pid.isNotBlank()) "核心活跃 PID $pid" else "核心后台活跃"
                    isReady.value = true
                    tailJobRef.value = scope.launch {
                        var idleTicks = 0
                        while (isActive) {
                            idleTicks = if (collectNativeOutput()) 0 else idleTicks + 1
                            delay(if (idleTicks > 5) 2000L else 500L)
                        }
                    }
                    while (isActive) {
                        val status = ShellUtils.detachedStatus(launch.processName, launch.pidPath)
                        val running = status.stdout.trim().isNotBlank()
                        isReady.value = running
                        val livePid = status.stdout.lineSequence().firstOrNull()?.trim().orEmpty()
                        statusText.value = if (running) "核心活跃 PID $livePid" else "核心活性已停止"
                        if (!running) break
                        delay(1000)
                    }
                    tailJobRef.value?.cancel()
                    tailJobRef.value?.join()
                    // Drain the executable's final stdout/stderr, not system
                    // logcat or the separate persistent diagnostic files.
                    outputBuffer.value = collectExportLog()
                } else if (launch.mode == TerminalMode.DetachedFlash) {
                    statusText.value = "培养株植入中（后台）"
                    val flashToken = java.util.UUID.randomUUID().toString()
                    val resultPath = "${ShellUtils.FLASH_LOG_PATH}.exit"
                    val resultTmp = "$resultPath.$flashToken.tmp"
                    val flashScript = buildString {
                        append("cd /data/adb 2>/dev/null\n")
                        append("{ ").append(command).append(" ; }\n")
                        append("flash_exit_code=\$?\n")
                        append("printf '\\n").append(EXIT_MARKER).append("%s\\n' \"\$flash_exit_code\"\n")
                        append("printf '").append(flashToken).append(":%s\\n' \"\$flash_exit_code\" > '")
                            .append(resultTmp).append("' && mv -f '").append(resultTmp)
                            .append("' '").append(resultPath).append("'\n")
                    }
                    val start = ShellUtils.startDetachedFlash(flashScript)
                    if (start.exitCode != 0) {
                        throw IllegalStateException(
                            start.stderr.ifBlank { start.stdout }.ifBlank { "后台植入序列启动失败" }
                        )
                    }
                    isReady.value = true
                    tailJobRef.value = scope.launch {
                        tailRootLog(ShellUtils.FLASH_LOG_PATH) { chunk ->
                            val clean = stripAnsi(chunk)
                            outputBuffer.value = outputBuffer.value + clean
                        }
                    }
                    val exitCode = withTimeoutOrNull(180_000) {
                        var code: Int? = null
                        while (isActive && code == null) {
                            val result = ShellUtils.execRoot("cat '$resultPath' 2>/dev/null")
                            if (result.exitCode == 0) {
                                code = parseDetachedFlashResult(result.stdout, flashToken)
                            }
                            if (code == null) delay(500)
                        }
                        code
                    }
                    tailJobRef.value?.cancel()
                    outputBuffer.value = outputBuffer.value
                        .replace(Regex("\\n?${Regex.escape(EXIT_MARKER)}\\d+\\s*"), "")
                    statusText.value = when (exitCode) {
                        null -> "培养株植入超时"
                        0 -> "植入序列已收束"
                        else -> "植入失败（退出码 $exitCode）"
                    }
                    isReady.value = false
                    recordDriverOnFlashSuccess(context, launch.driverKind, exitCode) { msg ->
                        outputBuffer.value = outputBuffer.value + msg
                    }
                } else {
                    statusText.value = "激活序列运行中"
                    val shell = InteractiveShell.start(scope, command, useSu = true)
                    shellRef.value = shell
                    isReady.value = true
                    val transcript = StringBuilder()
                    val exitCode = try {
                        shell.output.collect { chunk ->
                            val cleanChunk = stripAnsi(chunk)
                            transcript.append(cleanChunk)
                            outputBuffer.value = outputBuffer.value + cleanChunk
                        }
                        resolveInteractiveFlashExitCode(transcript, shell.waitFor())
                    } finally {
                        shell.close()
                    }
                    outputBuffer.value = outputBuffer.value
                        .replace(Regex("\\n?${Regex.escape(EXIT_MARKER)}\\d+\\s*"), "")
                    statusText.value = when (exitCode) {
                        null -> "植入结果未知：未收到退出标记"
                        0 -> "激活序列已收束"
                        else -> "植入失败（退出码 $exitCode）"
                    }
                    if (exitCode == null) {
                        outputBuffer.value += "\n[植入未确认] 终端未返回完整执行结果，请保留输出后重试。\n"
                    }
                    isReady.value = false
                    recordDriverOnFlashSuccess(context, launch.driverKind, exitCode) { msg ->
                        outputBuffer.value = outputBuffer.value + msg
                    }
                }
            } catch (cancelled: CancellationException) {
                throw cancelled
            } catch (e: Exception) {
                isReady.value = false
                if (nativeOutputOnly) {
                    statusText.value = "核心激活失败：${e.message}"
                } else {
                    outputBuffer.value = outputBuffer.value + "\n[激活失败]\n${e.message}\n"
                    statusText.value = "核心激活失败"
                }
            }
        }
        onDispose {
            tailJobRef.value?.cancel()
            shellRef.value?.close()
            job.cancel()
        }
    }

    LaunchedEffect(outputBuffer.value) {
        scrollState.scrollTo(scrollState.maxValue)
    }

    val sendCurrent: () -> Unit = sendCurrent@{
        val shell = shellRef.value ?: return@sendCurrent
        if (inputSending.value || !shell.isAlive) return@sendCurrent
        val text = inputText.value
        inputSending.value = true
        scope.launch {
            try {
                if (shell.send(text)) {
                    if (inputText.value == text) inputText.value = ""
                    inputFocusRequester.requestFocus()
                    keyboardController?.show()
                } else {
                    isReady.value = false
                    statusText.value = "终端输入未送达"
                }
            } finally {
                inputSending.value = false
            }
        }
    }

    val stopCurrent: () -> Unit = {
        scope.launch {
            if (launch.mode == TerminalMode.Detached) {
                val result = ShellUtils.stopDetachedProcess(launch.processName, launch.pidPath)
                val alive = result.stdout.trim().isNotBlank()
                isReady.value = alive
                statusText.value = if (alive) "核心休眠失败" else "核心已休眠"
                if (!alive) {
                    tailJobRef.value?.cancel()
                    tailJobRef.value?.join()
                    collectNativeOutput()
                }
            } else {
                shellRef.value?.close()
                isReady.value = false
                statusText.value = "核心已休眠"
                outputBuffer.value = outputBuffer.value + "\n[STOP] shell closed\n"
            }
        }
    }

    Box(
        modifier = Modifier
            .fillMaxSize()
    ) {
        WhiteCellMotionBackground(dark = true)
        Column(
            modifier = Modifier
                .fillMaxSize()
                .statusBarsPadding()
                .navigationBarsPadding()
                .imePadding()
        ) {
            BioPageHeader(
                code = "LIVE / 05",
                title = title,
                subtitle = statusText.value,
                onBack = onClose,
                dark = true,
            )
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .padding(horizontal = 20.dp, vertical = 8.dp),
                horizontalArrangement = Arrangement.spacedBy(8.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                StatusDot(running = isReady.value)
                Text(
                    if (isReady.value) "活性链路在线" else "活性链路待机",
                    modifier = Modifier.weight(1f),
                    color = if (isReady.value) TermAccent else TermDim,
                    fontSize = 11.sp,
                    fontWeight = FontWeight.Bold,
                    fontFamily = FontFamily.Monospace,
                )
                BioCommandButton(
                    text = if (nativeOutputOnly) "复制输出" else "采集日志",
                    dark = true,
                    onClick = {
                        scope.launch {
                            val content = collectExportLog()
                            if (content.isBlank()) return@launch
                            // Keep the clipboard Binder payload bounded. The
                            // file export below retains the full collected text.
                            val clipboardText = if (content.length > 128 * 1024) {
                                "[内容较长，剪贴板仅保留末尾；请使用导出按钮保存完整内容]\n" + content.takeLast(128 * 1024)
                            } else content
                            val cm = context.getSystemService(Context.CLIPBOARD_SERVICE) as ClipboardManager
                            cm.setPrimaryClip(ClipData.newPlainText(if (nativeOutputOnly) "WBC 原始输出" else "白细胞 日志", clipboardText))
                            Toast.makeText(context, if (nativeOutputOnly) "原始输出已复制" else "核心日志已采集到剪贴板", Toast.LENGTH_SHORT).show()
                        }
                    },
                )
                BioCommandButton(
                    text = if (nativeOutputOnly) "导出输出" else "释放日志",
                    dark = true,
                    onClick = {
                        scope.launch {
                            val content = collectExportLog()
                            if (content.isBlank()) return@launch
                            val path = exportLogToFile(context, title, content)
                            Toast.makeText(
                                context,
                                if (nativeOutputOnly) {
                                    if (path != null) "输出已导出到 $path" else "输出导出失败"
                                } else {
                                    if (path != null) "日志已释放到 $path" else "日志释放失败"
                                },
                                Toast.LENGTH_LONG,
                            ).show()
                        }
                    },
                )
                BioCommandButton(
                    text = "休眠核心",
                    dark = true,
                    danger = true,
                    onClick = { if (isReady.value) stopCurrent() },
                )
            }

            BioSectionLabel(
                code = "STREAM",
                title = if (nativeOutputOnly) "WBC 原始输出 · stdout / stderr" else "细胞核心脉冲流",
                modifier = Modifier.padding(horizontal = 20.dp, vertical = 8.dp),
                dark = true,
            )

            Box(
                modifier = Modifier
                    .weight(1f)
                    .fillMaxWidth()
                    .padding(horizontal = 14.dp)
                    .clip(CellShapes.panel(20.dp))
                    .background(TermBg.copy(alpha = 0.88f))
                    .border(1.dp, TermBorder, CellShapes.panel(20.dp))
                    .padding(horizontal = 14.dp, vertical = 8.dp)
            ) {
                Column(
                    modifier = Modifier
                        .fillMaxSize()
                        .verticalScroll(scrollState)
                ) {
                    Text(
                        outputBuffer.value.ifEmpty { if (nativeOutputOnly) "等待可执行文件输出…" else "等待核心脉冲…" },
                        color = if (outputBuffer.value.isEmpty()) TermDim else TermText,
                        fontSize = 12.sp,
                        fontFamily = FontFamily.Monospace,
                        lineHeight = 16.sp
                    )
                    Spacer(Modifier.height(8.dp))
                }
            }

            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .padding(horizontal = 14.dp, vertical = 10.dp),
                verticalAlignment = Alignment.CenterVertically
            ) {
                Box(
                    modifier = Modifier
                        .weight(1f)
                        .clip(CellShapes.control(12.dp))
                        .background(TermSurface)
                        .border(0.7.dp, TermBorder, CellShapes.control(12.dp))
                        .padding(horizontal = 12.dp, vertical = 10.dp),
                    contentAlignment = Alignment.CenterStart
                ) {
                    if (launch.mode == TerminalMode.Detached) {
                        Text(
                            "后台运行：显示可执行文件原始输出，不支持输入",
                            color = TermDim,
                            fontSize = 13.sp,
                            fontFamily = FontFamily.Monospace
                        )
                    } else if (inputText.value.isEmpty()) {
                        Text(
                            "输入指令并回车注入…",
                            color = TermDim,
                            fontSize = 13.sp,
                            fontFamily = FontFamily.Monospace
                        )
                    }
                    BasicTextField(
                        value = inputText.value,
                        onValueChange = { inputText.value = it },
                        enabled = launch.mode == TerminalMode.Interactive &&
                            isReady.value,
                        textStyle = TextStyle(
                            color = TermText,
                            fontSize = 13.sp,
                            fontFamily = FontFamily.Monospace
                        ),
                        cursorBrush = SolidColor(TermAccent),
                        singleLine = true,
                        keyboardOptions = KeyboardOptions(imeAction = ImeAction.Send),
                        keyboardActions = KeyboardActions(onSend = { sendCurrent() }),
                        modifier = Modifier
                            .fillMaxWidth()
                            .focusRequester(inputFocusRequester)
                    )
                }
                Spacer(Modifier.width(10.dp))
                SendButton(
                    enabled = launch.mode == TerminalMode.Interactive &&
                        isReady.value && !inputSending.value &&
                        shellRef.value?.isAlive == true,
                    onClick = sendCurrent
                )
            }
        }
    }
}

private class NativeOutputReader(private val path: String) {
    private val mutex = Mutex()
    private val cursor = NativeOutputCursor()

    suspend fun collectAvailable(onChunk: (String) -> Unit): Boolean = mutex.withLock {
        var received = false
        var snapshotIdentity: String? = null
        var snapshotEnd = 0L
        while (true) {
            val result = ShellUtils.execRoot(buildNativeOutputReadCommand(path, cursor.offset, cursor.identity))
            // A temporary root/read failure must not clear the cursor or add
            // unrelated errors to the executable's output. Retry next poll.
            if (result.exitCode != 0) break
            val chunk = parseNativeOutputChunk(result.stdout) ?: break
            if (snapshotIdentity == null) {
                snapshotIdentity = chunk.identity
                snapshotEnd = chunk.size
            } else if (snapshotIdentity != chunk.identity) {
                break
            }
            val bytes = runCatching { Base64.decode(chunk.base64, Base64.DEFAULT) }.getOrNull() ?: break
            val text = cursor.accept(chunk, bytes) ?: break
            if (text.isNotEmpty()) onChunk(text)
            received = received || bytes.isNotEmpty()
            // Drain only this snapshot, not an indefinitely growing file.
            if (bytes.isEmpty() || cursor.offset >= snapshotEnd) break
        }
        received
    }
}

// Driver flash output keeps its existing display formatting and input behavior.
private suspend fun tailRootLog(
    logPath: String,
    onChunk: suspend (String) -> Unit
) {
    var offset = 0
    var idleTicks = 0
    var lastLine: String? = null
    while (true) {
        val startByte = offset + 1
        val logPathQ = with(ShellUtils) { logPath.shellQuote() }
        val result = ShellUtils.execRoot(
            "if [ -f $logPathQ ]; then " +
                "size=\$(wc -c < $logPathQ 2>/dev/null || echo 0); " +
                "if [ \"\$size\" -gt $offset ]; then " +
                "tail -c +$startByte $logPathQ; " +
                "fi; " +
                "echo; echo __TITAN_LOG_SIZE__=\$size; " +
                "fi"
        )
        if (result.stdout.isNotBlank()) {
            val marker = "__TITAN_LOG_SIZE__="
            val sizeLine = result.stdout.lineSequence().lastOrNull { it.startsWith(marker) }
            val nextSize = sizeLine?.removePrefix(marker)?.trim()?.toIntOrNull()
            val rawBody = result.stdout.lineSequence()
                .filterNot { it.startsWith(marker) }
                .joinToString("\n")
                .trimEnd()
            val body = buildString {
                for (line in rawBody.split('\n')) {
                    if (isSeparatorLine(line)) continue
                    val trimmed = line.trimEnd()
                    if (trimmed == lastLine) continue
                    append(line).append('\n')
                    lastLine = trimmed
                }
            }.trimEnd()
            if (body.isNotBlank()) {
                onChunk(body + "\n")
                idleTicks = 0
            } else {
                idleTicks++
            }
            if (nextSize != null && nextSize >= offset) {
                offset = nextSize
            }
        } else {
            idleTicks++
        }
        delay(if (idleTicks > 5) 2000 else 500)
    }
}

private fun stripAnsi(text: String): String =
    text.replace(Regex("\u001B\\[[0-9;]*[mABCDEFGHJKSTfhilmnprsu]"), "")

private val SeparatorBarChars = "-–—─━═│┃".toSet()

private fun isSeparatorLine(line: String): Boolean {
    var s = stripAnsi(line).trim()
    if (s.startsWith("[")) {
        val end = s.indexOf(']')
        if (end >= 0) s = s.substring(end + 1).trim()
    }
    if (s.isEmpty()) return false
    return s.all { it == ' ' || it in SeparatorBarChars }
}

@Composable
private fun HorizontalLine() {
    Box(
        modifier = Modifier
            .fillMaxWidth()
            .height(0.7.dp)
            .background(TermBorder)
    )
}

@Composable
private fun CloseButton(onClick: () -> Unit) {
    Box(
        modifier = Modifier
            .size(36.dp)
            .clip(CellShapes.icon)
            .background(TermSurface)
            .border(0.7.dp, TermBorder, CellShapes.icon)
            .clickable(onClick = onClick),
        contentAlignment = Alignment.Center
    ) {
        androidx.compose.foundation.Canvas(modifier = Modifier.size(14.dp)) {
            val s = size.width
            val stroke = 1.6.dp.toPx()
            drawLine(
                color = TermText,
                start = Offset(s * 0.2f, s * 0.2f),
                end = Offset(s * 0.8f, s * 0.8f),
                strokeWidth = stroke
            )
            drawLine(
                color = TermText,
                start = Offset(s * 0.8f, s * 0.2f),
                end = Offset(s * 0.2f, s * 0.8f),
                strokeWidth = stroke
            )
        }
    }
}

@Composable
private fun TermTextButton(label: String, enabled: Boolean, onClick: () -> Unit) {
    val fg = if (enabled) TermText else TermDim
    Box(
        modifier = Modifier
            .height(32.dp)
            .clip(CellShapes.control(9.dp))
            .background(TermSurface)
            .border(0.7.dp, TermBorder, CellShapes.control(9.dp))
            .clickable(enabled = enabled, onClick = onClick)
            .padding(horizontal = 10.dp),
        contentAlignment = Alignment.Center
    ) {
        Text(
            label,
            color = fg,
            fontSize = 12.sp,
            fontWeight = FontWeight.SemiBold
        )
    }
}

private fun exportLogToFile(context: Context, title: String, content: String): String? = runCatching {
    val dir = context.getExternalFilesDir("logs") ?: context.filesDir
    if (!dir.exists()) dir.mkdirs()
    val stamp = java.text.SimpleDateFormat("yyyyMMdd_HHmmss", java.util.Locale.US)
        .format(java.util.Date())
    val safeTitle = title.replace(Regex("[^A-Za-z0-9_\\-]"), "_").take(24)
    val file = java.io.File(dir, "titan_${safeTitle}_$stamp.log")
    file.writeText(content)
    file.absolutePath
}.getOrNull()

@Composable
private fun StatusDot(running: Boolean) {
    Box(
        modifier = Modifier
            .size(10.dp)
            .clip(CircleShape)
            .background(if (running) TermAccent else TermDim)
    )
}

@Composable
private fun StopButton(enabled: Boolean, onClick: () -> Unit) {
    val bg = if (enabled) Color(0xFF3A171A) else TermSurface
    val fg = if (enabled) Color(0xFFFF6B7A) else TermDim
    Box(
        modifier = Modifier
            .height(32.dp)
            .clip(CellShapes.control(9.dp))
            .background(bg)
            .border(0.7.dp, if (enabled) WbcWorkbenchTokens.DangerDark else TermBorder, CellShapes.control(9.dp))
            .clickable(enabled = enabled, onClick = onClick)
            .padding(horizontal = 12.dp),
        contentAlignment = Alignment.Center
    ) {
        Text(
            "休眠",
            color = fg,
            fontSize = 12.sp,
            fontWeight = FontWeight.SemiBold
        )
    }
}

@Composable
private fun SendButton(enabled: Boolean, onClick: () -> Unit) {
    val bg = if (enabled) TermAccent else TermSurface
    val fg = if (enabled) TermBg else TermDim
    Box(
        modifier = Modifier
            .height(40.dp)
            .clip(CellShapes.control(12.dp))
            .background(bg)
            .border(0.7.dp, if (enabled) TermAccent else TermBorder, CellShapes.control(12.dp))
            .clickable(enabled = enabled, onClick = onClick)
            .padding(horizontal = 16.dp),
        contentAlignment = Alignment.Center
    ) {
        Text(
            "注入",
            color = fg,
            fontSize = 13.sp,
            fontWeight = FontWeight.SemiBold
        )
    }
}
