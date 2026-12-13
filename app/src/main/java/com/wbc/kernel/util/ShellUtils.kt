package com.wbc.kernel.util

import android.content.Context
import android.util.JsonReader
import android.util.JsonToken
import android.util.Log
import com.wbc.kernel.BuildConfig
import com.wbc.kernel.config.NativeConfigStore
import com.wbc.kernel.config.NativeDriverKind
import com.wbc.kernel.config.NativeRuntimeConfig
import java.io.File
import java.io.IOException
import java.io.StringReader
import java.util.concurrent.atomic.AtomicBoolean
import org.json.JSONException
import org.json.JSONObject
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.NonCancellable
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.channels.Channel
import kotlinx.coroutines.channels.trySendBlocking
import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.receiveAsFlow
import kotlinx.coroutines.launch
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.withContext

object ShellUtils {

    private val nativeConfigTransactionMutex = Mutex()

    private const val NATIVE_TEMP_DIR = "/data/local/tmp/duobaan"
    const val TITAN_ROOT_DIR = "/data/adb/WBC"

    const val TITAN_BINARY_NAME = "WBC"
    const val TITAN_ASSET_PATH = "titan/arm64-v8a/$TITAN_BINARY_NAME"
    const val TITAN_CONFIG_NAME = "wbc_config.json"
    const val TITAN_ROOT_PATH = "$TITAN_ROOT_DIR/$TITAN_BINARY_NAME"
    const val NATIVE_CONFIG_PATH = "$TITAN_ROOT_DIR/$TITAN_CONFIG_NAME"
    private const val NATIVE_CONFIG_BACKUP_PATH = "$NATIVE_CONFIG_PATH.bak"
    private const val NATIVE_CONFIG_CORRUPT_PATH = "$NATIVE_CONFIG_PATH.corrupt"
    private const val NATIVE_CONFIG_WRITE_LOCK_PATH = "$NATIVE_CONFIG_PATH.write.lock"
    private const val NATIVE_CONFIG_MISSING_EXIT_CODE = 44
    const val NATIVE_RUN_LOG_PATH = "$NATIVE_TEMP_DIR/run.log"
    const val NATIVE_DIAGNOSTICS_DIR = "$TITAN_ROOT_DIR/logs"
    const val NATIVE_PID_PATH = "$NATIVE_TEMP_DIR/wbc.pid"
    const val TITAN_ROOT_RUN_LOG_PATH = NATIVE_RUN_LOG_PATH
    const val TITAN_ROOT_PID_PATH = NATIVE_PID_PATH
    const val CODV_ESP_ASSET_PATH = "$NATIVE_TEMP_DIR/assets/codv"
    const val FLASH_SCRIPT_PATH = "$NATIVE_TEMP_DIR/.titan_flash.sh"
    const val FLASH_LOG_PATH = "$NATIVE_TEMP_DIR/.titan_flash.log"
    const val TITAN_FONT_ASSET_PATH = "fonts/ios17.ttf"
    const val TITAN_FONT_DEVICE_PATH = "$NATIVE_TEMP_DIR/fonts/ios17.ttf"
    const val DRIVER_INSTALLERS_UNAVAILABLE = "本版本暂不内置驱动安装包，请先在外部安装驱动，并在运行配置中选择对应类型"

    data class Result(val exitCode: Int, val stdout: String, val stderr: String)

    suspend fun execRoot(command: String): Result = RootShell.exec(command)

    suspend fun prepareAssetExecutable(
        context: Context,
        assetName: String,
        targetName: String = assetName.substringAfterLast('/')
    ): String = withContext(Dispatchers.IO) {
        check(BuildConfig.BUNDLED_DRIVERS || !assetName.startsWith("drivers/")) {
            DRIVER_INSTALLERS_UNAVAILABLE
        }
        val safeTarget = sanitizeFileName(targetName)
        val local = File(context.filesDir, safeTarget)
        context.assets.open(assetName).use { input ->
            local.outputStream().use { output ->
                input.copyTo(output)
            }
        }
        val tempDir = NATIVE_TEMP_DIR.shellQuote()
        val tempPath = "$NATIVE_TEMP_DIR/$safeTarget"
        val tempPathQ = tempPath.shellQuote()
        val srcPathQ = local.absolutePath.shellQuote()
        val processNameQ = safeTarget.shellQuote()
        execRoot(
            "mkdir -p $tempDir && " +
                "for pid in \$(pidof $processNameQ 2>/dev/null); do kill -9 \"\$pid\" 2>/dev/null || true; done && " +
                "sleep 0.1 && rm -f $tempPathQ && " +
                "cp $srcPathQ $tempPathQ && chmod 755 $tempPathQ"
        ).requireSuccess("复制 $safeTarget 到临时目录")
        tempPath
    }

