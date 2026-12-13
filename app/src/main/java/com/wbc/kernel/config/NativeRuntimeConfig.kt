package com.wbc.kernel.config

import android.content.Context
import kotlinx.coroutines.CancellationException
import org.json.JSONObject

data class NativeRuntimeConfig(
    val backgroundMode: NativeBackgroundMode = NativeBackgroundMode.NoBackground,
    val recordingMode: NativeRecordingMode = NativeRecordingMode.Protected,
    val modelMode: NativeModelMode = NativeModelMode.Enabled,
    val aimMoveMode: NativeMoveMode = NativeMoveMode.Gyro,
    val recoilMoveMode: NativeMoveMode = NativeMoveMode.Gyro,
    val tapMode: NativeTapMode = NativeTapMode.Disabled,
    val renderEngine: NativeRenderEngine = NativeRenderEngine.OpenGL,
    val driverKind: NativeDriverKind = NativeDriverKind.Paradise,
    // Keep Tracepoint selectable so the runtime channel stays configurable.
    // in the UI, but make the working path the default for new configurations.
    val twtGyroMethod: NativeTwtGyroMethod = NativeTwtGyroMethod.Uprobe,
) {
    /**
     * 全驱动共用一份输入通道配置。切换驱动时**绝不**回退到能力默认值，
     * 只把当前驱动不支持的通道重映射到等价通道（例如 write_touch ↔ driver_touch）。
     */
    fun withAutomaticInputChannels(): NativeRuntimeConfig {
        val caps = DriverCapabilities.of(driverKind)
        return copy(
            aimMoveMode = aimMoveMode.remapFor(caps),
            recoilMoveMode = recoilMoveMode.remapFor(caps),
            tapMode = tapMode.remapFor(caps, caps.defaultTapMode),
        )
    }

    fun writeLauncherOwnedKeys(
        root: JSONObject,
        context: Context,
    ) {
        val previousDriverKind = NativeDriverKind.fromConfigJson(root)
        // schemaVersion 由 ELF 侧独占：它标记的是 aimTrigger 等字段的**编号语义**
        // （见 config_json.h kTitanConfigSchemaVersion / runtime_config.cpp
        // MigrateLegacyAimTrigger）。APK 这里是读-改-写，硬写死版本号两个方向都会出错：
        // 写 1 会把 ELF 迁移完的新编号重新标成旧的 → 下次加载再迁移一次（强锁变开火自瞄）；
        // 写 2 会把还没迁移的老配置骗成已迁移 → 老用户的自瞄方式静默改档。
        // 所以：存在就原样保留，不存在就不写（缺省=1，且这种文件里也没有 aim 配置可迁）。
        root.put("source", "app/src/main/titan-native")

        val native = root.optJSONObject("native") ?: JSONObject().also { root.put("native", it) }
        native.put("renderer", renderEngine.configValue)
        native.put("background", backgroundMode.configValue)
        native.put("model", modelMode.configValue)
        native.put("recording", recordingMode.configValue)

        val bootstrapKind = driverKind
        val touch = native.optJSONObject("touch") ?: JSONObject().also { native.put("touch", it) }
        val diskAim = NativeMoveMode.fromConfigValue(touch.optNullableString("aimMove"))
        val diskRecoil = NativeMoveMode.fromConfigValue(touch.optNullableString("recoilMove"))
        val diskTap = NativeTapMode.fromConfigValue(touch.optNullableString("tapMode"))

        // 普通启动和驱动切换优先保留磁盘通道，再按新驱动做不兼容重映射；
        // 禁止用 APK 中可能滞后的偏好整段覆盖悬浮窗刚保存的输入策略。
        val seed = copy(
            aimMoveMode = diskAim ?: aimMoveMode,
            recoilMoveMode = diskRecoil ?: recoilMoveMode,
            tapMode = diskTap ?: tapMode,
        ).withAutomaticInputChannels()
        val safeAim = seed.aimMoveMode
        val safeRecoil = seed.recoilMoveMode
        val safeTap = seed.tapMode
        val driverChanged = bootstrapKind != NativeDriverKind.Unknown &&
            previousDriverKind != bootstrapKind
        val touchRouteMissing =
            !touch.has("aimMove") || !touch.has("recoilMove") || !touch.has("tapMode")

        if (bootstrapKind != NativeDriverKind.Unknown) {
            val driver = native.optJSONObject("driver") ?: JSONObject().also { native.put("driver", it) }
            driver.put("owner", "app-launcher")
            driver.put("kind", bootstrapKind.configValue)
            driver.put("useSystemTouch", bootstrapKind.usesSystemTouchByDefault)
            driver.put("useSystemGyro", bootstrapKind.usesSystemGyroByDefault)
            if (!driver.has("touchMethod")) driver.put("touchMethod", 0)
            if (!driver.has("touchSlot")) driver.put("touchSlot", 7)
            if (bootstrapKind == NativeDriverKind.TWT) {
                driver.put("gyroMethod", twtGyroMethod.value)
            } else {
                driver.put("gyroMethod", 0)
            }
            driver.put(
                "enableTouch",
                safeAim.isTouchOutput || safeRecoil.isTouchOutput || safeTap.isTouchOutput,
            )
            driver.put("enableGyro", safeAim.isGyroOutput || safeRecoil.isGyroOutput)
        } else {
            native.remove("driver")
            root.remove("driver")
        }

        // 仅在驱动切换（做兼容重映射）或缺字段时写回通道。
        // 普通启动不得把悬浮窗已保存的通道反向覆盖。
        if (driverChanged || touchRouteMissing) {
            touch.put("aimMove", safeAim.configValue)
            touch.put("recoilMove", safeRecoil.configValue)
            touch.put("tapMode", safeTap.configValue)
        }

        val surface = native.optJSONObject("surface") ?: JSONObject().also { native.put("surface", it) }
        surface.put("skipScreenshot", recordingMode.skipScreenshot)
        // 只写 APK 拥有的录屏开关；mirrorDisplay 若磁盘已有则保留，禁止每次 prepare 强行 false。
        if (!surface.has("mirrorDisplay")) {
            surface.put("mirrorDisplay", false)
        }

        val radar = native.optJSONObject("radar") ?: JSONObject().also { native.put("radar", it) }
        radar.put("enabled", NativeWebRadarConfig.loadEnabled(context))
    }
}