    suspend fun prepareTitanExecutable(context: Context): String = withContext(Dispatchers.IO) {
        val local = File(context.filesDir, TITAN_BINARY_NAME)
        context.assets.open(TITAN_ASSET_PATH).use { input ->
            local.outputStream().use { output ->
                input.copyTo(output)
            }
        }
        val rootPathQ = TITAN_ROOT_PATH.shellQuote()
        val srcPathQ = local.absolutePath.shellQuote()
        val processNameQ = TITAN_BINARY_NAME.shellQuote()
        val contractDirs = listOf(
            TITAN_ROOT_DIR,
            "$TITAN_ROOT_DIR/skin",
            NATIVE_TEMP_DIR
        ).joinToString(" ") { it.shellQuote() }
        execRoot(
            "mkdir -p $contractDirs && " +
                "rm -f '/data/adb/WBC/run.log' '/data/adb/WBC/wbc.pid' " +
                "${NATIVE_RUN_LOG_PATH.shellQuote()} ${NATIVE_PID_PATH.shellQuote()} && " +
                "rm -f '/data/adb/Titan/titan_config.json' '/data/adb/Titan/CFG.json' '/data/adb/Titan/prefs.json' '/data/adb/Titan/helper/helper.json' '/data/adb/Titan/loader_identity.json' '/data/adb/Titan/loader_identity_avatar.png' && " +
                "rmdir '/data/adb/Titan/helper' '/data/adb/Titan' 2>/dev/null || true && " +
                "for pid in \$(pidof $processNameQ 2>/dev/null); do kill -9 \"\$pid\" 2>/dev/null || true; done && " +
                "sleep 0.1 && rm -f $rootPathQ && " +
                "cp $srcPathQ $rootPathQ && chmod 755 $rootPathQ"
        ).requireSuccess("复制白细胞核心到 $TITAN_ROOT_DIR")
        TITAN_ROOT_PATH
    }

    /**
     * 原子地提交 APK Native 偏好与唯一 root JSON。
     * root 写入失败时恢复提交前偏好，避免 APK 与 native ELF 各自看到一套配置。
     */
    suspend fun saveTitanNativeConfig(
        context: Context,
        config: NativeRuntimeConfig,
    ): NativeRuntimeConfig = commitTitanNativeConfig(context) { config }

    /** Update a top-level section in the single canonical root configuration. */
    suspend fun updateTitanNativeConfig(update: (JSONObject) -> Unit) {
        nativeConfigTransactionMutex.lock()
        try {
            withContext(NonCancellable + Dispatchers.IO) {
                writeTitanNativeConfig { root -> update(root) }
            }
        } finally {
            nativeConfigTransactionMutex.unlock()
        }
    }

    private suspend fun commitTitanNativeConfig(
        context: Context,
        update: (NativeRuntimeConfig) -> NativeRuntimeConfig,
    ): NativeRuntimeConfig {
        nativeConfigTransactionMutex.lock()
        try {
            val previous = NativeConfigStore.load(context)
            val normalized = update(previous).withAutomaticInputChannels()
            // 偏好一旦提交，root 写入或失败回滚必须作为一个不可取消事务完成，
            // 否则取消可能卡在两者之间，导致 APK 与 ELF 各自看到一套配置。
            return withContext(NonCancellable + Dispatchers.IO) {
                try {
                    NativeConfigStore.save(context, normalized)
                    writeTitanNativeConfig { root ->
                        normalized.writeLauncherOwnedKeys(root, context)
                    }
                } catch (t: Throwable) {
                    runCatching { NativeConfigStore.save(context, previous) }
                    throw t
                }
                normalized
            }
        } finally {
            nativeConfigTransactionMutex.unlock()
        }
    }

    /**
     * 记录当前驱动到唯一配置 `/data/adb/WBC/wbc_config.json`。
     * 默认 **不** 强制覆盖输入通道：只把不兼容通道重映射，ESP/自瞄/压枪等用户参数全部保留。
     * 仅当 JSON 缺通道字段时才会补齐。
     */
    suspend fun selectNativeDriver(
        context: Context,
        kind: NativeDriverKind,
    ): NativeRuntimeConfig = commitTitanNativeConfig(context) { previous ->
        previous.copy(driverKind = kind)
    }

    private suspend fun writeTitanNativeConfig(
        updateLauncherKeys: (JSONObject) -> Unit
    ) = withContext(Dispatchers.IO) {
        execRoot("mkdir -p ${TITAN_ROOT_DIR.shellQuote()}")
            .requireSuccess("准备白细胞 Native 配置目录")
        val lockToken = acquireTitanNativeConfigWriteLock()
        try {
            val root = loadTitanNativeConfigForUpdate()
            updateLauncherKeys(root)
            writeTitanNativeConfigAtomic(root.toString(2) + "\n")
        } finally {
            withContext(NonCancellable) {
                releaseTitanNativeConfigWriteLock(lockToken)
            }
        }
    }

    private suspend fun acquireTitanNativeConfigWriteLock(): String {
        val token = "${android.os.Process.myPid()}_${System.nanoTime()}"
        val payload = """
            set -u
            lock=${NATIVE_CONFIG_WRITE_LOCK_PATH.shellQuote()}
            owner="${'$'}lock/owner"
            token=${token.shellQuote()}
            attempt=0
            while :; do
                if mkdir "${'$'}lock" 2>/dev/null; then
                    if ! printf '%s' "${'$'}token" > "${'$'}owner"; then
                        rmdir "${'$'}lock" 2>/dev/null || true
                        exit 24
                    fi
                    exit 0
                fi
                now=${'$'}(date +%s 2>/dev/null || printf '0')
                modified=${'$'}(stat -c %Y "${'$'}lock" 2>/dev/null || printf '%s' "${'$'}now")
                owner_value=${'$'}(cat "${'$'}owner" 2>/dev/null || printf '')
                owner_pid=${'$'}{owner_value%%_*}
                owner_alive=0
                case "${'$'}owner_pid" in
                    ''|*[!0-9]*) ;;
                    *) kill -0 "${'$'}owner_pid" 2>/dev/null && owner_alive=1 ;;
                esac
                if [ "${'$'}now" -gt 0 ] 2>/dev/null && [ "${'$'}modified" -gt 0 ] 2>/dev/null && \
                   [ ${'$'}((now - modified)) -ge 30 ] && [ "${'$'}owner_alive" -eq 0 ]; then
                    stale="${'$'}lock.stale.${'$'}token"
                    if mv "${'$'}lock" "${'$'}stale" 2>/dev/null; then
                        rm -f "${'$'}stale/owner" 2>/dev/null || true
                        rmdir "${'$'}stale" 2>/dev/null || true
                    fi
                    continue
                fi
                attempt=${'$'}((attempt + 1))
                [ "${'$'}attempt" -lt 60 ] || exit 23
                sleep 0.05
            done
        """.trimIndent()
        val lock = RootShell.execScript(payload)
        lock.requireSuccess("等待白细胞 Native 配置写锁")
        return token
    }

    private suspend fun releaseTitanNativeConfigWriteLock(token: String) {
        val payload = """
            lock=${NATIVE_CONFIG_WRITE_LOCK_PATH.shellQuote()}
            owner="${'$'}lock/owner"
            token=${token.shellQuote()}
            current=${'$'}(cat "${'$'}owner" 2>/dev/null || printf '')
            if [ "${'$'}current" = "${'$'}token" ]; then
                rm -f "${'$'}owner" 2>/dev/null || true
                rmdir "${'$'}lock" 2>/dev/null || true
            fi
        """.trimIndent()
        RootShell.execScript(payload)
    }