private fun JSONObject.optNullableString(key: String): String? =
    if (has(key) && !isNull(key)) optString(key).takeIf(String::isNotBlank) else null

enum class NativeBackgroundMode(val configValue: String) {
    Background("background"),
    NoBackground("foreground")
}

enum class NativeRecordingMode(
    val label: String,
    val arg: String,
    val configValue: String,
    val skipScreenshot: Boolean
) {
    Recordable(
        label = "可录屏",
        arg = "--recording=allow",
        configValue = "allow",
        skipScreenshot = false
    ),
    Protected(
        label = "防录屏",
        arg = "--recording=block",
        configValue = "block",
        skipScreenshot = true
    )
}

enum class NativeModelMode(val configValue: String) {
    Enabled("enabled"),
    Disabled("disabled")
}

enum class NativeMoveMode(val configValue: String) {
    Gyro("gyro"),
    DriverTouch("driver_touch"),
    WriteTouch("write_touch"),
    Disabled("disabled");

    companion object {
        fun fromConfigValue(raw: String?): NativeMoveMode? {
            val v = raw?.lowercase()?.trim().orEmpty()
            if (v.isEmpty()) return null
            return when (v) {
                "gyro" -> Gyro
                "orange_touch", "driver_touch", "kernel_touch", "touch" -> DriverTouch
                "write_touch", "system_touch" -> WriteTouch
                "disabled", "off", "false", "0" -> Disabled
                else -> null
            }
        }
    }
}

private val NativeMoveMode.isTouchOutput: Boolean
    get() = this == NativeMoveMode.DriverTouch || this == NativeMoveMode.WriteTouch

private val NativeMoveMode.isGyroOutput: Boolean
    get() = this == NativeMoveMode.Gyro

/**
 * 仅在当前驱动不支持时重映射；支持则原样保留用户选择。
 *
 * 只作用于瞄准/压枪通道（扳机走 [NativeTapMode.remapFor]）。
 * 未识别或不支持内核触摸的后端回退到陀螺，不启用额外的系统触摸写入器。
 */
private fun NativeMoveMode.remapFor(
    caps: DriverCapabilities,
): NativeMoveMode = when (this) {
    NativeMoveMode.Disabled -> NativeMoveMode.Disabled
    NativeMoveMode.Gyro -> NativeMoveMode.Gyro
    NativeMoveMode.DriverTouch -> when {
        caps.supportsKernelTouch -> NativeMoveMode.DriverTouch
        else -> NativeMoveMode.Gyro
    }
    NativeMoveMode.WriteTouch -> when {
        caps.supportsWriteTouch -> NativeMoveMode.WriteTouch
        caps.supportsKernelTouch -> NativeMoveMode.DriverTouch
        else -> NativeMoveMode.Gyro
    }
}

enum class NativeTapMode(val configValue: String) {
    DriverTouch("driver_touch"),
    WriteTouch("write_touch"),
    Disabled("disabled");