    private suspend fun loadTitanNativeConfigForUpdate(): JSONObject {
        val liveText = readTitanNativeConfigText(NATIVE_CONFIG_PATH)
            ?: return loadTitanNativeConfigBackupOrCreate()
        return try {
            parseTitanConfigObjectStrict(liveText, TITAN_CONFIG_NAME)
        } catch (liveError: JSONException) {
            val repaired = parseKnownMalformedTitanConfig(liveText, TITAN_CONFIG_NAME)
            backupCorruptTitanNativeConfig()
            if (repaired != null) {
                Log.w(
                    "TitanConfig",
                    "Repaired the legacy missing comma between native.driver enableTouch/enableGyro"
                )
                repaired
            } else {
                loadTitanNativeConfigBackupOrCreate(
                    liveFailure =
                        "$TITAN_CONFIG_NAME JSON 解析失败: ${liveError.message ?: "invalid json"}",
                    liveCause = liveError,
                )
            }
        }
    }
    private suspend fun loadTitanNativeConfigBackupOrCreate(
        liveFailure: String? = null,
        liveCause: Throwable? = null,
    ): JSONObject {
        val backupText = readTitanNativeConfigText(NATIVE_CONFIG_BACKUP_PATH)
        if (backupText == null) {
            if (liveFailure == null) return JSONObject()
            throw IllegalStateException(
                "$liveFailure；$TITAN_CONFIG_NAME.bak 不存在，拒绝覆盖以免丢失悬浮窗配置",
                liveCause,
            )
        }
        return try {
            parseTitanConfigObjectStrict(backupText, "$TITAN_CONFIG_NAME.bak")
        } catch (backupError: JSONException) {
            val repaired = parseKnownMalformedTitanConfig(
                backupText,
                "$TITAN_CONFIG_NAME.bak",
            )
            if (repaired != null) {
                Log.w(
                    "TitanConfig",
                    "Recovered from backup with the legacy native.driver comma defect"
                )
                return repaired
            }
            val prefix = liveFailure ?: "$TITAN_CONFIG_NAME 不存在"
            throw IllegalStateException(
                "$prefix；$TITAN_CONFIG_NAME.bak JSON 解析失败，拒绝覆盖以免丢失悬浮窗配置: " +
                    (backupError.message ?: "invalid json"),
                backupError,
            )
        }
    }

    private suspend fun backupCorruptTitanNativeConfig() {
        val payload = """
            src=${NATIVE_CONFIG_PATH.shellQuote()}
            dst=${NATIVE_CONFIG_CORRUPT_PATH.shellQuote()}
            tmp="${'$'}dst.tmp.${'$'}${'$'}"
            rm -f "${'$'}tmp" 2>/dev/null || true
            cp -f "${'$'}src" "${'$'}tmp" || { rm -f "${'$'}tmp"; exit 31; }
            chmod 600 "${'$'}tmp" 2>/dev/null || true
            mv -f "${'$'}tmp" "${'$'}dst" || { rm -f "${'$'}tmp"; exit 32; }
        """.trimIndent()
        val backup = RootShell.execScript(payload)
        if (backup.exitCode != 0) {
            Log.w(
                "TitanConfig",
                "无法保存 $TITAN_CONFIG_NAME.corrupt，继续尝试从 .bak 恢复: exit=${backup.exitCode}"
            )
        }
    }

    private fun parseKnownMalformedTitanConfig(
        text: String,
        sourceName: String,
    ): JSONObject? {
        val repaired = repairKnownNativeDriverFlagComma(text) ?: return null
        return try {
            parseTitanConfigObjectStrict(repaired, "$sourceName (repaired)")
        } catch (_: JSONException) {
            null
        }
    }

    private fun parseTitanConfigObjectStrict(text: String, sourceName: String): JSONObject {
        if (text.indexOf('\u0000') >= 0) {
            throw JSONException("$sourceName 包含非法 NUL 字符")
        }
        try {
            JsonReader(StringReader(text)).use { reader ->
                reader.isLenient = false
                if (reader.peek() != JsonToken.BEGIN_OBJECT) {
                    throw JSONException("$sourceName 顶层必须是 JSON 对象")
                }
                reader.skipValue()
                if (reader.peek() != JsonToken.END_DOCUMENT) {
                    throw JSONException("$sourceName JSON 对象后存在多余内容")
                }
            }
        } catch (parseError: JSONException) {
            throw parseError
        } catch (parseError: Exception) {
            throw JSONException(
                "$sourceName 不是严格且完整的 JSON 对象: " +
                    (parseError.message ?: "invalid json")
            )
        }
        return JSONObject(text)
    }