    companion object {
        fun fromConfigValue(raw: String?): NativeTapMode? {
            val v = raw?.lowercase()?.trim().orEmpty()
            if (v.isEmpty()) return null
            return when (v) {
                "orange_touch", "driver_touch", "kernel_touch", "touch" -> DriverTouch
                "write_touch", "system_touch" -> WriteTouch
                "disabled", "off", "false", "0" -> Disabled
                else -> null
            }
        }
    }
}

private val NativeTapMode.isTouchOutput: Boolean
    get() = this == NativeTapMode.DriverTouch || this == NativeTapMode.WriteTouch

/** 仅在当前驱动不支持时重映射；支持则原样保留用户选择。 */
private fun NativeTapMode.remapFor(
    caps: DriverCapabilities,
    fallback: NativeTapMode,
): NativeTapMode = when (this) {
    NativeTapMode.Disabled -> NativeTapMode.Disabled
    NativeTapMode.DriverTouch -> when {
        caps.supportsKernelTouch -> NativeTapMode.DriverTouch
        caps.supportsWriteTouch -> NativeTapMode.WriteTouch
        else -> fallback
    }
    NativeTapMode.WriteTouch -> when {
        caps.supportsWriteTouch -> NativeTapMode.WriteTouch
        caps.supportsKernelTouch -> NativeTapMode.DriverTouch
        else -> fallback
    }
}

enum class NativeRenderEngine(val label: String, val configValue: String) {
    OpenGL("OpenGL", "opengl"),
    Vulkan("Vulkan", "vulkan"),
    CPU("CPU", "cpu")
}

enum class NativeTwtGyroMethod(
    val value: Int,
    val label: String,
    val detail: String,
) {
    Tracepoint(0, "Tracepoint", "内核事件点"),
    Uprobe(1, "Uprobe", "用户态探针");

    companion object {
        fun fromValue(raw: Int): NativeTwtGyroMethod =
            values().firstOrNull { it.value == raw } ?: Uprobe
    }
}

object NativeConfigStore {
    private const val PREFS = "titan_native_config"
    private const val RENDERER_VULKAN_OPT_IN = "rendererVulkanOptInAfterOpenGlDefault"
    private const val DRIVER_KIND_EXPLICIT = "driverKindExplicitV2"

    fun load(context: Context): NativeRuntimeConfig {
        val prefs = context.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
        val driverKind = if (prefs.getBoolean(DRIVER_KIND_EXPLICIT, false)) {
            prefs.enumValue("driverKind", NativeDriverKind.Paradise)
        } else {
            NativeDriverKind.Paradise
        }
        val config = NativeRuntimeConfig(
            backgroundMode = prefs.enumValue("backgroundMode", NativeBackgroundMode.NoBackground),
            recordingMode = prefs.enumValue("recordingMode", NativeRecordingMode.Protected),
            modelMode = prefs.enumValue("modelMode", NativeModelMode.Enabled),
            aimMoveMode = prefs.enumValue("aimMoveMode", NativeMoveMode.Gyro),
            recoilMoveMode = prefs.enumValue("recoilMoveMode", NativeMoveMode.Gyro),
            tapMode = prefs.enumValue("tapMode", NativeTapMode.Disabled),
            renderEngine = prefs.renderEngineValue(),
            driverKind = driverKind,
            twtGyroMethod = NativeTwtGyroMethod.fromValue(
                prefs.getInt("twtGyroMethod", NativeTwtGyroMethod.Uprobe.value),
            ),
        )
        return config.withAutomaticInputChannels()
    }

    fun save(context: Context, config: NativeRuntimeConfig) {
        val normalized = config.withAutomaticInputChannels()
        val prefs = context.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
        val explicitDriverKind = normalized.driverKind != NativeDriverKind.Unknown
        val editor = prefs.edit()
            .putString("backgroundMode", normalized.backgroundMode.name)
            .putString("recordingMode", normalized.recordingMode.name)
            .putString("modelMode", normalized.modelMode.name)
            .putString("aimMoveMode", normalized.aimMoveMode.name)
            .putString("recoilMoveMode", normalized.recoilMoveMode.name)
            .putString("tapMode", normalized.tapMode.name)
            .putString("renderEngine", normalized.renderEngine.name)
            .putInt("twtGyroMethod", normalized.twtGyroMethod.value)
            .putBoolean(RENDERER_VULKAN_OPT_IN, true)
        if (explicitDriverKind) {
            editor
                .putString("driverKind", normalized.driverKind.name)
                .putBoolean(DRIVER_KIND_EXPLICIT, true)
        } else {
            editor
                .remove("driverKind")
                .putBoolean(DRIVER_KIND_EXPLICIT, false)
        }
        if (!editor.commit()) {
            throw IllegalStateException("保存 APK Native 配置失败")
        }
    }