    private suspend fun readTitanNativeConfigText(configPath: String): String? {
        val configPathQ = configPath.shellQuote()
        val probe = execRoot(
            "if [ -f $configPathQ ]; then cat $configPathQ; " +
                "else exit $NATIVE_CONFIG_MISSING_EXIT_CODE; fi"
        )
        if (probe.exitCode == NATIVE_CONFIG_MISSING_EXIT_CODE) {
            return null
        }
        if (probe.exitCode != 0) {
            throw IllegalStateException(
                rootFailureMessage("读取白细胞 Native 配置 $configPath", probe).trimEnd() +
                    "\n已拒绝覆盖现有配置"
            )
        }
        return probe.stdout
    }

    private suspend fun writeTitanNativeConfigAtomic(content: String) {
        val encoded = android.util.Base64.encodeToString(
            content.toByteArray(Charsets.UTF_8),
            android.util.Base64.NO_WRAP
        )
        val payload = """
            set -u
            dir=${TITAN_ROOT_DIR.shellQuote()}
            path=${NATIVE_CONFIG_PATH.shellQuote()}
            tmp="${'$'}path.tmp.${'$'}${'$'}"
            rm -f "${'$'}tmp" 2>/dev/null || true
            mkdir -p "${'$'}dir" || exit 20
            printf '%s' '$encoded' | base64 -d > "${'$'}tmp" || {
                rm -f "${'$'}tmp" 2>/dev/null || true
                exit 21
            }
            chmod 644 "${'$'}tmp" 2>/dev/null || true
            (restorecon "${'$'}tmp" 2>/dev/null || true)
            (sync -f "${'$'}tmp" 2>/dev/null || sync 2>/dev/null || true)
            mv -f "${'$'}tmp" "${'$'}path" || { rm -f "${'$'}tmp"; exit 22; }
        """.trimIndent()
        val write = RootShell.execScript(payload)
        write.requireSuccess("写入白细胞 Native 配置")
    }

    suspend fun prepareCodvEspAssets(context: Context): String = withContext(Dispatchers.IO) {
        val files = listAssetFiles(context, "codv")
        val targetDir = CODV_ESP_ASSET_PATH
        val targetDirQ = targetDir.shellQuote()
        if (files.isEmpty()) {
            execRoot("mkdir -p $targetDirQ").requireSuccess("创建 CODV 图片资源目录")
            return@withContext targetDir
        }

        val staged = mutableListOf<Pair<File, String>>()
        for (rel in files) {
            val safeRel = sanitizeFileName(rel)
            val localStage = File(context.filesDir, "_codv_asset_$safeRel")
            context.assets.open("codv/$rel").use { input ->
                localStage.outputStream().use { output ->
                    input.copyTo(output)
                }
            }
            staged += localStage to rel
        }

        val cmds = StringBuilder()
        cmds.append("rm -rf $targetDirQ && mkdir -p $targetDirQ")
        for ((local, rel) in staged) {
            val dst = "$targetDir/$rel"
            val dstDir = dst.substringBeforeLast('/', targetDir)
            cmds.append(" && mkdir -p ${dstDir.shellQuote()}")
            cmds.append(" && cp ${local.absolutePath.shellQuote()} ${dst.shellQuote()}")
            cmds.append(" && chmod 644 ${dst.shellQuote()}")
        }
        execRoot(cmds.toString()).requireSuccess("复制 CODV 头像/武器图片资源")
        for ((local, _) in staged) {
            try { local.delete() } catch (_: Exception) {}
        }
        targetDir
    }

    suspend fun prepareTitanFont(context: Context): String = withContext(Dispatchers.IO) {
        val local = File(context.filesDir, "titan_ios17.ttf")
        context.assets.open(TITAN_FONT_ASSET_PATH).use { input ->
            local.outputStream().use { output ->
                input.copyTo(output)
            }
        }
        val targetDir = TITAN_FONT_DEVICE_PATH.substringBeforeLast('/')
        execRoot(
            "mkdir -p ${targetDir.shellQuote()} && " +
                "cp ${local.absolutePath.shellQuote()} ${TITAN_FONT_DEVICE_PATH.shellQuote()} && " +
                "chmod 644 ${TITAN_FONT_DEVICE_PATH.shellQuote()}"
        ).requireSuccess("写入白细胞字体")
        TITAN_FONT_DEVICE_PATH
    }

    suspend fun exportDriverAssets(
        context: Context,
        assetFolder: String,
        files: List<String>,
        targetName: String
    ): String = withContext(Dispatchers.IO) {
        check(BuildConfig.BUNDLED_DRIVERS) { DRIVER_INSTALLERS_UNAVAILABLE }
        val safeTarget = sanitizeFileName(targetName)
        val deviceDir = "$NATIVE_TEMP_DIR/manual_drivers/$safeTarget"
        val deviceDirQ = deviceDir.shellQuote()
        val cmds = StringBuilder()
        cmds.append("rm -rf $deviceDirQ && mkdir -p $deviceDirQ")
        val staged = mutableListOf<Pair<File, String>>()
        for (rel in files) {
            val assetPath = "$assetFolder/$rel"
            val safeRel = sanitizeFileName(rel)
            val localStage = File(context.filesDir, "_export_${safeTarget}_$safeRel")
            context.assets.open(assetPath).use { input ->
                localStage.outputStream().use { output ->
                    input.copyTo(output)
                }
            }
            staged += localStage to rel
        }
        for ((local, rel) in staged) {
            val srcQ = local.absolutePath.shellQuote()
            val dstQ = "$deviceDir/$rel".shellQuote()
            cmds.append(" && cp $srcQ $dstQ && chmod 644 $dstQ")
        }
        execRoot(cmds.toString()).requireSuccess("导出驱动文件")
        for ((local, _) in staged) {
            try { local.delete() } catch (_: Exception) {}
        }
        deviceDir
    }

    private fun sanitizeFileName(name: String): String {
        return name
            .replace('\\', '_')
            .replace('/', '_')
            .replace(' ', '_')
    }

    private fun listAssetFiles(context: Context, folder: String): List<String> {
        val out = mutableListOf<String>()

        fun walk(assetPath: String, relPrefix: String) {
            val children = context.assets.list(assetPath)?.toList().orEmpty()
            for (name in children) {
                val childPath = "$assetPath/$name"
                val childRel = if (relPrefix.isEmpty()) name else "$relPrefix/$name"
                val nested = context.assets.list(childPath)?.toList().orEmpty()
                if (nested.isEmpty()) {
                    out += childRel
                } else {
                    walk(childPath, childRel)
                }
            }
        }

        walk(folder, "")
        return out
    }

    suspend fun softReboot(): Result {
        return execRoot("setprop ctl.restart zygote")
    }

    suspend fun rebootSpringBoard(): Result {
        return execRoot("am force-stop com.android.systemui && am start -n com.android.systemui/.SystemUIService")
    }

    suspend fun runUiCache(): Result {
        return execRoot("pm clear com.android.packageinstaller 2>/dev/null; pm trim-caches 999G")
    }

    suspend fun readNativeRunLog(): Result {
        // The old implementation ignored run.log entirely. Keep persistent
        // diagnostics across restarts and use the existing configured root path.
        return execRoot(buildString {
            append("printf '%s\\n' '=== WBC native sessions (newest 5) ==='; ")
            append("ls -1t ${NATIVE_DIAGNOSTICS_DIR.shellQuote()}/session-*.log 2>/dev/null | ")
            append("head -n 5 | while IFS= read -r f; do ")
            append("printf '\\n=== %s ===\\n' \"\${f##*/}\"; head -n 100 \"\$f\"; ")
            append("printf '%s\\n' '--- session tail (may overlap) ---'; tail -n 200 \"\$f\"; ")
            append("c=\"\${f%.log}.crash\"; ")
            append("if [ -s \"\$c\" ]; then printf '%s\\n' '--- fatal signal ---'; cat \"\$c\"; ")
            append("printf '%s\\n' '--- WBC startup mappings (full maps in session .maps file) ---'; ")
            append("grep -E '/WBC([[:space:]]|$)' \"\${f%.log}.maps\" 2>/dev/null | head -n 32; fi; done; ")
            append("printf '\\n%s\\n' '=== launcher stdout/stderr ==='; ")
            append("tail -n 100 ${NATIVE_RUN_LOG_PATH.shellQuote()} 2>/dev/null; ")
            append("printf '\\n%s\\n' '=== relevant logcat ==='; ")
            append("logcat -d -t 500 2>/dev/null | ")
            append("grep -iE 'WBC|Titan|native|debuggerd|dlerror|fatal|crash' || true")
        })
    }