    private fun android.content.SharedPreferences.renderEngineValue(): NativeRenderEngine {
        val raw = getString("renderEngine", null) ?: return NativeRenderEngine.OpenGL
        val stored = enumValues<NativeRenderEngine>().firstOrNull { it.name == raw }
            ?: return NativeRenderEngine.OpenGL
        if (stored == NativeRenderEngine.Vulkan && !getBoolean(RENDERER_VULKAN_OPT_IN, false)) {
            edit()
                .putString("renderEngine", NativeRenderEngine.OpenGL.name)
                .putBoolean(RENDERER_VULKAN_OPT_IN, true)
                .apply()
            return NativeRenderEngine.OpenGL
        }
        return stored
    }

    private inline fun <reified T : Enum<T>> android.content.SharedPreferences.enumValue(
        key: String,
        default: T
    ): T {
        val raw = getString(key, null) ?: return default
        return enumValues<T>().firstOrNull { it.name == raw } ?: default
    }
}

object NativeWebRadarConfig {
    private const val PREFS = "titan_web_radar"

    fun loadEnabled(context: Context): Boolean =
        context.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
            .getBoolean("enabled", false)
}

enum class NativeDriverKind(val configValue: String, val displayName: String) {
    Unknown("", "未识别"),
    Paradise("paradise", "待添加"),
    Hook("hook", "待添加"),
    RtHookNoBuffer("rt_hook_no_buffer", "待添加"),
    TWT("twt", "待添加");

    companion object {
        fun fromConfigValue(raw: String?): NativeDriverKind {
            val value = raw?.lowercase()?.trim().orEmpty()
            return values().firstOrNull { it.configValue == value } ?: Unknown
        }

        fun fromConfigJson(root: JSONObject): NativeDriverKind {
            val native = root.optJSONObject("native") ?: return Unknown
            val driver = native.optJSONObject("driver") ?: return Unknown
            return fromConfigValue(driver.optString("kind", ""))
        }
    }
}

val NativeDriverKind.usesSystemTouchByDefault: Boolean
    get() = false

val NativeDriverKind.usesSystemGyroByDefault: Boolean
    get() = false

data class DriverCapabilities(
    val supportsKernelTouch: Boolean,
    val supportsWriteTouch: Boolean,
    val defaultTapMode: NativeTapMode,
    val recommendation: String,
) {
    companion object {
        fun of(kind: NativeDriverKind): DriverCapabilities = when (kind) {
            NativeDriverKind.Paradise -> DriverCapabilities(
                supportsKernelTouch = true,
                supportsWriteTouch = false,
                defaultTapMode = NativeTapMode.DriverTouch,
                recommendation = "待添加：驱动培养株尚未接入。",
            )
            NativeDriverKind.Hook -> DriverCapabilities(
                supportsKernelTouch = true,
                supportsWriteTouch = false,
                defaultTapMode = NativeTapMode.DriverTouch,
                recommendation = "待添加：驱动培养株尚未接入。",
            )
            NativeDriverKind.RtHookNoBuffer -> DriverCapabilities(
                supportsKernelTouch = false,
                supportsWriteTouch = false,
                defaultTapMode = NativeTapMode.Disabled,
                recommendation = "待添加：驱动培养株尚未接入。",
            )
            NativeDriverKind.TWT -> DriverCapabilities(
                supportsKernelTouch = true,
                supportsWriteTouch = false,
                defaultTapMode = NativeTapMode.DriverTouch,
                recommendation = "待添加：驱动培养株尚未接入。",
            )
            NativeDriverKind.Unknown -> DriverCapabilities(
                supportsKernelTouch = false,
                supportsWriteTouch = false,
                defaultTapMode = NativeTapMode.Disabled,
                recommendation = "驱动培养株待添加，当前没有可用驱动。",
            )
        }
    }
}

object NativeDriverProbe {
    suspend fun detectCurrent(): NativeDriverKind = try {
        val result = com.wbc.kernel.util.ShellUtils.execRoot(
            "cat ${com.wbc.kernel.util.ShellUtils.NATIVE_CONFIG_PATH} 2>/dev/null"
        )
        if (result.exitCode != 0 || result.stdout.isBlank()) {
            NativeDriverKind.Unknown
        } else {
            val root = runCatching { JSONObject(result.stdout) }.getOrNull()
                ?: return NativeDriverKind.Unknown
            NativeDriverKind.fromConfigJson(root)
        }
    } catch (cancelled: CancellationException) {
        throw cancelled
    } catch (_: Throwable) {
        NativeDriverKind.Unknown
    }
}