    suspend fun startDetachedCommand(
        command: String,
        logPath: String = NATIVE_RUN_LOG_PATH,
        pidPath: String = NATIVE_PID_PATH
    ): Result {
        val launchCommand = "cd ${"/data/adb".shellQuote()} && $command"
        val logDir = logPath.substringBeforeLast('/', NATIVE_TEMP_DIR)
        val payload = buildString {
            append("mkdir -p ${logDir.shellQuote()} && : > ${logPath.shellQuote()}\n")
            append(
                "setsid nohup /system/bin/sh -c ${launchCommand.shellQuote()} " +
                    "> ${logPath.shellQuote()} 2>&1 &\n"
            )
            append("sleep 0.1\n")
            append("pidof ${TITAN_BINARY_NAME.shellQuote()} 2>/dev/null || true\n")
        }
        return RootShell.execScript(payload)
    }

    suspend fun startDetachedFlash(
        script: String,
        scriptPath: String = FLASH_SCRIPT_PATH,
        logPath: String = FLASH_LOG_PATH
    ): Result {
        val logDir = logPath.substringBeforeLast('/', NATIVE_TEMP_DIR)
        val scriptDir = scriptPath.substringBeforeLast('/', NATIVE_TEMP_DIR)
        val b64 = android.util.Base64.encodeToString(
            script.toByteArray(Charsets.UTF_8),
            android.util.Base64.NO_WRAP
        )
        val payload = buildString {
            append("mkdir -p ${logDir.shellQuote()} ${scriptDir.shellQuote()}\n")
            append("printf '%s' '$b64' | base64 -d > ${scriptPath.shellQuote()}\n")
            append("chmod 755 ${scriptPath.shellQuote()}\n")
            append(": > ${logPath.shellQuote()}\n")
            append(
                "setsid nohup /system/bin/sh ${scriptPath.shellQuote()} " +
                    "> ${logPath.shellQuote()} 2>&1 &\n"
            )
            append("echo __TITAN_FLASH_STARTED__\n")
        }
        return RootShell.execScript(payload)
    }

    suspend fun stopDetachedProcess(
        processName: String = TITAN_BINARY_NAME,
        pidPath: String = NATIVE_PID_PATH
    ): Result {
        val nameQ = processName.shellQuote()
        return execRoot(
            "for pid in \$(pidof $nameQ 2>/dev/null); do kill \"\$pid\" 2>/dev/null || true; done; " +
                "sleep 0.2; " +
                "pidof $nameQ 2>/dev/null || true"
        )
    }

    suspend fun detachedStatus(
        processName: String = TITAN_BINARY_NAME,
        pidPath: String = NATIVE_PID_PATH
    ): Result {
        val nameQ = processName.shellQuote()
        return execRoot("pidof $nameQ 2>/dev/null || true")
    }

    suspend fun readNativeLogcat(): Result {
        return execRoot(
            "logcat -d -t 300 2>/dev/null | " +
                "grep -iE 'native|duobaan|imgui|niuto|dlerror|error|fatal|crash' || true"
        )
    }

    fun String.shellQuote(): String {
        return "'" + replace("'", "'\\''") + "'"
    }

    fun Result.requireSuccess(action: String): Result {
        if (exitCode == 0) return this
        throw IllegalStateException(rootFailureMessage(action, this))
    }

    fun rootFailureMessage(action: String, result: Result): String = buildString {
        appendLine("$action 失败。")
        appendLine("请在 Magisk / KernelSU / SuperSU 等 Root 管理器中允许白细胞获取 Root 权限，然后重新点击启动。")
        appendLine("如果没有弹出授权窗口，请打开 Root 管理器检查 com.wbc.kernel 是否被拒绝或未授权。")
        appendLine("退出码：${result.exitCode}")
        val detail = listOf(result.stderr, result.stdout)
            .filter { it.isNotBlank() }
            .joinToString("\n")
            .trim()
        if (detail.isNotBlank()) {
            appendLine("系统返回：")
            append(detail)
        }
    }.trim()
}

class InteractiveShell private constructor(
    private val handle: Long,
    private val supervisor: Job,
    private val outputChannel: Channel<String>
) {
    val output: Flow<String> = outputChannel.receiveAsFlow()
    private val writeLock = Any()
    private val closed = AtomicBoolean(false)
    private val exitCode = CompletableDeferred<Int>()

    @Volatile
    var isAlive: Boolean = true
        private set

    suspend fun send(line: String): Boolean = withContext(Dispatchers.IO) {
        if (!isAlive || closed.get()) return@withContext false
        try {
            writeRaw(line + "\n")
            true
        } catch (cancelled: CancellationException) {
            throw cancelled
        } catch (error: Exception) {
            fail(IOException("终端输入发送失败：${error.message}", error))
            false
        }
    }

    fun close() {
        // Process exit/EOF marks isAlive=false before native resources are released.
        if (!closed.compareAndSet(false, true)) return
        isAlive = false
        try { PtyBridge.close(handle) } catch (_: Exception) {}
        outputChannel.close()
        exitCode.cancel()
        supervisor.cancel()
    }

    suspend fun waitFor(): Int = exitCode.await()

    private fun fail(error: IOException) {
        outputChannel.close(error)
        close()
    }

    private fun writeRaw(text: String) {
        synchronized(writeLock) {
            if (!isAlive || closed.get()) throw IOException("终端已断开，输入未送达")
            val bytes = text.toByteArray(Charsets.UTF_8)
            var offset = 0
            while (offset < bytes.size) {
                val remaining = if (offset == 0) bytes else bytes.copyOfRange(offset, bytes.size)
                val written = PtyBridge.write(handle, remaining, remaining.size)
                if (written <= 0 || written > remaining.size) {
                    throw IOException("终端写入中断（已发送 $offset/${bytes.size} 字节）")
                }
                offset += written
            }
        }
    }

    companion object {
        fun start(
            scope: CoroutineScope,
            command: String,
            useSu: Boolean = true
        ): InteractiveShell {
            val channel = Channel<String>(Channel.UNLIMITED)
            val payload = "{ $command; }; printf '\\n__TITAN_EXIT_CODE__:%s\\n' \"\$?\"; exit"
            val handle = PtyBridge.start(
                if (useSu) RootShell.shellCommand(payload) else arrayOf("sh", "-c", payload),
                40,
                120
            )
            val supervisor = SupervisorJob(scope.coroutineContext[Job])
            val ioScope = CoroutineScope(scope.coroutineContext + supervisor + Dispatchers.IO)
            val shell = InteractiveShell(handle, supervisor, channel)

            ioScope.launch {
                val buffer = ByteArray(4096)
                try {
                    while (true) {
                        val n = PtyBridge.read(handle, buffer)
                        if (n <= 0) break
                        if (n > 0) {
                            channel.trySendBlocking(String(buffer, 0, n, Charsets.UTF_8))
                        }
                    }
                } catch (cancelled: CancellationException) {
                    throw cancelled
                } catch (error: Exception) {
                    shell.fail(IOException("终端输出读取失败：${error.message}", error))
                } finally {
                    shell.isAlive = false
                    channel.close()
                }
            }
            ioScope.launch {
                try {
                    val code = PtyBridge.waitFor(handle)
                    if (code < 0) throw IOException("未能取得终端进程退出状态")
                    shell.exitCode.complete(code)
                    shell.isAlive = false
                } catch (cancelled: CancellationException) {
                    throw cancelled
                } catch (error: Exception) {
                    shell.fail(IOException("终端进程等待失败：${error.message}", error))
                }
            }

            return shell
        }
    }
}
/**
 * Repairs the one malformed shape emitted by the old native writer. The match
 * is deliberately exact and singular; any other JSON corruption still fails
 * closed so unrelated user configuration is never guessed or overwritten.
 */
internal fun repairKnownNativeDriverFlagComma(text: String): String? {
    val pattern = Regex(
        """("enableTouch"\s*:\s*(?:true|false))([ \t\r\n]+)("enableGyro"\s*:)"""
    )
    val matches = pattern.findAll(text).toList()
    if (matches.size != 1) return null

    val match = matches.single()
    val replacement = match.groupValues[1] + "," +
        match.groupValues[2] + match.groupValues[3]
    return text.replaceRange(match.range, replacement)
}
