package com.wbc.kernel.ui.screen

import android.app.ActivityManager
import android.content.ClipData
import android.content.ClipboardManager
import android.content.Context
import android.content.Intent
import android.net.Uri
import android.os.Build
import android.provider.OpenableColumns
import android.widget.Toast
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.animation.AnimatedVisibility
import androidx.compose.animation.AnimatedContent
import androidx.compose.animation.Crossfade
import androidx.compose.animation.expandVertically
import androidx.compose.animation.fadeIn
import androidx.compose.animation.fadeOut
import androidx.compose.animation.scaleIn
import androidx.compose.animation.scaleOut
import androidx.compose.animation.shrinkVertically
import androidx.compose.animation.slideInHorizontally
import androidx.compose.animation.slideOutHorizontally
import androidx.compose.animation.togetherWith
import androidx.compose.foundation.text.BasicTextField
import androidx.compose.foundation.text.KeyboardActions
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.SideEffect
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.input.ImeAction
import androidx.compose.ui.text.input.KeyboardType
import com.wbc.kernel.BuildConfig
import com.wbc.kernel.config.DriverCapabilities
import com.wbc.kernel.config.NativeBackgroundMode
import com.wbc.kernel.config.NativeConfigStore
import com.wbc.kernel.config.NativeDriverKind
import com.wbc.kernel.config.NativeDriverProbe
import com.wbc.kernel.config.NativeModelMode
import com.wbc.kernel.config.NativeRenderEngine
import com.wbc.kernel.config.NativeRuntimeConfig
import com.wbc.kernel.config.NativeRecordingMode
import com.wbc.kernel.ui.components.QqAvatarPickerDialog
import com.wbc.kernel.ui.components.CellShapes
import com.wbc.kernel.ui.components.WorkbenchActionRow
import com.wbc.kernel.ui.components.WorkbenchPanel
import com.wbc.kernel.ui.components.WorkbenchStatusBadge
import com.wbc.kernel.ui.components.WorkbenchDashboardLayout
import com.wbc.kernel.ui.theme.WbcWorkbenchTokens
import com.wbc.kernel.ui.theme.ThemeStore
import com.wbc.kernel.util.KernelDetector
import com.wbc.kernel.util.KernelInfo
import com.wbc.kernel.util.RootShell
import com.kyant.backdrop.Backdrop
import java.util.Locale
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.ui.draw.scale
import androidx.compose.foundation.interaction.collectIsPressedAsState
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.animation.animateColorAsState
import androidx.compose.animation.core.Animatable
import androidx.compose.animation.core.FastOutSlowInEasing
import androidx.compose.animation.core.LinearEasing
import androidx.compose.animation.core.RepeatMode
import androidx.compose.animation.core.animateDpAsState
import androidx.compose.animation.core.animateFloat
import androidx.compose.animation.core.spring
import androidx.compose.animation.core.animateFloatAsState
import androidx.compose.animation.core.infiniteRepeatable
import androidx.compose.animation.core.rememberInfiniteTransition
import androidx.compose.animation.core.tween
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.navigationBarsPadding
import androidx.compose.foundation.layout.offset
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.statusBarsPadding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.LazyRow
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.selection.selectable
import androidx.compose.foundation.selection.selectableGroup
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.shadow
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.res.imageResource
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.rotate
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import com.wbc.kernel.R
import androidx.compose.ui.tooling.preview.Preview
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.IntOffset
import androidx.compose.ui.unit.IntSize
import androidx.compose.ui.unit.sp
import androidx.compose.ui.window.Dialog
import android.content.res.Configuration
import androidx.compose.ui.platform.LocalConfiguration
import androidx.compose.ui.hapticfeedback.HapticFeedbackType
import androidx.compose.ui.platform.LocalHapticFeedback
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.layout.onSizeChanged
import androidx.compose.ui.platform.LocalView
import androidx.compose.ui.window.DialogWindowProvider
import com.kyant.backdrop.backdrops.layerBackdrop
import com.kyant.backdrop.backdrops.rememberLayerBackdrop
import com.wbc.kernel.util.ShellUtils
import com.wbc.kernel.update.RemoteUpdateCheckResult
import com.wbc.kernel.update.RemoteUpdateInfo
import com.wbc.kernel.update.RemoteUpdateInstaller
import com.wbc.kernel.update.RemoteUpdateProgress
import com.wbc.kernel.update.RemoteUpdateRepository
import java.io.File
import kotlin.math.roundToInt
import kotlin.random.Random
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext

private val PageBg: Color get() = ThemeStore.pageBg
private val TextPrimary: Color get() = ThemeStore.textPrimary
private val TextSecondary: Color get() = ThemeStore.textSecondary
private val DividerColor: Color get() = ThemeStore.divider
private val CardBorder: Color get() = ThemeStore.cardBorder
private val HomeBlue: Color get() = ThemeStore.accent
private val ReadyGreen: Color get() = WbcWorkbenchTokens.Success
private val DriverFlashTint: Color get() = WbcWorkbenchTokens.Accent
private val DriverLibraryIconBg: Color get() = ThemeStore.tile(DriverFlashTint)
private const val PageHeaderFadeMillis = 180
// Legacy cloud storage types remain private for migration compatibility; the cloud tab is no longer exposed.
private data class CloudConfigSlot(
    val index: Int,
    val name: String,
    val fileName: String?,
    val filePath: String?,
    val shareCode: String?,
)

private object CloudConfigStore {
    private const val PREFS = "titan_cloud_config"
    private const val SLOT_COUNT = 5

    fun loadConfigs(context: Context): List<CloudConfigSlot> {
        val prefs = context.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
        return List(SLOT_COUNT) { index ->
            CloudConfigSlot(
                index = index,
                name = prefs.getString("name_$index", null) ?: "配方舱-${index + 1}",
                fileName = prefs.getString("fileName_$index", null),
                filePath = prefs.getString("filePath_$index", null),
                shareCode = prefs.getString("shareCode_$index", null),
            )
        }
    }

    fun rename(context: Context, slot: CloudConfigSlot, name: String): List<CloudConfigSlot> {
        context.getSharedPreferences(PREFS, Context.MODE_PRIVATE).edit()
            .putString("name_${slot.index}", name.ifBlank { "配方舱-${slot.index + 1}" })
            .apply()
        return loadConfigs(context)
    }

    fun delete(context: Context, slot: CloudConfigSlot): List<CloudConfigSlot> {
        slot.filePath?.let { File(it).delete() }
        context.getSharedPreferences(PREFS, Context.MODE_PRIVATE).edit()
            .remove("fileName_${slot.index}")
            .remove("filePath_${slot.index}")
            .remove("shareCode_${slot.index}")
            .apply()
        return loadConfigs(context)
    }

    fun saveUploadedFile(context: Context, slot: CloudConfigSlot, uri: Uri): List<CloudConfigSlot> {
        val expectedName = "cloud-slot-${slot.index + 1}.json"
        val dir = File(context.filesDir, "cloud_configs").apply { mkdirs() }
        val target = File(dir, "slot_${slot.index + 1}.JSON")
        context.contentResolver.openInputStream(uri)?.use { input -> target.outputStream().use(input::copyTo) }
        context.getSharedPreferences(PREFS, Context.MODE_PRIVATE).edit()
            .putString("fileName_${slot.index}", expectedName)
            .putString("filePath_${slot.index}", target.absolutePath)
            .apply()
        return loadConfigs(context)
    }

    fun importToLocal(context: Context, slot: CloudConfigSlot): String? = slot.filePath

    suspend fun exportToRoot(slot: CloudConfigSlot): String? = slot.filePath

    fun importByShareCode(context: Context, shareCode: String): String? =
        loadConfigs(context).firstOrNull { it.shareCode == shareCode.trim().uppercase() }?.filePath
}

private object WebRadarStateStore {
    private const val PREFS = "titan_web_radar"
    private const val DEFAULT_URL = "http://45.207.218.204"

    fun loadEnabled(context: Context): Boolean =
        context.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
            .getBoolean("enabled", false)

    fun loadRoomNumber(context: Context): String =
        context.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
            .getString("roomNumber", null)
            ?.takeIf { it.length == 6 && it.all(Char::isDigit) }
            ?: generateRadarRoomNumber().also { saveRoomNumber(context, it) }

    fun radarUrl(context: Context): String =
        context.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
            .getString("url", DEFAULT_URL)
            ?.let { normalizeRadarUrl(it) }
            ?: DEFAULT_URL

    private fun normalizeRadarUrl(raw: String): String {
        val value = raw.trim()
        val hostOnly = value
            .removePrefix("https://")
            .removePrefix("http://")
            .trim('/')
            .lowercase()
        if (
            value.isBlank() ||
            hostOnly == "titan-radar.local" ||
            hostOnly == "45.192.108.9:3000" ||
            hostOnly == "23.141.84.42:3000"
        ) return DEFAULT_URL
        if (value.startsWith("http://") || value.startsWith("https://")) return value
        return "http://$value"
    }

    fun saveEnabled(context: Context, enabled: Boolean) {
        context.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
            .edit()
            .putBoolean("enabled", enabled)
            .apply()
    }

    fun saveRoomNumber(context: Context, roomNumber: String) {
        context.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
            .edit()
            .putString("roomNumber", roomNumber)
            .apply()
    }
}

@Composable
fun DopamineScreen(
    onLaunchTerminal: (TerminalLaunch) -> Unit = {},
    onLaunchDriverFlash: () -> Unit = {},
    onLaunchConfigManager: () -> Unit = {},
) {
    val context = LocalContext.current
    val app = context.applicationContext as? com.wbc.kernel.TitanApplication
    val settingsStore = app?.settingsStore
    val avatarStore = app?.qqAvatarStore
    val selectedAvatarPath by (avatarStore?.selectedAvatarPath
        ?: kotlinx.coroutines.flow.MutableStateFlow<String?>(null)).collectAsState()
    val suPath by (settingsStore?.suPath
        ?: kotlinx.coroutines.flow.MutableStateFlow(com.wbc.kernel.util.SettingsStore.DEFAULT_SU_PATH))
        .collectAsState()
    var selectedTab by rememberSaveable { mutableStateOf(HomeTab.Home) }
    var showDriverDialog by remember { mutableStateOf(false) }
    var showConfigDialog by remember { mutableStateOf(false) }
    var pendingExport by remember { mutableStateOf<DriverEntry?>(null) }
    var exportState by remember { mutableStateOf<HomeManualExportState>(HomeManualExportState.Idle) }
    var nativeConfig by remember { mutableStateOf(NativeConfigStore.load(context)) }
    var showAvatarPicker by remember { mutableStateOf(false) }
    var showPreLaunchCheck by remember { mutableStateOf(false) }
    val scope = rememberCoroutineScope()
    val pageBackdrop = rememberLayerBackdrop()
    val cardBackdrop = rememberLayerBackdrop()
    val density = LocalDensity.current
    var dockHeight by remember { mutableStateOf(64.dp) }
    val dockClearance = dockHeight + 32.dp

    val isLandscape =
        LocalConfiguration.current.orientation == Configuration.ORIENTATION_LANDSCAPE
    val homeLogoBitmap = ImageBitmap.imageResource(R.drawable.titan_icon)
    // 用户中心与头像兜底统一使用白细胞品牌图。
    val appIconBitmap = homeLogoBitmap
    val appIcon: @Composable (size: androidx.compose.ui.unit.Dp, corner: androidx.compose.ui.unit.Dp) -> Unit =
        { size, _ ->
            Image(
                bitmap = appIconBitmap,
                contentDescription = null,
                modifier = Modifier
                    .size(size)
                    .clip(CellShapes.icon)
            )
    }
    LaunchedEffect(avatarStore, selectedAvatarPath) {
        avatarStore?.syncSelectedAvatarToNative()
    }
    val controlCard: @Composable (modifier: Modifier) -> Unit = { cardModifier ->
        CellControlDeck(
            backdrop = cardBackdrop,
            modifier = cardModifier,
            config = nativeConfig,
            onStart = {
                showPreLaunchCheck = true
            },
            onConfig = { showConfigDialog = true },
            onDriverFlash = {
                if (BuildConfig.BUNDLED_DRIVERS) showDriverDialog = true
            },
            onTutorial = {
                Toast.makeText(context, "教程尚未配置", Toast.LENGTH_SHORT).show()
            },
        )
    }
    Box(
        modifier = Modifier
            .fillMaxSize()
            .statusBarsPadding()
            .navigationBarsPadding()
    ) {
        Box(
            modifier = Modifier
                .fillMaxSize()
                .layerBackdrop(cardBackdrop),
        ) {
            Box(Modifier.fillMaxSize().background(PageBg))
        }
        Box(modifier = Modifier.fillMaxSize()) {
            Crossfade(
                targetState = selectedTab,
                modifier = Modifier
                    .fillMaxSize()
                    .layerBackdrop(pageBackdrop),
                animationSpec = tween(160, easing = FastOutSlowInEasing),
                label = "home-tab-content",
            ) { tab ->
                when (tab) {
                    HomeTab.Home -> {
                        WorkbenchDashboardLayout(
                            bottomClearance = dockClearance,
                            header = { compact -> HomeBioHeader(bitmap = homeLogoBitmap, compact = compact) },
                            primary = { controlCard(Modifier.fillMaxWidth()) },
                            secondary = {
                                HomeWebRadarCard(backdrop = cardBackdrop, modifier = Modifier.fillMaxWidth())
                            },
                        )
                    }
                    HomeTab.User -> {
                        UserProfileScreen(
                            bitmap = appIconBitmap,
                            suPath = suPath,
                            isLandscape = isLandscape,
                            bottomClearance = dockClearance,
                            onSaveSuPath = { settingsStore?.setSuPath(it) },
                            onOpenConfigManager = onLaunchConfigManager,
                            modifier = Modifier
                                .fillMaxSize()
                                .padding(horizontal = if (isLandscape) 28.dp else 22.dp),
                        )
                    }
                }
            }

            HomeBar(
                backdrop = pageBackdrop,
                selectedTab = selectedTab,
                onTabSelected = { selectedTab = it },
                modifier = Modifier
                    .align(Alignment.BottomCenter)
                    .padding(bottom = 16.dp)
                    .onSizeChanged { dockHeight = with(density) { it.height.toDp() } }
            )
        }
    }

    if (showPreLaunchCheck) {
        PreLaunchCheckDialog(
            suPath = suPath,
            onDismiss = { showPreLaunchCheck = false },
            onSelectDriver = {
                showPreLaunchCheck = false
                onLaunchDriverFlash()
            },
            onLaunch = { detectedKind ->
                showPreLaunchCheck = false
                val latestConfig = NativeConfigStore.load(context)
                // 只更新驱动并做不兼容通道重映射，保留用户已保存的 aim/recoil/tap 与其它偏好。
                val launchConfig = latestConfig.copy(driverKind = detectedKind)
                    .withAutomaticInputChannels()
                // 偏好与 root JSON 在 Terminal 准备阶段统一提交；失败时不会留下半套配置。
                onLaunchTerminal(TerminalLaunch.titanExecutable(launchConfig))
            },
        )
    }

    if (BuildConfig.BUNDLED_DRIVERS && showDriverDialog) {
        WbcDriverFlashSheet(
            onDismiss = { showDriverDialog = false },
            onPick = { launch ->
                showDriverDialog = false
                onLaunchTerminal(launch)
            },
            onManualExport = { entry ->
                showDriverDialog = false
                pendingExport = entry
                exportState = HomeManualExportState.Idle
            }
        )
    }

    pendingExport?.let { entry ->
        HomeManualExportDialog(
            entry = entry,
            state = exportState,
            onDismiss = { pendingExport = null },
            onExport = {
                val export = entry.manualExport ?: return@HomeManualExportDialog
                exportState = HomeManualExportState.Working
                scope.launch {
                    exportState = try {
                        val path = ShellUtils.exportDriverAssets(
                            context = context,
                            assetFolder = export.folder,
                            files = export.files,
                            targetName = export.targetName
                        )
                        val selected = ShellUtils.selectNativeDriver(context, entry.driverKind)
                        nativeConfig = selected
                        HomeManualExportState.Done(path)
                    } catch (cancelled: CancellationException) {
                        throw cancelled
                    } catch (e: Exception) {
                        HomeManualExportState.Failed(e.message ?: "驱动样本释放失败")
                    }
                }
            }
        )
    }

    if (showConfigDialog) {
        WbcRuntimeConfigSheet(
            config = nativeConfig,
            onDismiss = { showConfigDialog = false },
            onSave = { config ->
                val saved = ShellUtils.saveTitanNativeConfig(context, config)
                nativeConfig = saved
                showConfigDialog = false
                ShellUtils.NATIVE_CONFIG_PATH
            }
        )
    }

    AnimatedVisibility(
        visible = showAvatarPicker,
        enter = fadeIn() + slideInHorizontally(initialOffsetX = { it / 2 }),
        exit = fadeOut() + slideOutHorizontally(targetOffsetX = { it / 2 }),
    ) {
        avatarStore?.let {
            QqAvatarPickerDialog(
                store = it,
                fallbackBitmap = appIconBitmap,
                allowCustomUpload = true,
                onDismiss = { showAvatarPicker = false },
            )
        }
    }
}

private sealed interface HomeManualExportState {
    data object Idle : HomeManualExportState
    data object Working : HomeManualExportState
    data class Done(val path: String) : HomeManualExportState
    data class Failed(val message: String) : HomeManualExportState
}

private sealed interface RemoteUpdateUiState {
    data object Checking : RemoteUpdateUiState
    data class NoUpdate(val message: String) : RemoteUpdateUiState
    data class Available(val info: RemoteUpdateInfo) : RemoteUpdateUiState
    data class Downloading(val info: RemoteUpdateInfo, val progress: RemoteUpdateProgress) : RemoteUpdateUiState
    data class Downloaded(val info: RemoteUpdateInfo, val apk: File) : RemoteUpdateUiState
    data class Failed(val message: String) : RemoteUpdateUiState
}

@Composable
internal fun RemoteUpdateDialog(
    onDismiss: () -> Unit,
    initialInfo: RemoteUpdateInfo? = null,
) {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    var visible by remember { mutableStateOf(false) }
    var state by remember {
        mutableStateOf<RemoteUpdateUiState>(
            if (initialInfo != null) RemoteUpdateUiState.Available(initialInfo)
            else RemoteUpdateUiState.Checking
        )
    }

    fun checkUpdate() {
        state = RemoteUpdateUiState.Checking
        scope.launch {
            state = when (val result = RemoteUpdateRepository.checkForUpdate()) {
                is RemoteUpdateCheckResult.Available -> RemoteUpdateUiState.Available(result.info)
                is RemoteUpdateCheckResult.NoUpdate -> RemoteUpdateUiState.NoUpdate(result.message)
                is RemoteUpdateCheckResult.Failed -> RemoteUpdateUiState.Failed(result.message)
            }
        }
    }

    fun close() {
        scope.launch {
            visible = false
            delay(170)
            onDismiss()
        }
    }

    fun install(apk: File) {
        if (!RemoteUpdateInstaller.canRequestPackageInstalls(context)) {
            RemoteUpdateInstaller.openInstallPermissionSettings(context)
            return
        }
        runCatching {
            RemoteUpdateInstaller.installApk(context, apk)
        }.onFailure {
            state = RemoteUpdateUiState.Failed("部署通道无法开启：${it.message ?: "系统未找到安装程序"}")
        }
    }

    fun download(info: RemoteUpdateInfo) {
        state = RemoteUpdateUiState.Downloading(info, RemoteUpdateProgress("正在准备细胞载体"))
        scope.launch {
            val result = runCatching {
                RemoteUpdateRepository.downloadApk(context, info) { progress ->
                    withContext(Dispatchers.Main) {
                        state = RemoteUpdateUiState.Downloading(info, progress)
                    }
                }
            }
            result.onSuccess { apk ->
                state = RemoteUpdateUiState.Downloaded(info, apk)
                if (RemoteUpdateInstaller.canRequestPackageInstalls(context)) {
                    install(apk)
                }
            }.onFailure {
                state = RemoteUpdateUiState.Failed(it.message ?: "细胞载体获取失败")
            }
        }
    }

    // 启动时若已预检到新版本，直接展示；否则对话框打开后立即检查。
    LaunchedEffect(Unit) {
        visible = true
        if (initialInfo == null) checkUpdate()
    }

    val info = when (val s = state) {
        is RemoteUpdateUiState.Available -> s.info
        is RemoteUpdateUiState.Downloading -> s.info
        is RemoteUpdateUiState.Downloaded -> s.info
        else -> null
    }
    val progress = (state as? RemoteUpdateUiState.Downloading)?.progress
    val progressFraction = progress?.let {
        if (it.totalBytes > 0L) (it.downloadedBytes.toFloat() / it.totalBytes.toFloat()).coerceIn(0f, 1f) else null
    }
    val primaryText = when (val s = state) {
        RemoteUpdateUiState.Checking -> "扫描版本"
        is RemoteUpdateUiState.NoUpdate -> "再次扫描"
        is RemoteUpdateUiState.Available -> "获取载体"
        is RemoteUpdateUiState.Downloading -> "载体传输中"
        is RemoteUpdateUiState.Downloaded -> if (RemoteUpdateInstaller.canRequestPackageInstalls(context)) "部署载体" else "开放部署权限"
        is RemoteUpdateUiState.Failed -> "重建链路"
    }
    val primaryEnabled = state !is RemoteUpdateUiState.Checking && state !is RemoteUpdateUiState.Downloading

    Dialog(onDismissRequest = { close() }) {
        AnimatedVisibility(
            visible = visible,
            enter = fadeIn(animationSpec = tween(180, easing = FastOutSlowInEasing)) +
                scaleIn(initialScale = 0.965f, animationSpec = tween(200, easing = FastOutSlowInEasing)),
            exit = fadeOut(animationSpec = tween(150, easing = FastOutSlowInEasing)) +
                scaleOut(targetScale = 0.985f, animationSpec = tween(160, easing = FastOutSlowInEasing)),
        ) {
            Column(
                modifier = Modifier
                    .fillMaxWidth()
                    .shadow(26.dp, CellShapes.panel(30.dp))
                    .clip(CellShapes.panel(30.dp))
                    .background(ThemeStore.cardSurface)
                    .border(1.dp, Color(0x33FFFFFF), CellShapes.panel(30.dp))
                    .padding(20.dp),
            ) {
                Text("细胞载体升级", color = TextPrimary, fontSize = 18.sp, fontWeight = FontWeight.ExtraBold)
                Spacer(Modifier.height(6.dp))
                Text(
                    "本机培养版本：${BuildConfig.VERSION_NAME} (${BuildConfig.VERSION_CODE})",
                    color = TextSecondary,
                    fontSize = 12.sp,
                    maxLines = 1,
                    overflow = TextOverflow.Ellipsis,
                )
                Spacer(Modifier.height(16.dp))
                when (val s = state) {
                    RemoteUpdateUiState.Checking -> {
                        Text("正在扫描远端细胞载体…", color = TextPrimary, fontSize = 14.sp, fontWeight = FontWeight.Bold)
                        Spacer(Modifier.height(10.dp))
                        UpdateProgressBar(fraction = null)
                    }
                    is RemoteUpdateUiState.NoUpdate -> {
                        Text(s.message, color = TextPrimary, fontSize = 14.sp, fontWeight = FontWeight.Bold)
                        Spacer(Modifier.height(6.dp))
                        Text("主培养源暂无新载体，兼容链路将继续扫描备用发布源。", color = TextSecondary, fontSize = 12.sp)
                    }
                    is RemoteUpdateUiState.Available -> {
                        UpdateInfoBlock(s.info)
                    }
                    is RemoteUpdateUiState.Downloading -> {
                        UpdateInfoBlock(s.info)
                        Spacer(Modifier.height(14.dp))
                        Text(s.progress.phase, color = TextPrimary, fontSize = 13.sp, fontWeight = FontWeight.Bold)
                        Spacer(Modifier.height(8.dp))
                        UpdateProgressBar(fraction = progressFraction)
                        Spacer(Modifier.height(6.dp))
                        Text(
                            "${formatBytes(s.progress.downloadedBytes)} / ${formatBytes(s.progress.totalBytes)}",
                            color = TextSecondary,
                            fontSize = 12.sp,
                        )
                    }
                    is RemoteUpdateUiState.Downloaded -> {
                        UpdateInfoBlock(s.info)
                        Spacer(Modifier.height(12.dp))
                        Text(
                            "升级载体已就绪：${s.apk.name} · ${formatBytes(s.apk.length())}",
                            color = ReadyGreen,
                            fontSize = 12.sp,
                            fontWeight = FontWeight.Bold,
                        )
                        if (!RemoteUpdateInstaller.canRequestPackageInstalls(context)) {
                            Spacer(Modifier.height(6.dp))
                            Text("系统需要先开放白细胞载体部署权限。", color = TextSecondary, fontSize = 12.sp)
                        }
                    }
                    is RemoteUpdateUiState.Failed -> {
                        Text("升级链路中断", color = WbcWorkbenchTokens.Danger, fontSize = 14.sp, fontWeight = FontWeight.Bold)
                        Spacer(Modifier.height(6.dp))
                        Text(s.message, color = TextSecondary, fontSize = 12.sp, lineHeight = 18.sp)
                    }
                }
                Spacer(Modifier.height(20.dp))
                Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                    DialogPill(
                        modifier = Modifier.weight(1f),
                        text = "收束窗口",
                        textColor = TextSecondary,
                        fill = ThemeStore.chipFill,
                        onClick = { close() },
                    )
                    DialogPill(
                        modifier = Modifier.weight(1f),
                        text = primaryText,
                        textColor = Color.White,
                        fill = HomeBlue,
                        enabled = primaryEnabled,
                        onClick = {
                            when (val s = state) {
                                is RemoteUpdateUiState.Available -> download(s.info)
                                is RemoteUpdateUiState.Downloaded -> install(s.apk)
                                else -> checkUpdate()
                            }
                        },
                    )
                }
            }
        }
    }
}

@Composable
private fun UpdateInfoBlock(info: RemoteUpdateInfo) {
    Text(
        info.title?.trim()?.takeIf { it.isNotEmpty() } ?: "发现新培养版本",
        color = TextPrimary,
        fontSize = 15.sp,
        fontWeight = FontWeight.ExtraBold,
    )
    Spacer(Modifier.height(6.dp))
    Text(
        "远端版本：${info.displayVersion}",
        color = TextSecondary,
        fontSize = 12.sp,
        maxLines = 1,
        overflow = TextOverflow.Ellipsis,
    )
    info.apkSize?.takeIf { it > 0L }?.let {
        Spacer(Modifier.height(4.dp))
        Text("载体体积：${formatBytes(it)}", color = TextSecondary, fontSize = 12.sp)
    }
    info.apkSha256?.takeIf { it.isNotBlank() }?.let {
        Spacer(Modifier.height(4.dp))
        Text("SHA-256 活性校验已启用", color = TextSecondary, fontSize = 12.sp)
    }
    info.changelog?.trim()?.takeIf { it.isNotEmpty() }?.let {
        Spacer(Modifier.height(12.dp))
        Text(
            it,
            color = TextSecondary,
            fontSize = 12.sp,
            lineHeight = 18.sp,
            maxLines = 7,
            overflow = TextOverflow.Ellipsis,
        )
    }
}

@Composable
private fun UpdateProgressBar(fraction: Float?) {
    Box(
        modifier = Modifier
            .fillMaxWidth()
            .height(8.dp)
            .clip(CellShapes.control(16.dp))
            .background(ThemeStore.chipFill),
    ) {
        val width = fraction ?: 0.34f
        Box(
            modifier = Modifier
                .fillMaxHeight()
                .fillMaxWidth(width.coerceIn(0.08f, 1f))
                .clip(CellShapes.control(12.dp))
                .background(HomeBlue),
        )
    }
}

private enum class CheckState { Checking, Pass, Warn, Fail }

private data class PreLaunchItem(
    val label: String,
    val state: CheckState,
    val detail: String,
)

@Composable
private fun PreLaunchCheckDialog(
    suPath: String,
    onDismiss: () -> Unit,
    onSelectDriver: () -> Unit,
    onLaunch: (NativeDriverKind) -> Unit,
) {
    val context = LocalContext.current
    var rootItem by remember { mutableStateOf(PreLaunchItem("Root 通道", CheckState.Checking, "正在建立 Root 链路…")) }
    var binItem by remember { mutableStateOf(PreLaunchItem("核心载体", CheckState.Checking, "正在校验细胞核心…")) }
    var configItem by remember { mutableStateOf(PreLaunchItem("运行配方", CheckState.Checking, "正在采集配方…")) }
    var detectedLaunchKind by remember { mutableStateOf(NativeDriverKind.Unknown) }
    var missingDriverKind by remember { mutableStateOf(false) }

    LaunchedEffect(suPath) {
        binItem = withContext(Dispatchers.IO) {
            val ok = runCatching {
                context.assets.open(ShellUtils.TITAN_ASSET_PATH).use { it.read() }
                true
            }.getOrDefault(false)
            if (ok) PreLaunchItem("核心载体", CheckState.Pass, "载体完整，可进入激活流程")
            else PreLaunchItem("核心载体", CheckState.Fail, "载体缺失：${ShellUtils.TITAN_ASSET_PATH}")
        }
        configItem = runCatching {
            val config = NativeConfigStore.load(context)
            val kind = if (config.driverKind != NativeDriverKind.Unknown) {
                config.driverKind
            } else {
                NativeDriverProbe.detectCurrent()
            }
            detectedLaunchKind = kind
            missingDriverKind = kind == NativeDriverKind.Unknown
            if (missingDriverKind) {
                PreLaunchItem(
                    "运行配方", CheckState.Fail,
                    if (BuildConfig.BUNDLED_DRIVERS) "尚未接种驱动培养株；请先进入培养株库"
                    else ShellUtils.DRIVER_INSTALLERS_UNAVAILABLE,
                )
            } else {
                PreLaunchItem("运行配方", CheckState.Pass, "${kind.displayName} 培养株已接入，激活时写入唯一 JSON")
            }
        }.getOrElse {
            missingDriverKind = true
            PreLaunchItem("运行配方", CheckState.Warn, "配方采集失败，将使用基础培养参数")
        }
        val r = RootShell.checkRoot()
        rootItem = if (r.exitCode == 0 && r.stdout.trim() == "0") {
            PreLaunchItem("Root 通道", CheckState.Pass, "高权限链路已接通 (uid=0)")
        } else if (r.exitCode == 0) {
            PreLaunchItem("Root 通道", CheckState.Warn, "链路有响应，但 uid=${r.stdout.trim().ifBlank { "?" }}")
        } else {
            PreLaunchItem("Root 通道", CheckState.Fail, r.stderr.ifBlank { "链路未接通，请在 Root 管理器允许白细胞" })
        }
    }

    val items = listOf(rootItem, binItem, configItem)
    val checking = items.any { it.state == CheckState.Checking }
    val blocked = items.any { it.state == CheckState.Fail }

    Dialog(onDismissRequest = onDismiss) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .shadow(26.dp, CellShapes.panel(30.dp))
                .clip(CellShapes.panel(30.dp))
                .background(ThemeStore.cardSurface)
                .border(1.dp, Color(0x33FFFFFF), CellShapes.panel(30.dp))
                .padding(20.dp),
        ) {
            Text("核心活性预检", color = TextPrimary, fontSize = 18.sp, fontWeight = FontWeight.ExtraBold)
            Spacer(Modifier.height(4.dp))
            Text(
                "确认培养环境、核心载体与权限链路均可响应。",
                color = TextSecondary,
                fontSize = 12.sp,
            )
            Spacer(Modifier.height(16.dp))
            items.forEach { item ->
                PreLaunchCheckRow(item)
                Spacer(Modifier.height(10.dp))
            }
            Spacer(Modifier.height(8.dp))
            Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                DialogPill(
                    modifier = Modifier.weight(1f),
                    text = "返回实验台",
                    textColor = TextSecondary,
                    fill = ThemeStore.chipFill,
                    onClick = onDismiss,
                )
                DialogPill(
                    modifier = Modifier.weight(1f),
                    text = if (missingDriverKind) {
                        if (BuildConfig.BUNDLED_DRIVERS) "选择培养株" else "请先配置驱动"
                    } else if (blocked) "强制唤醒" else "唤醒核心",
                    textColor = Color.White,
                    fill = if (blocked) WbcWorkbenchTokens.AccentHover else HomeBlue,
                    enabled = !checking && (!missingDriverKind || BuildConfig.BUNDLED_DRIVERS),
                    onClick = {
                        if (missingDriverKind) onSelectDriver() else onLaunch(detectedLaunchKind)
                    },
                )
            }
        }
    }
}

@Composable
private fun PreLaunchCheckRow(item: PreLaunchItem) {
    val (dotColor, mark) = when (item.state) {
        CheckState.Checking -> TextSecondary to "…"
        CheckState.Pass -> ReadyGreen to "✓"
        CheckState.Warn -> WbcWorkbenchTokens.AccentHover to "!"
        CheckState.Fail -> WbcWorkbenchTokens.Danger to "✕"
    }
    Row(verticalAlignment = Alignment.CenterVertically) {
        Box(
            modifier = Modifier
                .size(22.dp)
                .clip(CircleShape)
                .background(dotColor.copy(alpha = 0.14f)),
            contentAlignment = Alignment.Center,
        ) {
            Text(mark, color = dotColor, fontSize = 13.sp, fontWeight = FontWeight.ExtraBold)
        }
        Spacer(Modifier.width(12.dp))
        Column(modifier = Modifier.weight(1f)) {
            Text(item.label, color = TextPrimary, fontSize = 14.sp, fontWeight = FontWeight.Bold)
            Spacer(Modifier.height(1.dp))
            Text(item.detail, color = TextSecondary, fontSize = 11.sp, maxLines = 2)
        }
    }
}

@Composable
private fun CellControlDeck(
    @Suppress("UNUSED_PARAMETER") backdrop: Backdrop,
    modifier: Modifier = Modifier,
    config: NativeRuntimeConfig,
    onStart: () -> Unit,
    onConfig: () -> Unit,
    onDriverFlash: () -> Unit,
    onTutorial: () -> Unit,
) {
    val route = automaticGyroRouteLabel(config.driverKind)
    Column(modifier = modifier) {
        Row(modifier = Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
            Column(modifier = Modifier.weight(1f)) {
                Text("核心控制", color = TextPrimary, fontSize = 16.sp, fontWeight = FontWeight.SemiBold)
                Spacer(Modifier.height(2.dp))
                Text("驱动、配置与运行状态", color = TextSecondary, fontSize = 11.sp)
            }
            WorkbenchStatusBadge(label = "READY", color = ReadyGreen)
        }
        Spacer(Modifier.height(10.dp))
        WorkbenchPanel(modifier = Modifier.fillMaxWidth()) {
            val launchSource = remember { MutableInteractionSource() }
            val launchPressed by launchSource.collectIsPressedAsState()
            val launchScale by animateFloatAsState(
                targetValue = if (launchPressed) 0.985f else 1f,
                animationSpec = tween(WbcWorkbenchTokens.MotionFastMillis),
                label = "core-launch-press",
            )
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .scale(launchScale)
                    .clip(CellShapes.panel())
                    .background(WbcWorkbenchTokens.Accent)
                    .border(1.dp, WbcWorkbenchTokens.AccentActive, CellShapes.panel())
                    .clickable(interactionSource = launchSource, indication = null, onClick = onStart)
                    .padding(horizontal = 16.dp, vertical = 16.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Box(
                    modifier = Modifier.size(44.dp).clip(CellShapes.icon).background(Color.White.copy(alpha = 0.14f)),
                    contentAlignment = Alignment.Center,
                ) { CoreLaunchIcon(Modifier.size(28.dp), Color.White) }
                Spacer(Modifier.width(14.dp))
                Column(modifier = Modifier.weight(1f)) {
                    Text("启动核心", color = Color.White, fontSize = 19.sp, fontWeight = FontWeight.SemiBold)
                    Spacer(Modifier.height(3.dp))
                    Text(
                        "${config.driverKind.displayName} · $route · ${config.renderEngine.label}",
                        color = Color.White.copy(alpha = 0.78f),
                        fontSize = 11.sp,
                        maxLines = 2,
                        overflow = TextOverflow.Ellipsis,
                    )
                }
                Text("→", color = Color.White, fontSize = 22.sp, fontWeight = FontWeight.Bold)
            }
            Spacer(Modifier.height(12.dp))
            WorkbenchActionRow(
                title = "运行配置",
                subtitle = "调整驱动通道、渲染与输入策略",
                icon = { RuntimeConfigIcon(Modifier.size(22.dp), HomeBlue) },
                onClick = onConfig,
            )
            if (BuildConfig.BUNDLED_DRIVERS) {
                Spacer(Modifier.height(8.dp))
                WorkbenchActionRow(
                    title = "驱动管理",
                    subtitle = "检测并管理驱动（待添加）",
                    icon = { DriverLibraryIcon(Modifier.size(22.dp), HomeBlue) },
                    onClick = onDriverFlash,
                )
            }
            Spacer(Modifier.height(8.dp))
            WorkbenchActionRow(
                title = "使用指南",
                subtitle = "查看启动与运行流程",
                icon = { TutorialGuideIcon(Modifier.size(22.dp), HomeBlue) },
                onClick = onTutorial,
            )
        }
    }
}
@Composable
private fun CellDashboardTile(
    title: String,
    subtitle: String,
    accent: Color,
    icon: @Composable () -> Unit,
    onClick: () -> Unit,
    modifier: Modifier = Modifier,
    primary: Boolean = false,
    compact: Boolean = false,
    artwork: ImageBitmap? = null,
) {
    val source = remember { MutableInteractionSource() }
    val pressed by source.collectIsPressedAsState()
    val scale by animateFloatAsState(
        targetValue = if (pressed) 0.965f else 1f,
        animationSpec = spring(stiffness = 620f, dampingRatio = 0.76f),
        label = "dashboard-tile-press",
    )
    val shape = if (primary) CellShapes.panel(24.dp) else CellShapes.reversePanel(16.dp)
    Box(
        modifier = modifier
            .scale(scale)
            .clip(shape)
            .background(
                if (primary) {
                    Brush.linearGradient(listOf(WbcWorkbenchTokens.Text, WbcWorkbenchTokens.Accent))
                } else {
                    Brush.linearGradient(listOf(Color.White.copy(alpha = 0.94f), accent.copy(alpha = 0.10f)))
                }
            )
            .border(1.dp, if (primary) ThemeStore.membrane.copy(alpha = 0.48f) else accent.copy(alpha = 0.26f), shape)
            .clickable(interactionSource = source, indication = null, onClick = onClick),
    ) {
        if (primary && artwork != null) {
            CoreLaunchArtwork(
                bitmap = artwork,
                modifier = Modifier
                    .align(Alignment.CenterEnd)
                    .size(152.dp)
                    .offset(x = 30.dp),
            )
        }
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(if (compact) 13.dp else 18.dp),
            verticalArrangement = Arrangement.SpaceBetween,
        ) {
            Box(
                modifier = Modifier
                    .size(if (compact) 34.dp else 42.dp)
                    .clip(CellShapes.icon)
                    .background(if (primary) Color.White.copy(alpha = 0.16f) else accent.copy(alpha = 0.13f)),
                contentAlignment = Alignment.Center,
            ) { icon() }
            Column(modifier = if (primary) Modifier.fillMaxWidth(0.72f) else Modifier.fillMaxWidth()) {
                Text(
                    title,
                    color = if (primary) Color.White else TextPrimary,
                    fontSize = if (compact) 14.sp else 18.sp,
                    fontWeight = FontWeight.ExtraBold,
                    maxLines = 1,
                )
                Spacer(Modifier.height(3.dp))
                Text(
                    subtitle,
                    color = if (primary) Color.White.copy(alpha = 0.72f) else TextSecondary,
                    fontSize = if (compact) 10.sp else 12.sp,
                    lineHeight = if (compact) 12.sp else 16.sp,
                    maxLines = if (compact) 1 else 2,
                    overflow = TextOverflow.Ellipsis,
                )
            }
        }
    }
}

@Composable
private fun CoreLaunchArtwork(bitmap: ImageBitmap, modifier: Modifier = Modifier) {
    val motion = rememberInfiniteTransition(label = "core-launch-artwork")
    val phase by motion.animateFloat(
        initialValue = 0f,
        targetValue = 1f,
        animationSpec = infiniteRepeatable(
            animation = tween(3200, easing = FastOutSlowInEasing),
            repeatMode = RepeatMode.Reverse,
        ),
        label = "core-launch-artwork-phase",
    )
    Image(
        bitmap = bitmap,
        contentDescription = null,
        modifier = modifier.graphicsLayer {
            alpha = 0.25f + phase * 0.06f
            scaleX = 0.98f + phase * 0.035f
            scaleY = 0.98f + phase * 0.035f
            rotationZ = -3f + phase * 1.5f
            translationX = phase * 5f
        },
    )
}

@Composable
private fun DeprecatedControlDeck(
    @Suppress("UNUSED_PARAMETER") backdrop: Backdrop,
    modifier: Modifier = Modifier,
    config: NativeRuntimeConfig,
    onStart: () -> Unit,
    onConfig: () -> Unit,
    onDriverFlash: () -> Unit,
    onTutorial: () -> Unit,
) {
    Column(
        modifier = modifier
            .padding(horizontal = 18.dp, vertical = 4.dp)
    ) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Box(
                modifier = Modifier
                    .size(11.dp)
                    .clip(CircleShape)
                    .background(ReadyGreen)
            )
            Spacer(Modifier.width(16.dp))
            Column {
                Text("设备活性在线", color = TextPrimary, fontSize = 18.sp, fontWeight = FontWeight.ExtraBold, letterSpacing = 0.sp)
                Spacer(Modifier.height(5.dp))
                Text("选择一条细胞操作轨道", color = TextSecondary, fontSize = 14.sp, letterSpacing = 0.sp)
            }
        }

        Spacer(Modifier.height(28.dp))
        SmoothCardReveal(order = 0, distance = 10.dp) {
            Box(
                modifier = Modifier
                    .fillMaxWidth()
                    .clip(CellShapes.reversePanel(16.dp))
                    .background(
                        Brush.horizontalGradient(
                            listOf(
                                HomeBlue.copy(alpha = 0.08f),
                                Color.Transparent,
                            )
                        )
                    )
                    .padding(vertical = 4.dp)
            ) {
                ActionRow(
                    title = "唤醒",
                    subtitle = "建立 Root 通道并运行白细胞",
                    iconBackground = ThemeStore.tile(HomeBlue),
                    icon = { CoreLaunchIcon(modifier = Modifier.size(23.dp), tint = Color(0xFF087FE4)) },
                    iconSize = 48.dp,
                    onClick = onStart,
                )
            }
            HorizontalDivider(
                modifier = Modifier.padding(start = 56.dp, top = 13.dp, bottom = 13.dp),
                thickness = 0.8.dp,
                color = DividerColor
            )
        }
        SmoothCardReveal(order = 1, distance = 10.dp) {
            val gyroRoute = automaticGyroRouteLabel(config.driverKind)
            val touchRoute = automaticTouchRouteLabel(config.driverKind)
            val activeSummary = "培养株:${config.driverKind.displayName} · 锁定/抑制链路:$gyroRoute · 扳机脉冲:$touchRoute · ${config.renderEngine.label} · ${config.recordingMode.label}" +
                if (config.backgroundMode == NativeBackgroundMode.Background) " · 后台驻留" else ""
            ActionRow(
                title = "运行配方培养皿",
                subtitle = "当前融合：$activeSummary",
                iconBackground = ThemeStore.surfaceVariant,
                icon = { RuntimeConfigIcon(modifier = Modifier.size(22.dp), tint = TextSecondary) },
                onClick = onConfig,
            )
            Row(
                modifier = Modifier.padding(start = 60.dp, top = 7.dp),
                horizontalArrangement = Arrangement.spacedBy(8.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Box(
                    modifier = Modifier
                        .clip(CellShapes.control(12.dp))
                        .background(HomeBlue.copy(alpha = 0.12f))
                        .padding(horizontal = 10.dp, vertical = 4.dp),
                ) {
                    Text(
                        "激活设置",
                        color = HomeBlue,
                        fontSize = 11.sp,
                        fontWeight = FontWeight.Bold,
                        maxLines = 1,
                        softWrap = false,
                        overflow = TextOverflow.Ellipsis,
                    )
                }
                Box(
                    modifier = Modifier
                        .clip(CellShapes.control(12.dp))
                        .background(TextSecondary.copy(alpha = 0.10f))
                        .padding(horizontal = 8.dp, vertical = 4.dp),
                ) {
                    Text(
                        config.renderEngine.label,
                        color = TextSecondary,
                        fontSize = 11.sp,
                        fontWeight = FontWeight.Bold,
                        maxLines = 1,
                        softWrap = false,
                        overflow = TextOverflow.Ellipsis,
                    )
                }
            }
            Text(
                "选择培养株后，输入路线会自动适配",
                modifier = Modifier.padding(start = 60.dp, top = 5.dp),
                color = TextSecondary,
                fontSize = 12.sp,
                letterSpacing = 0.sp
            )
            HorizontalDivider(
                modifier = Modifier.padding(start = 56.dp, top = 13.dp, bottom = 13.dp),
                thickness = 0.8.dp,
                color = DividerColor
            )
        }
        if (BuildConfig.BUNDLED_DRIVERS) {
            SmoothCardReveal(order = 2, distance = 10.dp) {
                ActionRow(
                    title = "培养株植入",
                    subtitle = "释放并植入驱动文件",
                    iconBackground = DriverLibraryIconBg,
                    icon = { DriverLibraryIcon(modifier = Modifier.size(23.dp), tint = DriverFlashTint) },
                    onClick = onDriverFlash
                )
                HorizontalDivider(
                    modifier = Modifier.padding(start = 56.dp, top = 13.dp, bottom = 13.dp),
                    thickness = 0.8.dp,
                    color = DividerColor
                )
            }
        }
        SmoothCardReveal(order = 3, distance = 10.dp) {
            ActionRow(
                title = "实验指南",
                subtitle = "查看细胞运行说明",
                iconBackground = ThemeStore.tile(HomeBlue),
                icon = { TutorialGuideIcon(modifier = Modifier.size(23.dp), tint = HomeBlue) },
                onClick = onTutorial
            )
        }
    }
}

@Composable
private fun SmoothFadeReveal(
    modifier: Modifier = Modifier,
    play: Boolean = true,
    content: @Composable () -> Unit,
) {
    var started by remember { mutableStateOf(!play) }
    LaunchedEffect(Unit) {
        started = true
    }
    val progress by animateFloatAsState(
        targetValue = if (started) 1f else 0f,
        animationSpec = tween(
            durationMillis = PageHeaderFadeMillis,
            easing = FastOutSlowInEasing,
        ),
        label = "smooth-header-fade",
    )
    Box(
        modifier = modifier.graphicsLayer {
            alpha = progress
        },
    ) {
        content()
    }
}

@Composable
private fun HomeBioHeader(bitmap: ImageBitmap, compact: Boolean) {
    Row(
        modifier = Modifier
            .widthIn(max = 1120.dp)
            .fillMaxWidth()
            .clip(CellShapes.panel())
            .background(WbcWorkbenchTokens.Surface)
            .border(1.dp, WbcWorkbenchTokens.Edge, CellShapes.panel())
            .padding(horizontal = 16.dp, vertical = if (compact) 11.dp else 14.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Image(
            bitmap = bitmap,
            contentDescription = null,
            modifier = Modifier.size(if (compact) 46.dp else 52.dp).clip(CellShapes.icon),
        )
        Spacer(Modifier.width(13.dp))
        Column(modifier = Modifier.weight(1f)) {
            Text("WBC 工作台", color = TextPrimary, fontSize = if (compact) 20.sp else 22.sp,
                fontWeight = FontWeight.SemiBold, maxLines = 1, overflow = TextOverflow.Ellipsis)
            Spacer(Modifier.height(3.dp))
            Text("设备环境与应用概览", color = TextSecondary, fontSize = 12.sp,
                maxLines = 1, overflow = TextOverflow.Ellipsis)
        }
    }
}
@Composable
private fun LoopingHomeLogoAssembly(
    bitmap: ImageBitmap,
    logoSize: androidx.compose.ui.unit.Dp,
) {
    val idleTransition = rememberInfiniteTransition(label = "home-logo-idle")
    val idlePhase by idleTransition.animateFloat(
        initialValue = 0f,
        targetValue = 1f,
        animationSpec = infiniteRepeatable(
            animation = tween(5200, easing = LinearEasing),
            repeatMode = RepeatMode.Restart,
        ),
        label = "home-logo-idle-phase",
    )
    val angle = idlePhase * Math.PI.toFloat() * 2f
    val breathe = 1f + kotlin.math.sin(angle) * 0.025f
    Box(
        modifier = Modifier.size(logoSize * 1.18f),
        contentAlignment = Alignment.Center,
    ) {
        Canvas(Modifier.fillMaxSize()) {
            val center = Offset(size.width / 2f, size.height / 2f)
            val pulse = (kotlin.math.sin(angle) + 1f) / 2f
            drawCircle(
                color = ThemeStore.membrane.copy(alpha = 0.34f - pulse * 0.12f),
                radius = size.minDimension * (0.43f + pulse * 0.035f),
                center = center,
                style = Stroke(width = 1.5.dp.toPx()),
            )
            drawCircle(
                color = ThemeStore.nucleus.copy(alpha = 0.12f),
                radius = size.minDimension * (0.34f + pulse * 0.018f),
                center = center,
            )
            repeat(5) { index ->
                val particleAngle = angle * (if (index % 2 == 0) 1f else -1f) + index * 1.27f
                val orbit = size.minDimension * (0.39f + (index % 2) * 0.035f)
                drawCircle(
                    color = if (index % 2 == 0) HomeBlue.copy(alpha = 0.36f) else ThemeStore.nucleus.copy(alpha = 0.28f),
                    radius = (1.5f + index % 3).dp.toPx(),
                    center = center + Offset(kotlin.math.cos(particleAngle) * orbit, kotlin.math.sin(particleAngle) * orbit),
                )
            }
        }
        Image(
            bitmap = bitmap,
            contentDescription = null,
            modifier = Modifier
                .size(logoSize)
                .graphicsLayer {
                    scaleX = breathe
                    scaleY = 1f + kotlin.math.sin(angle) * 0.018f
                    rotationZ = kotlin.math.sin(angle * 0.5f) * 1.2f
                },
        )
    }
}

@Composable
private fun HomeLogoAssemblyCanvas(
    bitmap: ImageBitmap,
    progress: Float,
    idlePhase: Float,
    randomSeed: Int,
    modifier: Modifier = Modifier,
) {
    val randomLayout = remember(randomSeed) { createHomeLogoRandomLayout(randomSeed) }
    Canvas(modifier = modifier) {
        val reveal = FastOutSlowInEasing.transform(progress.coerceIn(0f, 1f))
        val finalAlpha = FastOutSlowInEasing.transform(((progress - 0.72f) / 0.28f).coerceIn(0f, 1f))
        val sourceWidth = 2048f
        val sourceHeight = 2048f
        val splitAlpha = (1f - reveal).coerceIn(0f, 1f)
        val letterCenters = mutableListOf<Offset>()
        val pieces = rememberHomeLogoPieces()

        pieces.forEachIndexed { index, piece ->
            val randomPiece = randomLayout.pieces[index]
            val local = ((progress * 1.34f) - piece.delay).coerceIn(0f, 1f)
            val eased = FastOutSlowInEasing.transform(local)
            val srcLeft = (piece.left * bitmap.width / sourceWidth).roundToInt()
            val srcTop = (piece.top * bitmap.height / sourceHeight).roundToInt()
            val srcRight = (piece.right * bitmap.width / sourceWidth).roundToInt()
            val srcBottom = (piece.bottom * bitmap.height / sourceHeight).roundToInt()
            val dstLeft = (piece.left * size.width / sourceWidth).roundToInt()
            val dstTop = (piece.top * size.height / sourceHeight).roundToInt()
            val dstRight = (piece.right * size.width / sourceWidth).roundToInt()
            val dstBottom = (piece.bottom * size.height / sourceHeight).roundToInt()
            val lift = kotlin.math.sin(eased * Math.PI.toFloat()) * piece.lift * size.minDimension
            val splitAmount = 1f - eased
            val floatAngle = (idlePhase + randomPiece.phase) * Math.PI.toFloat() * 2f
            val driftAngle = (idlePhase + randomPiece.driftPhase) * Math.PI.toFloat() * 2f
            val floatX = (
                kotlin.math.sin(floatAngle) * 3.8.dp.toPx() +
                    kotlin.math.sin(driftAngle + randomPiece.phase * 2.3f) * 1.2.dp.toPx()
                ) * splitAmount
            val floatY = (
                kotlin.math.cos(floatAngle + randomPiece.driftPhase) * 3.1.dp.toPx() +
                    kotlin.math.sin(driftAngle) * 1.0.dp.toPx()
                ) * splitAmount
            val offset = Offset(
                x = randomPiece.startX * size.width * splitAmount + floatX,
                y = randomPiece.startY * size.height * splitAmount - lift + floatY,
            )
            val pieceScale = 0.985f + eased * 0.015f
            val scaledWidth = ((dstRight - dstLeft) * pieceScale).roundToInt()
            val scaledHeight = ((dstBottom - dstTop) * pieceScale).roundToInt()
            val scaledLeft = dstLeft + ((dstRight - dstLeft) - scaledWidth) / 2
            val scaledTop = dstTop + ((dstBottom - dstTop) - scaledHeight) / 2
            val pieceCenter = Offset(
                x = scaledLeft + scaledWidth / 2f + offset.x,
                y = scaledTop + scaledHeight / 2f + offset.y,
            )
            letterCenters.add(pieceCenter)
            val rotation = (
                randomPiece.rotationDegrees +
                    kotlin.math.sin(floatAngle + randomPiece.rotationPhase) * 3.5f
                ) * splitAmount

            rotate(degrees = rotation, pivot = pieceCenter) {
                drawImage(
                    image = bitmap,
                    srcOffset = IntOffset(srcLeft, srcTop),
                    srcSize = IntSize(srcRight - srcLeft, srcBottom - srcTop),
                    dstOffset = IntOffset(
                        x = scaledLeft + offset.x.roundToInt(),
                        y = scaledTop + offset.y.roundToInt(),
                    ),
                    dstSize = IntSize(scaledWidth, scaledHeight),
                    alpha = 1f - finalAlpha,
                )
            }
        }

        if (splitAlpha > 0.01f && letterCenters.size > 1) {
            val lineAlpha = 0.12f * splitAlpha
            randomLayout.connections.forEach { connection ->
                drawLine(
                    color = HomeBlue.copy(alpha = lineAlpha),
                    start = letterCenters[connection.first],
                    end = letterCenters[connection.second],
                    strokeWidth = 0.75.dp.toPx(),
                )
            }
            letterCenters.forEachIndexed { index, center ->
                val starPhase = (idlePhase + randomLayout.pieces[index].phase) * Math.PI.toFloat() * 2f
                val starPulse = 0.65f + kotlin.math.sin(starPhase) * 0.25f
                drawCircle(
                    color = TextPrimary.copy(alpha = 0.10f * splitAlpha * starPulse),
                    radius = 2.4.dp.toPx(),
                    center = center,
                )
                drawCircle(
                    color = HomeBlue.copy(alpha = 0.34f * splitAlpha * starPulse),
                    radius = 0.95.dp.toPx(),
                    center = center,
                )
            }
        }

        drawImage(
            image = bitmap,
            dstOffset = IntOffset.Zero,
            dstSize = IntSize(size.width.roundToInt(), size.height.roundToInt()),
            alpha = finalAlpha,
        )
    }
}

private data class HomeLogoPiece(
    val left: Float,
    val top: Float,
    val right: Float,
    val bottom: Float,
    val startX: Float,
    val startY: Float,
    val delay: Float,
    val lift: Float,
)

private data class HomeLogoRandomPiece(
    val startX: Float,
    val startY: Float,
    val rotationDegrees: Float,
    val rotationPhase: Float,
    val phase: Float,
    val driftPhase: Float,
)

private data class HomeLogoRandomLayout(
    val pieces: List<HomeLogoRandomPiece>,
    val connections: List<Pair<Int, Int>>,
)

private fun createHomeLogoRandomLayout(seed: Int): HomeLogoRandomLayout {
    val random = Random(seed + 41)
    val pieces = rememberHomeLogoPieces().mapIndexed { index, base ->
        val jitter = if (index < 5) 0.085f else 0.075f
        val randomX = random.nextFloat() * jitter - jitter / 2f
        val randomY = random.nextFloat() * jitter - jitter / 2f
        val rotationSign = if (random.nextBoolean()) 1f else -1f
        val rotationDegrees = rotationSign * (10f + random.nextFloat() * 20f)
        HomeLogoRandomPiece(
            startX = (base.startX + randomX).coerceIn(-0.58f, 0.58f),
            startY = (base.startY + randomY).coerceIn(-0.54f, 0.54f),
            rotationDegrees = rotationDegrees,
            rotationPhase = random.nextFloat() * Math.PI.toFloat() * 2f,
            phase = random.nextFloat(),
            driftPhase = random.nextFloat(),
        )
    }
    val order = pieces.indices.shuffled(random)
    val connections = order.zipWithNext()
    return HomeLogoRandomLayout(pieces = pieces, connections = connections)
}

private fun rememberHomeLogoPieces(): List<HomeLogoPiece> = listOf(
    HomeLogoPiece(346f, 780f, 639f, 1082f, -0.50f, -0.30f, 0.00f, 0.020f),
    HomeLogoPiece(674f, 780f, 787f, 1082f, -0.04f, -0.48f, 0.06f, 0.018f),
    HomeLogoPiece(820f, 780f, 1072f, 1082f, -0.30f, 0.20f, 0.03f, 0.024f),
    HomeLogoPiece(1110f, 780f, 1402f, 1082f, 0.34f, -0.30f, 0.09f, 0.020f),
    HomeLogoPiece(1445f, 780f, 1700f, 1082f, 0.52f, 0.20f, 0.02f, 0.022f),
    HomeLogoPiece(603f, 1113f, 756f, 1268f, -0.46f, 0.43f, 0.11f, 0.016f),
    HomeLogoPiece(780f, 1113f, 904f, 1268f, 0.04f, 0.48f, 0.07f, 0.015f),
    HomeLogoPiece(928f, 1113f, 1042f, 1268f, -0.12f, -0.42f, 0.13f, 0.018f),
    HomeLogoPiece(1059f, 1113f, 1188f, 1268f, 0.32f, 0.43f, 0.10f, 0.017f),
    HomeLogoPiece(1213f, 1113f, 1337f, 1268f, -0.48f, -0.10f, 0.05f, 0.020f),
    HomeLogoPiece(1361f, 1113f, 1460f, 1268f, 0.50f, -0.08f, 0.12f, 0.016f),
)

@Composable
private fun SmoothCardReveal(
    order: Int,
    modifier: Modifier = Modifier,
    distance: androidx.compose.ui.unit.Dp = 16.dp,
    startDelayMillis: Int = 0,
    play: Boolean = true,
    content: @Composable () -> Unit,
) {
    val density = LocalDensity.current
    var started by remember { mutableStateOf(!play) }
    LaunchedEffect(Unit) {
        started = true
    }
    val progress by animateFloatAsState(
        targetValue = if (started) 1f else 0f,
        animationSpec = tween(
            durationMillis = 520,
            delayMillis = startDelayMillis + order * 42,
            easing = FastOutSlowInEasing,
        ),
        label = "smooth-card-reveal",
    )
    val distancePx = with(density) { distance.toPx() }
    Box(
        modifier = modifier.graphicsLayer {
            alpha = progress
            translationY = -distancePx * (1f - progress)
            scaleX = 0.985f + progress * 0.015f
            scaleY = 0.985f + progress * 0.015f
        }
    ) {
        Column { content() }
    }
}

@Composable
private fun NativeConfigDialog(
    config: NativeRuntimeConfig,
    onDismiss: () -> Unit,
    onSave: suspend (NativeRuntimeConfig) -> String
) {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    var draft by remember(config) { mutableStateOf(config) }
    var detectedKind by remember(config.driverKind) { mutableStateOf(config.driverKind) }
    var saving by remember { mutableStateOf(false) }
    var saveError by remember { mutableStateOf<String?>(null) }
    LaunchedEffect(config.driverKind) {
        if (config.driverKind != NativeDriverKind.Unknown) {
            detectedKind = config.driverKind
        } else {
            val probedKind = NativeDriverProbe.detectCurrent()
            // 探测可能慢于用户手选；不得用过期结果覆盖已确认的驱动。
            if (draft.driverKind == NativeDriverKind.Unknown) {
                detectedKind = probedKind
            }
        }
    }
    val caps = remember(detectedKind) { DriverCapabilities.of(detectedKind) }

    Dialog(onDismissRequest = { if (!saving) onDismiss() }) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .height(620.dp)
                .shadow(26.dp, CellShapes.panel(30.dp))
                .clip(CellShapes.panel(30.dp))
                .background(ThemeStore.cardSurface)
                .border(1.dp, Color(0x55FFFFFF), CellShapes.panel(30.dp))
                .padding(20.dp)
        ) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Column(modifier = Modifier.weight(1f)) {
                    Text("配方编排", color = TextPrimary, fontSize = 18.sp, fontWeight = FontWeight.ExtraBold, letterSpacing = 0.sp)
                    Spacer(Modifier.height(5.dp))
                    Text("写入后接入白细胞运行配方", color = TextSecondary, fontSize = 13.sp, letterSpacing = 0.sp)
                }
                Text(
                    "收束",
                    modifier = Modifier
                        .clip(CellShapes.control(10.dp))
                        .then(if (!saving) Modifier.clickable(onClick = onDismiss) else Modifier)
                        .padding(horizontal = 10.dp, vertical = 7.dp),
                    color = if (saving) TextSecondary.copy(alpha = 0.45f) else TextSecondary,
                    fontSize = 13.sp,
                    letterSpacing = 0.sp
                )
            }

            Spacer(Modifier.height(10.dp))
            DriverCompatibilityBanner(
                kind = detectedKind,
                caps = caps,
            )
            Spacer(Modifier.height(10.dp))
            HorizontalDivider(color = DividerColor, thickness = 0.8.dp)

            LazyColumn(
                modifier = Modifier
                    .weight(1f)
                    .fillMaxWidth(),
                verticalArrangement = Arrangement.spacedBy(2.dp)
            ) {
                item {
                    ConfigGroupTitle("核心配方")
                    DriverConfigGrid(
                        title = "培养株选择",
                        subtitle = "写入唯一配方，所有培养株共用悬浮窗链路",
                        options = listOf(
                            ConfigOption("待添加", NativeDriverKind.Paradise),
                            ConfigOption("待添加", NativeDriverKind.Hook),
                            ConfigOption("待添加", NativeDriverKind.RtHookNoBuffer),
                            ConfigOption("待添加", NativeDriverKind.TWT),
                        ),
                        selected = draft.driverKind.takeIf { it != NativeDriverKind.Unknown } ?: detectedKind,
                        onSelect = {
                            // 切换驱动只换 kind + 不兼容通道重映射，不重置为驱动默认策略。
                            draft = draft.copy(driverKind = it).withAutomaticInputChannels()
                            detectedKind = it
                            saveError = null
                        }
                    )
                }
                item {
                    ConfigGroupTitle("活性偏好")
                    ConfigSegmentRow(
                        title = "后台轨道",
                        subtitle = "控制辅助链路的驻留方式",
                        options = listOf(
                            ConfigOption("驻留后台", NativeBackgroundMode.Background),
                            ConfigOption("前台运行", NativeBackgroundMode.NoBackground)
                        ),
                        selected = draft.backgroundMode,
                        onSelect = { draft = draft.copy(backgroundMode = it) }
                    )
                }
                item {
                    ConfigSegmentRow(
                        title = "画面可见性",
                        subtitle = "只控制核心画布，不影响白细胞界面",
                        options = listOf(
                            ConfigOption("开放画面", NativeRecordingMode.Recordable),
                            ConfigOption("隐匿画面", NativeRecordingMode.Protected)
                        ),
                        selected = draft.recordingMode,
                        onSelect = { draft = draft.copy(recordingMode = it) }
                    )
                }
                item {
                    ConfigSegmentRow(
                        title = "模型活性",
                        subtitle = "控制核心模型的接种状态",
                        options = listOf(
                            ConfigOption("接种", NativeModelMode.Enabled),
                            ConfigOption("休眠", NativeModelMode.Disabled)
                        ),
                        selected = draft.modelMode,
                        onSelect = { draft = draft.copy(modelMode = it) }
                    )
                }
                item {
                    ConfigGroupTitle("输入配方")
                    AutomaticInputPolicyCard(
                        kind = detectedKind,
                    )
                }
                item {
                    ConfigGroupTitle("输出轨道")
                    ConfigSegmentRow(
                        title = "渲染链路",
                        subtitle = "细胞画布支持 OpenGL / Vulkan；CPU 培养层暂未开放",
                        options = listOf(
                            ConfigOption("OpenGL", NativeRenderEngine.OpenGL),
                            ConfigOption("Vulkan", NativeRenderEngine.Vulkan),
                            ConfigOption("CPU 培养层未开放", NativeRenderEngine.CPU)
                        ),
                        selected = draft.renderEngine,
                        onSelect = { draft = draft.copy(renderEngine = it) }
                    )
                }
            }

            Spacer(Modifier.height(14.dp))
            saveError?.let { message ->
                Text(
                    message,
                    modifier = Modifier
                        .fillMaxWidth()
                        .padding(bottom = 8.dp),
                    color = WbcWorkbenchTokens.Danger,
                    fontSize = 12.sp,
                    fontWeight = FontWeight.SemiBold,
                    letterSpacing = 0.sp,
                )
            }
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.End,
                verticalAlignment = Alignment.CenterVertically
            ) {
                Text(
                    "返回实验台",
                    modifier = Modifier
                        .clip(CellShapes.control(10.dp))
                        .then(if (!saving) Modifier.clickable(onClick = onDismiss) else Modifier)
                        .padding(horizontal = 15.dp, vertical = 10.dp),
                    color = if (saving) TextSecondary.copy(alpha = 0.45f) else TextSecondary,
                    fontSize = 13.sp,
                    fontWeight = FontWeight.SemiBold,
                    letterSpacing = 0.sp
                )
                Spacer(Modifier.width(8.dp))
                Text(
                    if (saving) "写入中" else "应用配方",
                    modifier = Modifier
                        .clip(CellShapes.control(12.dp))
                        .background(if (saving) TextPrimary.copy(alpha = 0.55f) else TextPrimary)
                        .then(if (!saving) Modifier.clickable {
                            val effectiveDriverKind =
                                if (draft.driverKind != NativeDriverKind.Unknown) draft.driverKind
                                else detectedKind
                            if (effectiveDriverKind == NativeDriverKind.Unknown) {
                                val message = "请先接入驱动培养株"
                                saveError = message
                                Toast.makeText(context, message, Toast.LENGTH_SHORT).show()
                                return@clickable
                            }
                            val normalized = draft.copy(driverKind = effectiveDriverKind)
                                .withAutomaticInputChannels()
                            saving = true
                            saveError = null
                            scope.launch {
                                runCatching { onSave(normalized) }
                                    .onSuccess { path ->
                                        Toast.makeText(context, "唯一细胞配方已接入：$path", Toast.LENGTH_SHORT).show()
                                    }
                                    .onFailure { err ->
                                        if (err is CancellationException) throw err
                                        val message = err.message ?: "唯一细胞配方接入失败"
                                        saveError = message
                                        saving = false
                                        Toast.makeText(context, message, Toast.LENGTH_LONG).show()
                                    }
                            }
                        } else Modifier)
                        .padding(horizontal = 22.dp, vertical = 10.dp),
                    color = Color.White,
                    fontSize = 13.sp,
                    fontWeight = FontWeight.Bold,
                    letterSpacing = 0.sp
                )
            }
        }
    }
}

private data class ConfigOption<T>(
    val label: String,
    val value: T
)

@Composable
private fun DriverConfigGrid(
    title: String,
    subtitle: String,
    options: List<ConfigOption<NativeDriverKind>>,
    selected: NativeDriverKind,
    onSelect: (NativeDriverKind) -> Unit,
) {
    Column(
        modifier = Modifier
            .fillMaxWidth()
            .padding(vertical = 10.dp)
    ) {
        Text(title, color = TextPrimary, fontSize = 16.sp, fontWeight = FontWeight.ExtraBold, letterSpacing = 0.sp)
        Spacer(Modifier.height(4.dp))
        Text(subtitle, color = TextSecondary, fontSize = 12.sp, letterSpacing = 0.sp)
        Spacer(Modifier.height(10.dp))

        Column(
            modifier = Modifier
                .fillMaxWidth()
                .clip(CellShapes.panel(17.dp))
                .background(ThemeStore.surfaceVariant)
                .border(1.dp, DividerColor, CellShapes.panel(17.dp))
                .padding(4.dp),
            verticalArrangement = Arrangement.spacedBy(4.dp),
        ) {
            options.chunked(2).forEach { rowOptions ->
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.spacedBy(4.dp),
                ) {
                    rowOptions.forEach { option ->
                        val isSelected = option.value == selected
                        val textColor by animateColorAsState(
                            targetValue = if (isSelected) Color.White else TextSecondary,
                            animationSpec = spring(stiffness = 520f, dampingRatio = 0.84f),
                            label = "driver-config-grid-text",
                        )
                        Box(
                            modifier = Modifier
                                .weight(1f)
                                .height(42.dp)
                                .clip(CellShapes.control(13.dp))
                                .background(if (isSelected) TextPrimary else Color.White)
                                .border(
                                    1.dp,
                                    if (isSelected) Color.Transparent else DividerColor,
                                    CellShapes.control(13.dp),
                                )
                                .clickable { onSelect(option.value) },
                            contentAlignment = Alignment.Center,
                        ) {
                            Text(
                                option.label,
                                color = textColor,
                                fontSize = 13.sp,
                                fontWeight = if (isSelected) FontWeight.Bold else FontWeight.SemiBold,
                                letterSpacing = 0.sp,
                                maxLines = 1,
                                softWrap = false,
                                overflow = TextOverflow.Ellipsis,
                            )
                        }
                    }
                    if (rowOptions.size == 1) {
                        Spacer(Modifier.weight(1f))
                    }
                }
            }
        }
        Spacer(Modifier.height(10.dp))
        HorizontalDivider(color = DividerColor, thickness = 0.8.dp)
    }
}

@Composable
private fun AutomaticInputPolicyCard(
    kind: NativeDriverKind,
) {
    val gyroRoute = automaticGyroRouteLabel(kind)
    val touchRoute = automaticTouchRouteLabel(kind)
    Column(
        modifier = Modifier
            .fillMaxWidth()
            .clip(CellShapes.panel(14.dp))
            .background(ThemeStore.surfaceVariant)
            .border(1.dp, DividerColor, CellShapes.panel(14.dp))
            .padding(horizontal = 14.dp, vertical = 12.dp)
    ) {
        Text(
            "细胞输入路由",
            color = TextPrimary,
            fontSize = 15.sp,
            fontWeight = FontWeight.ExtraBold,
            letterSpacing = 0.sp,
        )
        Spacer(Modifier.height(6.dp))
        Text(
            "陀螺仪轨道：$gyroRoute",
            color = TextSecondary,
            fontSize = 12.sp,
            letterSpacing = 0.sp,
        )
        Spacer(Modifier.height(4.dp))
        Text(
            "扳机触摸轨道：$touchRoute",
            color = TextSecondary,
            fontSize = 12.sp,
            letterSpacing = 0.sp,
        )
        Spacer(Modifier.height(8.dp))
        Text(
            "自瞄与压枪接入陀螺仪 · 扳机接入触摸链路",
            color = TextPrimary,
            fontSize = 12.sp,
            fontWeight = FontWeight.SemiBold,
            letterSpacing = 0.sp,
        )
    }
}

private fun automaticGyroRouteLabel(kind: NativeDriverKind): String =
    when (kind) {
        NativeDriverKind.Paradise, NativeDriverKind.Hook, NativeDriverKind.TWT,
        NativeDriverKind.RtHookNoBuffer -> "驱动陀螺链路"
        NativeDriverKind.Unknown -> "等待驱动选择"
    }

private fun automaticTouchRouteLabel(kind: NativeDriverKind): String =
    when (kind) {
        NativeDriverKind.Paradise, NativeDriverKind.Hook -> "驱动触摸链路"
        NativeDriverKind.RtHookNoBuffer -> "当前驱动不支持触摸"
        NativeDriverKind.TWT -> "驱动触摸链路"
        NativeDriverKind.Unknown -> "等待驱动选择"
    }
@Composable
private fun DriverCompatibilityBanner(
    kind: NativeDriverKind,
    caps: DriverCapabilities,
) {
    val isKnown = kind != NativeDriverKind.Unknown
    val bg = ThemeStore.surfaceVariant
    val border = DividerColor
    Column(
        modifier = Modifier
            .fillMaxWidth()
            .clip(CellShapes.reversePanel(14.dp))
            .background(bg)
            .border(1.dp, border, CellShapes.reversePanel(14.dp))
            .padding(horizontal = 14.dp, vertical = 10.dp)
    ) {
        val title = if (isKnown) "当前培养株：${kind.displayName}" else "尚未检测到培养株"
        Text(title, color = TextPrimary, fontSize = 13.sp, fontWeight = FontWeight.Bold, letterSpacing = 0.sp)
        Spacer(Modifier.height(4.dp))
        Text(caps.recommendation, color = TextSecondary, fontSize = 11.sp, letterSpacing = 0.sp)
        Spacer(Modifier.height(4.dp))
        Text(
            "输入路线会按当前培养株自动写入，无需手动拆分通道。",
            color = TextSecondary,
            fontSize = 11.sp,
            letterSpacing = 0.sp,
        )
    }
}

@Composable
private fun ConfigGroupTitle(title: String) {
    Text(
        title,
        modifier = Modifier.padding(top = 14.dp, bottom = 6.dp),
        color = TextSecondary,
        fontSize = 12.sp,
        fontWeight = FontWeight.SemiBold,
        letterSpacing = 0.sp
    )
}

@Composable
private fun <T> ConfigSegmentRow(
    title: String,
    subtitle: String,
    options: List<ConfigOption<T>>,
    selected: T,
    onSelect: (T) -> Unit,
    enabledFor: (T) -> Boolean = { true },
) {
    Column(
        modifier = Modifier
            .fillMaxWidth()
            .padding(vertical = 10.dp)
    ) {
        Row(verticalAlignment = Alignment.Bottom) {
            Column(modifier = Modifier.weight(1f)) {
                Text(title, color = TextPrimary, fontSize = 16.sp, fontWeight = FontWeight.ExtraBold, letterSpacing = 0.sp)
                Spacer(Modifier.height(4.dp))
                Text(subtitle, color = TextSecondary, fontSize = 12.sp, letterSpacing = 0.sp)
            }
        }
        Spacer(Modifier.height(10.dp))
        BoxWithConstraints(
            modifier = Modifier
                .fillMaxWidth(),
        ) {
            val minSegmentWidth = 88.dp
            val availableWidth = maxWidth
            val useScrollable = availableWidth < minSegmentWidth * options.size + 6.dp * (options.size - 1)
            if (useScrollable) {
                LazyRow(
                    modifier = Modifier
                        .fillMaxWidth()
                        .height(48.dp)
                        .clip(CellShapes.panel(17.dp))
                        .background(ThemeStore.surfaceVariant)
                        .border(1.dp, DividerColor, CellShapes.panel(17.dp)),
                    contentPadding = PaddingValues(3.dp),
                    horizontalArrangement = Arrangement.spacedBy(6.dp),
                    verticalAlignment = Alignment.CenterVertically,
                ) {
                    items(options) { option ->
                        val isSelected = option.value == selected
                        val enabled = enabledFor(option.value)
                        val textColor by animateColorAsState(
                            targetValue = if (isSelected) Color.White else TextSecondary,
                            animationSpec = spring(stiffness = 520f, dampingRatio = 0.84f),
                            label = "config-segment-text",
                        )
                        val effectiveTextColor = if (enabled) textColor else textColor.copy(alpha = 0.32f)
                        val bgColor = when {
                            isSelected && enabled -> TextPrimary
                            isSelected && !enabled -> Color(0xFF7A7A7A)
                            else -> Color.White
                        }
                        Box(
                            modifier = Modifier
                                .height(40.dp)
                                .widthIn(min = minSegmentWidth)
                                .clip(CellShapes.control(14.dp))
                                .background(bgColor)
                                .border(1.dp, if (isSelected) Color.Transparent else DividerColor, CellShapes.control(14.dp))
                                .then(if (enabled) Modifier.clickable { onSelect(option.value) } else Modifier)
                                .padding(horizontal = 14.dp),
                            contentAlignment = Alignment.Center
                        ) {
                            Text(
                                option.label,
                                color = effectiveTextColor,
                                fontSize = 12.sp,
                                fontWeight = if (isSelected) FontWeight.Bold else FontWeight.SemiBold,
                                letterSpacing = 0.sp,
                                maxLines = 1,
                                softWrap = false,
                                overflow = TextOverflow.Ellipsis,
                            )
                        }
                    }
                }
            } else {
                Box(
                    modifier = Modifier
                        .fillMaxWidth()
                        .height(46.dp)
                        .clip(CellShapes.panel(17.dp))
                        .background(ThemeStore.surfaceVariant)
                        .border(1.dp, DividerColor, CellShapes.panel(17.dp))
                        .padding(3.dp),
                ) {
                    val selectedIndex = options.indexOfFirst { it.value == selected }.coerceAtLeast(0)
                    val segmentWidth = (availableWidth - 6.dp) / options.size
                    val indicatorOffset by animateDpAsState(
                        targetValue = segmentWidth * selectedIndex,
                        animationSpec = spring(stiffness = 520f, dampingRatio = 0.84f),
                        label = "config-segment-indicator",
                    )
                    Box(
                        modifier = Modifier
                            .offset(x = indicatorOffset)
                            .width(segmentWidth)
                            .fillMaxHeight()
                            .clip(CellShapes.control(14.dp))
                            .background(TextPrimary),
                    )
                    Row(
                        modifier = Modifier.fillMaxSize(),
                        horizontalArrangement = Arrangement.spacedBy(3.dp),
                    ) {
                        options.forEach { option ->
                            val isSelected = option.value == selected
                            val enabled = enabledFor(option.value)
                            val textColor by animateColorAsState(
                                targetValue = if (isSelected) Color.White else TextSecondary,
                                animationSpec = spring(stiffness = 520f, dampingRatio = 0.84f),
                                label = "config-segment-text",
                            )
                            val effectiveTextColor = if (enabled) textColor else textColor.copy(alpha = 0.32f)
                            Box(
                                modifier = Modifier
                                    .weight(1f)
                                    .fillMaxSize()
                                    .clip(CellShapes.control(14.dp))
                                    .then(if (enabled) Modifier.clickable { onSelect(option.value) } else Modifier),
                                contentAlignment = Alignment.Center
                            ) {
                                Text(
                                    option.label,
                                    color = effectiveTextColor,
                                    fontSize = 12.sp,
                                    fontWeight = if (isSelected) FontWeight.Bold else FontWeight.SemiBold,
                                    letterSpacing = 0.sp,
                                    maxLines = 1,
                                    softWrap = false,
                                    overflow = TextOverflow.Ellipsis,
                                )
                            }
                        }
                    }
                }
            }
        }
        Spacer(Modifier.height(10.dp))
        HorizontalDivider(color = DividerColor, thickness = 0.8.dp)
    }
}

@Composable
private fun DriverPickerDialog(
    onDismiss: () -> Unit,
    onPick: (TerminalLaunch) -> Unit,
    onManualExport: (DriverEntry) -> Unit
) {
    val defaultCategory = remember { DriverCatalog.categories.first() }
    var selectedCategory by remember { mutableStateOf(defaultCategory) }

    Dialog(onDismissRequest = onDismiss) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .heightIn(min = 420.dp, max = 580.dp)
                .shadow(26.dp, CellShapes.panel(30.dp))
                .clip(CellShapes.panel(30.dp))
                .background(ThemeStore.cardSurface)
                .border(1.dp, CardBorder, CellShapes.panel(30.dp))
        ) {
            Column(
                modifier = Modifier
                    .fillMaxWidth()
                    .background(
                        Brush.linearGradient(
                            colors = listOf(WbcWorkbenchTokens.Text, WbcWorkbenchTokens.AccentActive)
                        )
                    )
                    .padding(horizontal = 20.dp, vertical = 18.dp)
            ) {
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Column(modifier = Modifier.weight(1f)) {
                        Text(
                            "培养株植入",
                            color = Color.White,
                            fontSize = 20.sp,
                            fontWeight = FontWeight.ExtraBold,
                            letterSpacing = 0.sp
                        )
                        Spacer(Modifier.height(4.dp))
                        Text(
                            selectedCategory.title,
                            color = Color(0xCCFFFFFF),
                            fontSize = 13.sp,
                            letterSpacing = 0.sp
                        )
                    }
                    Text(
                        "收束",
                        modifier = Modifier
                            .clip(CellShapes.control(10.dp))
                            .clickable(onClick = onDismiss)
                            .padding(horizontal = 12.dp, vertical = 8.dp),
                        color = Color(0xCCFFFFFF),
                        fontSize = 13.sp,
                        fontWeight = FontWeight.SemiBold,
                        letterSpacing = 0.sp
                    )
                }
                Spacer(Modifier.height(12.dp))
                Text(
                    selectedCategory.subtitle,
                    color = Color(0x99FFFFFF),
                    fontSize = 12.sp,
                    letterSpacing = 0.sp
                )
            }

            Column(modifier = Modifier.padding(horizontal = 18.dp, vertical = 14.dp)) {
                LazyRow(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.spacedBy(8.dp),
                    contentPadding = PaddingValues(horizontal = 2.dp)
                ) {
                    items(DriverCatalog.categories, key = { it.id }) { category ->
                        CategoryChip(
                            title = category.title,
                            selected = category.id == selectedCategory.id,
                            onClick = { selectedCategory = category }
                        )
                    }
                }

                Spacer(Modifier.height(12.dp))
                HorizontalDivider(color = DividerColor, thickness = 0.8.dp)
                Spacer(Modifier.height(8.dp))

                AnimatedContent(
                    targetState = selectedCategory,
                    modifier = Modifier
                        .fillMaxWidth()
                        .weight(1f),
                    transitionSpec = {
                        fadeIn(animationSpec = tween(120, easing = FastOutSlowInEasing)) togetherWith
                            fadeOut(animationSpec = tween(110, easing = FastOutSlowInEasing))
                    },
                    label = "driver-category-stack",
                ) { category ->
                    Column(
                        modifier = Modifier
                            .fillMaxSize()
                            .verticalScroll(rememberScrollState())
                    ) {
                        var revealOrder = 0
                        category.groups.forEach { group ->
                            group.title?.let { title ->
                                Text(
                                    title,
                                    modifier = Modifier.padding(top = 10.dp, bottom = 6.dp),
                                    color = TextSecondary,
                                    fontSize = 12.sp,
                                    fontWeight = FontWeight.SemiBold,
                                    letterSpacing = 0.sp
                                )
                            }
                            group.entries.forEach { entry ->
                                DriverStackReveal(order = revealOrder) {
                                    DriverEntryRow(
                                        entry = entry,
                                        onPick = {
                                            val export = entry.manualExport
                                            if (export != null) {
                                                onManualExport(entry)
                                            } else {
                                                entry.build?.invoke()?.let(onPick)
                                            }
                                        }
                                    )
                                }
                                revealOrder += 1
                            }
                        }
                    }
                }
            }
        }
    }
}

@Composable
private fun HomeManualExportDialog(
    entry: DriverEntry,
    state: HomeManualExportState,
    onDismiss: () -> Unit,
    onExport: () -> Unit
) {
    val export = entry.manualExport ?: return
    Dialog(onDismissRequest = onDismiss) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .shadow(26.dp, CellShapes.panel(30.dp))
                .clip(CellShapes.panel(30.dp))
                .background(ThemeStore.cardSurface)
                .border(1.dp, Color(0x55FFFFFF), CellShapes.panel(30.dp))
                .padding(20.dp)
        ) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Box(
                    modifier = Modifier
                        .size(44.dp)
                        .clip(CellShapes.icon)
                        .background(DriverLibraryIconBg),
                    contentAlignment = Alignment.Center
                ) {
                    DriverLibraryIcon(modifier = Modifier.size(23.dp), tint = DriverFlashTint)
                }
                Spacer(Modifier.width(14.dp))
                Column(modifier = Modifier.weight(1f)) {
                    Text(entry.title, color = TextPrimary, fontSize = 18.sp, fontWeight = FontWeight.ExtraBold, letterSpacing = 0.sp)
                    Spacer(Modifier.height(4.dp))
                    Text("APK 已接入当前培养株；释放后请自行植入", color = TextSecondary, fontSize = 13.sp, letterSpacing = 0.sp)
                }
            }
            Spacer(Modifier.height(16.dp))
            Text(export.notice, color = TextPrimary, fontSize = 13.sp, lineHeight = 19.sp, letterSpacing = 0.sp)
            Spacer(Modifier.height(10.dp))
            Text(
                "培养株释放区：/data/local/tmp/duobaan/manual_drivers/${export.targetName}",
                color = TextSecondary,
                fontSize = 12.sp,
                lineHeight = 17.sp,
                letterSpacing = 0.sp
            )
            when (state) {
                HomeManualExportState.Idle -> Unit
                HomeManualExportState.Working -> {
                    Spacer(Modifier.height(12.dp))
                        Text("正在释放培养株载体...", color = TextSecondary, fontSize = 12.sp, letterSpacing = 0.sp)
                }
                is HomeManualExportState.Done -> {
                    Spacer(Modifier.height(12.dp))
                    Text(
                        "培养株已释放并接入当前配方：${entry.driverKind.displayName}\n${state.path}",
                        color = WbcWorkbenchTokens.Accent,
                        fontSize = 12.sp,
                        lineHeight = 17.sp,
                        letterSpacing = 0.sp
                    )
                }
                is HomeManualExportState.Failed -> {
                    Spacer(Modifier.height(12.dp))
                    Text(state.message, color = WbcWorkbenchTokens.Accent, fontSize = 12.sp, lineHeight = 17.sp, letterSpacing = 0.sp)
                }
            }
            Spacer(Modifier.height(18.dp))
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.End,
                verticalAlignment = Alignment.CenterVertically
            ) {
                Text(
                    "收束",
                    modifier = Modifier
                        .clip(CellShapes.control(10.dp))
                        .clickable(onClick = onDismiss)
                        .padding(horizontal = 15.dp, vertical = 10.dp),
                    color = TextSecondary,
                    fontSize = 13.sp,
                    fontWeight = FontWeight.SemiBold,
                    letterSpacing = 0.sp
                )
                Spacer(Modifier.width(8.dp))
                Text(
                    if (state is HomeManualExportState.Done) "再次释放" else "释放载体",
                    modifier = Modifier
                        .clip(CellShapes.control(12.dp))
                        .background(ThemeStore.nucleus)
                        .clickable(enabled = state !is HomeManualExportState.Working, onClick = onExport)
                        .padding(horizontal = 22.dp, vertical = 10.dp),
                    color = Color.White,
                    fontSize = 13.sp,
                    fontWeight = FontWeight.Bold,
                    letterSpacing = 0.sp
                )
            }
        }
    }
}

@Composable
private fun CategoryChip(title: String, selected: Boolean, onClick: () -> Unit) {
    Box(
        modifier = Modifier
            .clip(CellShapes.control(12.dp))
            .background(if (selected) ThemeStore.nucleus else ThemeStore.surfaceVariant)
            .clickable(onClick = onClick)
            .padding(horizontal = 13.dp, vertical = 9.dp),
        contentAlignment = Alignment.Center
    ) {
        Text(title, color = if (selected) Color.White else TextSecondary, fontSize = 12.sp, fontWeight = FontWeight.SemiBold, letterSpacing = 0.sp)
    }
}

@Composable
private fun DriverStackReveal(
    order: Int,
    content: @Composable () -> Unit,
) {
    val density = LocalDensity.current
    var started by remember { mutableStateOf(false) }
    LaunchedEffect(Unit) {
        started = true
    }
    val progress by animateFloatAsState(
        targetValue = if (started) 1f else 0f,
        animationSpec = tween(
            durationMillis = 380,
            delayMillis = order * 36,
            easing = FastOutSlowInEasing,
        ),
        label = "driver-stack-reveal",
    )
    val distancePx = with(density) { 18.dp.toPx() }
    Box(
        modifier = Modifier.graphicsLayer {
            alpha = progress
            translationY = distancePx * (1f - progress)
            scaleX = 0.965f + progress * 0.035f
            scaleY = 0.965f + progress * 0.035f
        },
    ) {
        content()
    }
}

@Composable
private fun DriverEntryRow(entry: DriverEntry, onPick: () -> Unit) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .padding(vertical = 4.dp)
            .clip(CellShapes.reversePanel(18.dp))
            .background(ThemeStore.surfaceVariant)
            .border(1.dp, DividerColor, CellShapes.reversePanel(18.dp))
            .clickable(onClick = onPick)
            .padding(horizontal = 12.dp, vertical = 12.dp),
        verticalAlignment = Alignment.CenterVertically
    ) {
        Box(
            modifier = Modifier
                .size(42.dp)
                .clip(CellShapes.icon)
                .background(DriverLibraryIconBg),
            contentAlignment = Alignment.Center
        ) {
            DriverLibraryIcon(modifier = Modifier.size(22.dp), tint = DriverFlashTint)
        }
        Spacer(Modifier.width(12.dp))
        Column(modifier = Modifier.weight(1f)) {
            Text(entry.title, color = TextPrimary, fontSize = 15.sp, fontWeight = FontWeight.Bold, letterSpacing = 0.sp)
            Spacer(Modifier.height(3.dp))
            Text(entry.subtitle, color = TextSecondary, fontSize = 12.sp, letterSpacing = 0.sp)
        }
        ChevronRightIcon(modifier = Modifier.size(18.dp), tint = TextSecondary)
    }
}

@Composable
private fun ActionRow(
    title: String,
    subtitle: String,
    iconBackground: Color,
    icon: @Composable () -> Unit,
    onClick: () -> Unit,
    iconSize: Dp = 44.dp,
    trailing: (@Composable () -> Unit)? = null,
) {
    val interactionSource = remember { MutableInteractionSource() }
    val pressed by interactionSource.collectIsPressedAsState()
    val rowScale by animateFloatAsState(
        targetValue = if (pressed) 0.975f else 1f,
        animationSpec = spring(stiffness = 520f, dampingRatio = 0.78f),
        label = "action-row-scale"
    )

    Row(
        modifier = Modifier
            .fillMaxWidth()
            .scale(rowScale)
            .clickable(
                interactionSource = interactionSource,
                indication = null,
                onClick = onClick
            ),
        verticalAlignment = Alignment.CenterVertically
    ) {
        Box(
            modifier = Modifier
                .size(iconSize)
                .clip(CellShapes.icon)
                .background(iconBackground),
            contentAlignment = Alignment.Center
        ) {
            icon()
        }
        Spacer(Modifier.width(16.dp))
        Column(modifier = Modifier.weight(1f)) {
            Text(
                title,
                color = TextPrimary,
                fontSize = 18.sp,
                fontWeight = FontWeight.ExtraBold,
                letterSpacing = 0.sp,
                maxLines = 1,
                softWrap = false,
                overflow = TextOverflow.Ellipsis,
            )
            Spacer(Modifier.height(5.dp))
            Text(
                subtitle,
                color = TextSecondary,
                fontSize = 14.sp,
                letterSpacing = 0.sp,
                maxLines = 2,
                overflow = TextOverflow.Ellipsis,
            )
        }
        if (trailing != null) {
            trailing()
        } else {
            ChevronRightIcon(modifier = Modifier.size(24.dp), tint = TextSecondary)
        }
    }
}

internal enum class HomeTab { Home, User }

@Composable
private fun HomeBar(
    @Suppress("UNUSED_PARAMETER") backdrop: Backdrop,
    selectedTab: HomeTab,
    onTabSelected: (HomeTab) -> Unit,
    modifier: Modifier = Modifier,
) {
    val haptics = LocalHapticFeedback.current
    Row(
        modifier = modifier
            .widthIn(max = 280.dp)
            .fillMaxWidth()
            .heightIn(min = 64.dp)
            .clip(CellShapes.panel())
            .background(WbcWorkbenchTokens.Card)
            .border(1.dp, WbcWorkbenchTokens.Edge, CellShapes.panel())
            .selectableGroup()
            .padding(5.dp),
        horizontalArrangement = Arrangement.spacedBy(4.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        CellTabItem(
            modifier = Modifier.weight(1f),
            selected = selectedTab == HomeTab.Home,
            label = "工作台",
            tint = HomeBlue,
            icon = { ControlCellIcon(Modifier.size(20.dp), it) },
            onClick = {
                haptics.performHapticFeedback(HapticFeedbackType.TextHandleMove)
                onTabSelected(HomeTab.Home)
            },
        )
        CellTabItem(
            modifier = Modifier.weight(1f),
            selected = selectedTab == HomeTab.User,
            label = "我的",
            tint = HomeBlue,
            icon = { IdentityCellIcon(Modifier.size(20.dp), it) },
            onClick = {
                haptics.performHapticFeedback(HapticFeedbackType.TextHandleMove)
                onTabSelected(HomeTab.User)
            },
        )
    }
}
@Composable
private fun CellTabItem(
    modifier: Modifier,
    selected: Boolean,
    label: String,
    @Suppress("UNUSED_PARAMETER") tint: Color,
    icon: @Composable (Color) -> Unit,
    onClick: () -> Unit,
) {
    val source = remember { MutableInteractionSource() }
    val pressed by source.collectIsPressedAsState()
    val scale by animateFloatAsState(
        targetValue = if (pressed) 0.985f else 1f,
        animationSpec = tween(WbcWorkbenchTokens.MotionFastMillis),
        label = "workbench-tab-press",
    )
    val activeTint = if (selected) WbcWorkbenchTokens.Accent else WbcWorkbenchTokens.Muted
    Row(
        modifier = modifier
            .heightIn(min = 54.dp)
            .scale(scale)
            .clip(CellShapes.control())
            .background(if (selected) WbcWorkbenchTokens.AccentSoft else Color.Transparent)
            .selectable(
                selected = selected,
                role = Role.Tab,
                interactionSource = source,
                indication = null,
                onClick = onClick,
            )
            .padding(horizontal = 10.dp, vertical = 12.dp),
        horizontalArrangement = Arrangement.Center,
        verticalAlignment = Alignment.CenterVertically,
    ) {
        icon(activeTint)
        Spacer(Modifier.width(7.dp))
        Text(label, color = activeTint, fontSize = 13.sp,
            fontWeight = if (selected) FontWeight.SemiBold else FontWeight.Medium,
            maxLines = 1, overflow = TextOverflow.Ellipsis)
    }
}
@Composable
private fun IdentityCellIcon(modifier: Modifier = Modifier, tint: Color) {
    Canvas(modifier = modifier) {
        drawBioMembrane(tint, fillAlpha = 0.10f)
        val r = size.minDimension
        val lobes = listOf(
            Offset(size.width * 0.40f, size.height * 0.44f),
            Offset(size.width * 0.60f, size.height * 0.40f),
            Offset(size.width * 0.54f, size.height * 0.62f),
        )
        lobes.forEachIndexed { index, point ->
            drawCircle(
                color = if (index == 1) WbcWorkbenchTokens.Accent else WbcWorkbenchTokens.Accent,
                radius = r * 0.14f,
                center = point,
            )
        }
        drawCircle(Color.White.copy(alpha = 0.78f), r * 0.045f, lobes[0])
    }
}

@Composable
private fun CellRadarIcon(modifier: Modifier = Modifier, tint: Color) {
    Canvas(modifier = modifier) {
        val center = Offset(size.width / 2f, size.height / 2f)
        val stroke = size.minDimension * 0.065f
        drawBioMembrane(tint, fillAlpha = 0.10f)
        drawCircle(WbcWorkbenchTokens.Accent, size.minDimension * 0.12f, center)
        drawCircle(WbcWorkbenchTokens.Accent, size.minDimension * 0.055f, center)
        drawArc(
            color = tint,
            startAngle = -48f,
            sweepAngle = 118f,
            useCenter = false,
            topLeft = Offset(size.width * 0.23f, size.height * 0.23f),
            size = Size(size.width * 0.54f, size.height * 0.54f),
            style = Stroke(width = stroke),
        )
        drawArc(
            color = tint.copy(alpha = 0.62f),
            startAngle = -54f,
            sweepAngle = 132f,
            useCenter = false,
            topLeft = Offset(size.width * 0.13f, size.height * 0.13f),
            size = Size(size.width * 0.74f, size.height * 0.74f),
            style = Stroke(width = stroke),
        )
        drawLine(
            color = tint,
            start = center,
            end = Offset(size.width * 0.76f, size.height * 0.30f),
            strokeWidth = stroke,
        )
        drawCircle(color = WbcWorkbenchTokens.AccentHover, radius = size.minDimension * 0.055f, center = Offset(size.width * 0.76f, size.height * 0.30f))
    }
}

@Composable
private fun TutorialGuideIcon(modifier: Modifier = Modifier, tint: Color) {
    Canvas(modifier = modifier) {
        drawBioMembrane(tint, fillAlpha = 0.10f)
        val stroke = size.minDimension * 0.065f
        val points = listOf(
            Offset(size.width * 0.28f, size.height * 0.66f),
            Offset(size.width * 0.50f, size.height * 0.34f),
            Offset(size.width * 0.72f, size.height * 0.60f),
        )
        drawLine(tint.copy(alpha = 0.68f), points[0], points[1], stroke)
        drawLine(tint.copy(alpha = 0.68f), points[1], points[2], stroke)
        points.forEachIndexed { index, point ->
            drawCircle(
                color = when (index) {
                    1 -> WbcWorkbenchTokens.Accent
                    else -> WbcWorkbenchTokens.Accent
                },
                radius = size.minDimension * 0.13f,
                center = point,
            )
            drawCircle(Color.White.copy(alpha = 0.82f), size.minDimension * 0.045f, point)
        }
        val arrow = Path().apply {
            moveTo(size.width * 0.69f, size.height * 0.49f)
            lineTo(size.width * 0.78f, size.height * 0.60f)
            lineTo(size.width * 0.64f, size.height * 0.62f)
        }
        drawPath(arrow, tint, style = Stroke(width = stroke))
    }
}

private sealed interface RootStatus {
    data object Loading : RootStatus
    data class Granted(val uid: String) : RootStatus
    data class Denied(val reason: String) : RootStatus
}

@Composable
private fun CloudPage(
    @Suppress("UNUSED_PARAMETER") backdrop: Backdrop,
    modifier: Modifier,
) {
    val context = LocalContext.current
    val clipboardManager = remember(context) {
        context.getSystemService(Context.CLIPBOARD_SERVICE) as ClipboardManager
    }
    val scope = rememberCoroutineScope()
    var slots by remember { mutableStateOf(CloudConfigStore.loadConfigs(context)) }
    var renameSlot by remember { mutableStateOf<CloudConfigSlot?>(null) }
    var pendingUploadSlot by remember { mutableStateOf<CloudConfigSlot?>(null) }
    var importMessage by remember { mutableStateOf<String?>(null) }
    var shareCodeDraft by remember { mutableStateOf("") }
    LaunchedEffect(importMessage) {
        if (importMessage != null) {
            delay(3000)
            importMessage = null
        }
    }
    val filePicker = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        val slot = pendingUploadSlot
        pendingUploadSlot = null
        if (slot != null && uri != null) {
            scope.launch {
                runCatching {
                    withContext(Dispatchers.IO) {
                        CloudConfigStore.saveUploadedFile(context, slot, uri)
                    }
                }.onSuccess {
                    slots = it
                    importMessage = "配方已送入远端舱：${slot.name}"
                }.onFailure {
                    importMessage = it.message ?: "配方入舱失败"
                }
            }
        }
    }

    Column(
        modifier = modifier,
        verticalArrangement = Arrangement.spacedBy(12.dp),
    ) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .padding(horizontal = 4.dp, vertical = 4.dp),
        ) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Column(modifier = Modifier.weight(1f)) {
                Text("远端配方舱", color = TextPrimary, fontSize = 24.sp, fontWeight = FontWeight.ExtraBold)
                    Spacer(Modifier.height(8.dp))
                Text("仅用于离线配方备份；native 运行配方只写 ${ShellUtils.NATIVE_CONFIG_PATH}。", color = TextSecondary, fontSize = 13.sp)
                }
                Text("${slots.count { it.filePath != null }} / 5", color = TextSecondary, fontSize = 16.sp, fontWeight = FontWeight.Bold)
            }
            Spacer(Modifier.height(14.dp))

            Row(
                modifier = Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Box(
                    modifier = Modifier
                        .weight(1f)
                        .clip(CellShapes.control(16.dp))
                        .background(ThemeStore.surfaceVariant)
                        .border(1.dp, DividerColor, CellShapes.control(16.dp)),
                ) {
                    BasicTextField(
                        value = shareCodeDraft,
                        onValueChange = { shareCodeDraft = it.filter(Char::isLetterOrDigit).take(5).uppercase() },
                        modifier = Modifier
                            .fillMaxWidth()
                            .padding(horizontal = 16.dp, vertical = 13.dp),
                        singleLine = true,
                        textStyle = TextStyle(
                            color = TextPrimary,
                            fontSize = 14.sp,
                            fontWeight = FontWeight.SemiBold,
                        ),
                        cursorBrush = SolidColor(HomeBlue),
                        keyboardOptions = KeyboardOptions(
                            keyboardType = KeyboardType.Ascii,
                            imeAction = ImeAction.Done,
                        ),
                        keyboardActions = KeyboardActions(
                            onDone = {
                                importMessage = CloudConfigStore.importByShareCode(context, shareCodeDraft)
                                    ?.let { "已通过接种码载入到 $it" } ?: "接种码无效"
                            },
                        ),
                        decorationBox = { innerTextField ->
                            if (shareCodeDraft.isBlank()) {
                                Text("输入 5 位接种码载入配方", color = TextSecondary, fontSize = 14.sp)
                            }
                            innerTextField()
                        },
                    )
                }
                Spacer(Modifier.width(10.dp))
                CloudMiniButton("载入配方") {
                    importMessage = CloudConfigStore.importByShareCode(context, shareCodeDraft)
                        ?.let { "已通过接种码载入到 $it" } ?: "接种码无效"
                }
            }
            Spacer(Modifier.height(14.dp))

            AnimatedVisibility(
                visible = importMessage != null,
                enter = expandVertically(
                    animationSpec = spring(stiffness = 420f, dampingRatio = 0.88f),
                ) + fadeIn(animationSpec = spring(stiffness = 420f, dampingRatio = 0.90f)),
                exit = shrinkVertically(
                    animationSpec = spring(stiffness = 420f, dampingRatio = 0.88f),
                ) + fadeOut(animationSpec = spring(stiffness = 420f, dampingRatio = 0.90f)),
            ) {
                CloudNotice(message = importMessage ?: "")
            }
            if (importMessage != null) {
                Spacer(Modifier.height(14.dp))
            }

            slots.chunked(2).forEach { slotRow ->
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.spacedBy(10.dp),
                ) {
                    slotRow.forEach { slot ->
                        CloudConfigRow(
                            clipboardManager = clipboardManager,
                            slot = slot,
                            onUpload = {
                                pendingUploadSlot = slot
                                filePicker.launch(arrayOf("*/*"))
                            },
                            onRename = { renameSlot = slot },
                            onDelete = {
                                slots = CloudConfigStore.delete(context, slot)
                                importMessage = null
                            },
                            onImport = {
                                scope.launch {
                                    val path = withContext(Dispatchers.IO) {
                                        CloudConfigStore.importToLocal(context, slot)
                                    }
                                    importMessage = if (path == null) "该配方舱尚无样本载体" else "配方已载入到 $path"
                                }
                            },
                            onExport = {
                                scope.launch {
                                    val result = runCatching {
                                        withContext(Dispatchers.IO) {
                                            CloudConfigStore.exportToRoot(slot)
                                        }
                                    }
                                    importMessage = result.getOrNull()
                                        ?.let { "配方样本已释放到 $it" }
                                        ?: (result.exceptionOrNull()?.message ?: "该配方舱尚无样本载体")
                                }
                            },
                            modifier = Modifier.weight(1f),
                        )
                    }
                    if (slotRow.size == 1) Spacer(Modifier.weight(1f))
                }
                Spacer(Modifier.height(10.dp))
            }
        }

    }

    renameSlot?.let { slot ->
        RenameCloudConfigDialog(
            initialName = slot.name,
            onDismiss = { renameSlot = null },
            onSave = { name ->
                slots = CloudConfigStore.rename(context, slot, name)
                renameSlot = null
            },
        )
    }
}

private fun generateRadarRoomNumber(): String =
    (100000 + Random.nextInt(900000)).toString()

@Composable
private fun HomeWebRadarCard(
    @Suppress("UNUSED_PARAMETER") backdrop: Backdrop,
    modifier: Modifier,
) {
    val context = LocalContext.current
    val clipboardManager = remember(context) {
        context.getSystemService(Context.CLIPBOARD_SERVICE) as ClipboardManager
    }
    var radarEnabled by remember(context) { mutableStateOf(WebRadarStateStore.loadEnabled(context)) }
    val radarUrl = remember(context) { WebRadarStateStore.radarUrl(context) }
    Column(
        modifier = modifier
            .clip(CellShapes.panel())
            .background(WbcWorkbenchTokens.Card)
            .border(1.dp, WbcWorkbenchTokens.Edge, CellShapes.panel())
            .padding(horizontal = 16.dp, vertical = 16.dp),
    ) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Box(
                modifier = Modifier
                    .size(46.dp)
                    .clip(CellShapes.icon)
                    .background(ThemeStore.tile(HomeBlue))
                    .border(1.dp, Color.White.copy(alpha = 0.72f), CellShapes.icon),
                contentAlignment = Alignment.Center,
            ) {
                CellRadarIcon(modifier = Modifier.size(28.dp), tint = HomeBlue)
            }
            Spacer(Modifier.width(12.dp))
            Column(modifier = Modifier.weight(1f)) {
                Text("细胞信标", color = TextPrimary, fontSize = 20.sp, fontWeight = FontWeight.ExtraBold)
                Spacer(Modifier.height(4.dp))
                Text(
                    if (radarEnabled) "活性链路已接通 · 坐标可共享" else "唤醒白细胞信标，建立协作链路",
                    color = TextSecondary,
                    fontSize = 12.sp,
                    maxLines = 1,
                    overflow = TextOverflow.Ellipsis,
                )
            }
            RadarInlineToggle(
                checked = radarEnabled,
                onCheckedChange = {
                    radarEnabled = it
                    WebRadarStateStore.saveEnabled(context, it)
                },
            )
        }
        Spacer(Modifier.height(14.dp))
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .clip(CellShapes.control())
                .background(WbcWorkbenchTokens.SurfaceAlt)
                .border(1.dp, WbcWorkbenchTokens.Divider, CellShapes.control())
                .padding(horizontal = 13.dp, vertical = 12.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            RadarStatusDot(enabled = radarEnabled)
            Spacer(Modifier.width(10.dp))
            Column(modifier = Modifier.weight(1f)) {
                Text(
                    if (radarEnabled) "信标已活跃" else "信标处于休眠",
                    color = TextPrimary,
                    fontSize = 14.sp,
                    fontWeight = FontWeight.ExtraBold,
                )
                Spacer(Modifier.height(3.dp))
                Text(
                    if (radarEnabled) "协作坐标与令牌由悬浮窗细胞链路承载" else "唤醒后将在悬浮窗生成细胞协作入口",
                    color = TextSecondary,
                    fontSize = 12.sp,
                )
            }
            CloudMiniButton("进入") {
                context.startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(radarUrl)))
            }
        }
        AnimatedVisibility(
            visible = radarEnabled,
            enter = fadeIn(animationSpec = tween(WbcWorkbenchTokens.MotionNormalMillis)),
            exit = fadeOut(animationSpec = tween(WbcWorkbenchTokens.MotionFastMillis)),
        ) {
            Column {
                Spacer(Modifier.height(12.dp))
                RadarShareRow(
                    label = "细胞链路",
                    value = radarUrl,
                    onCopy = {
                        clipboardManager.setPrimaryClip(ClipData.newPlainText("细胞信标", radarUrl))
                    },
                    onOpen = {
                        context.startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(radarUrl)))
                    },
                )
            }
        }
    }
}

@Composable
private fun RadarStatusDot(enabled: Boolean) {
    val color by animateColorAsState(
        targetValue = if (enabled) ReadyGreen else TextSecondary.copy(alpha = 0.58f),
        animationSpec = tween(180, easing = FastOutSlowInEasing),
        label = "radar-status-dot",
    )
    Canvas(modifier = Modifier.size(24.dp)) {
        drawBioMembrane(color, fillAlpha = 0.12f)
        val center = Offset(size.width / 2f, size.height / 2f)
        drawCircle(color, size.minDimension * 0.14f, center)
        drawCircle(WbcWorkbenchTokens.Accent, size.minDimension * 0.055f, center)
        drawCircle(WbcWorkbenchTokens.AccentHover, size.minDimension * 0.055f, Offset(size.width * 0.26f, size.height * 0.30f))
        drawCircle(WbcWorkbenchTokens.Accent, size.minDimension * 0.055f, Offset(size.width * 0.74f, size.height * 0.70f))
    }
}

@Composable
private fun RadarShareRow(
    label: String,
    value: String,
    onCopy: () -> Unit,
    onOpen: (() -> Unit)?,
) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .clip(CellShapes.reversePanel(20.dp))
            .background(ThemeStore.surfaceVariant.copy(alpha = 0.88f))
            .border(1.dp, Color.White.copy(alpha = 0.78f), CellShapes.reversePanel(20.dp))
            .border(1.dp, DividerColor.copy(alpha = 0.70f), CellShapes.reversePanel(20.dp))
            .padding(horizontal = 13.dp, vertical = 12.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Column(modifier = Modifier.weight(1f)) {
            Text(label, color = TextSecondary, fontSize = 12.sp, fontWeight = FontWeight.SemiBold)
            Spacer(Modifier.height(4.dp))
            Text(
                value,
                color = TextPrimary,
                fontSize = if (label == "协作坐标") 18.sp else 14.sp,
                fontWeight = FontWeight.ExtraBold,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
            )
        }
        Spacer(Modifier.width(10.dp))
        CloudMiniButton("提取", onCopy)
        if (onOpen != null) {
            Spacer(Modifier.width(8.dp))
            CloudMiniButton("进入", onOpen)
        }
    }
}

@Composable
private fun RadarInlineToggle(
    checked: Boolean,
    onCheckedChange: (Boolean) -> Unit,
) {
    val interactionSource = remember { MutableInteractionSource() }
    val pressed by interactionSource.collectIsPressedAsState()
    val haptic = LocalHapticFeedback.current
    val trackScale by animateFloatAsState(
        targetValue = if (pressed) 0.96f else 1f,
        animationSpec = spring(stiffness = 520f, dampingRatio = 0.78f),
        label = "radar-toggle-scale",
    )
    val activeProgress by animateFloatAsState(
        targetValue = if (checked) 1f else 0f,
        animationSpec = spring(stiffness = 340f, dampingRatio = 0.82f),
        label = "radar-toggle-active-progress",
    )
    val thumbOffset by animateDpAsState(
        targetValue = if (checked) 84.dp else 4.dp,
        animationSpec = spring(stiffness = 390f, dampingRatio = 0.72f),
        label = "radar-toggle-thumb-offset",
    )
    val trackStart by animateColorAsState(
        targetValue = if (checked) WbcWorkbenchTokens.AccentActive else Color(0xFFF4F0F4),
        animationSpec = spring(stiffness = 260f, dampingRatio = 0.88f),
        label = "radar-toggle-track-start",
    )
    val trackEnd by animateColorAsState(
        targetValue = if (checked) WbcWorkbenchTokens.Accent else Color(0xFFE5DDE4),
        animationSpec = spring(stiffness = 260f, dampingRatio = 0.88f),
        label = "radar-toggle-track-end",
    )
    val borderColor by animateColorAsState(
        targetValue = if (checked) Color(0xFFE5A1B3) else DividerColor,
        animationSpec = tween(260, easing = FastOutSlowInEasing),
        label = "radar-toggle-border",
    )
    val motion = rememberInfiniteTransition(label = "radar-toggle-cell-motion")
    val phase by motion.animateFloat(
        initialValue = 0f,
        targetValue = 1f,
        animationSpec = infiniteRepeatable(
            animation = tween(2800, easing = LinearEasing),
            repeatMode = RepeatMode.Restart,
        ),
        label = "radar-toggle-cell-phase",
    )

    Box(
        modifier = Modifier
            .size(width = 126.dp, height = 46.dp)
            .scale(trackScale)
            .clip(CellShapes.control(14.dp))
            .background(Brush.horizontalGradient(listOf(trackStart, trackEnd)))
            .border(1.dp, borderColor, CellShapes.control(14.dp))
            .clickable(
                interactionSource = interactionSource,
                indication = null,
                onClick = {
                    haptic.performHapticFeedback(HapticFeedbackType.LongPress)
                    onCheckedChange(!checked)
                },
            ),
    ) {
        Canvas(modifier = Modifier.fillMaxSize()) {
            val wave = Path().apply {
                moveTo(0f, size.height * 0.58f)
                cubicTo(
                    size.width * 0.24f,
                    size.height * (0.20f + phase * 0.08f),
                    size.width * 0.48f,
                    size.height * (0.86f - phase * 0.10f),
                    size.width,
                    size.height * 0.38f,
                )
            }
            drawPath(
                path = wave,
                color = Color.White.copy(alpha = 0.08f + activeProgress * 0.12f),
                style = Stroke(width = 1.dp.toPx()),
            )
            repeat(5) { index ->
                val progress = (phase + index * 0.21f) % 1f
                val y = size.height * (0.24f + (index % 3) * 0.25f)
                drawCircle(
                    color = Color.White.copy(alpha = activeProgress * (0.13f + index * 0.025f)),
                    radius = (1.1f + index % 2).dp.toPx(),
                    center = Offset(size.width * progress, y),
                )
            }
        }
        Text(
            text = "活跃",
            color = Color.White,
            fontSize = 11.sp,
            fontWeight = FontWeight.ExtraBold,
            modifier = Modifier
                .align(Alignment.CenterStart)
                .padding(start = 14.dp)
                .graphicsLayer { alpha = activeProgress },
        )
        Text(
            text = "休眠",
            color = TextSecondary,
            fontSize = 11.sp,
            fontWeight = FontWeight.Bold,
            modifier = Modifier
                .align(Alignment.CenterEnd)
                .padding(end = 14.dp)
                .graphicsLayer { alpha = 1f - activeProgress },
        )
        RadarCellThumb(
            enabled = checked,
            phase = phase,
            modifier = Modifier
                .offset(x = thumbOffset, y = 4.dp)
                .size(38.dp),
        )
    }
}

@Composable
private fun RadarCellThumb(
    enabled: Boolean,
    phase: Float,
    modifier: Modifier = Modifier,
) {
    val tint by animateColorAsState(
        targetValue = if (enabled) Color.White else Color(0xFF8B7D88),
        animationSpec = tween(240, easing = FastOutSlowInEasing),
        label = "radar-cell-thumb-tint",
    )
    val angle = phase * Math.PI.toFloat() * 2f
    Canvas(
        modifier = modifier.graphicsLayer {
            val breathe = if (enabled) kotlin.math.sin(angle) * 0.035f else 0f
            scaleX = 1f + breathe
            scaleY = 1f + breathe
            rotationZ = if (enabled) kotlin.math.sin(angle * 0.5f) * 3f else 0f
        },
    ) {
        drawBioMembrane(tint, fillAlpha = if (enabled) 0.92f else 0.72f)
        val nucleus = if (enabled) WbcWorkbenchTokens.Accent else Color(0xFFB4A8B1)
        drawCircle(nucleus, size.minDimension * 0.16f, Offset(size.width * 0.43f, size.height * 0.47f))
        drawCircle(
            if (enabled) WbcWorkbenchTokens.Accent else Color(0xFFC8BDC5),
            size.minDimension * 0.12f,
            Offset(size.width * 0.60f, size.height * 0.58f),
        )
        repeat(3) { index ->
            val particleAngle = angle + index * 2.09f
            val orbit = size.minDimension * 0.31f
            drawCircle(
                color = if (enabled) WbcWorkbenchTokens.AccentHover else Color(0xFFD8CFD6),
                radius = size.minDimension * 0.035f,
                center = Offset(
                    size.width * 0.5f + kotlin.math.cos(particleAngle) * orbit,
                    size.height * 0.5f + kotlin.math.sin(particleAngle) * orbit,
                ),
            )
        }
    }
}
@Composable
private fun CloudConfigRow(
    clipboardManager: ClipboardManager,
    slot: CloudConfigSlot,
    onUpload: () -> Unit,
    onRename: () -> Unit,
    onDelete: () -> Unit,
    onImport: () -> Unit,
    onExport: () -> Unit,
    modifier: Modifier = Modifier,
) {
    val occupied = slot.filePath != null
    val accent = if (occupied) WbcWorkbenchTokens.Accent else WbcWorkbenchTokens.Accent
    Column(
        modifier = modifier
            .height(268.dp)
            .clip(if (slot.index % 2 == 0) CellShapes.panel(22.dp) else CellShapes.reversePanel(22.dp))
            .background(ThemeStore.surfaceVariant.copy(alpha = 0.88f))
            .border(
                1.dp,
                accent.copy(alpha = if (occupied) 0.34f else 0.20f),
                if (slot.index % 2 == 0) CellShapes.panel(22.dp) else CellShapes.reversePanel(22.dp),
            )
            .padding(12.dp),
    ) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Box(
                modifier = Modifier
                    .size(30.dp)
                    .clip(CellShapes.icon)
                    .background(accent.copy(alpha = 0.14f)),
                contentAlignment = Alignment.Center,
            ) {
                Text(
                    "%02d".format(slot.index + 1),
                    color = accent,
                    fontSize = 11.sp,
                    fontWeight = FontWeight.ExtraBold,
                )
            }
            Spacer(Modifier.width(8.dp))
            Column(modifier = Modifier.weight(1f)) {
                Text(
                    slot.name,
                    color = TextPrimary,
                    fontSize = 14.sp,
                    fontWeight = FontWeight.ExtraBold,
                    maxLines = 1,
                    overflow = TextOverflow.Ellipsis,
                )
                Text(
                    if (occupied) "已装载" else "空舱位",
                    color = accent,
                    fontSize = 10.sp,
                    fontWeight = FontWeight.Bold,
                )
            }
        }
        Spacer(Modifier.height(12.dp))
        Text(
            slot.fileName ?: "等待配置文件",
            color = TextSecondary,
            fontSize = 11.sp,
            maxLines = 1,
            overflow = TextOverflow.Ellipsis,
        )
        Spacer(Modifier.height(7.dp))
        Box(
            modifier = Modifier
                .fillMaxWidth()
                .clip(CellShapes.control(10.dp))
                .background(accent.copy(alpha = 0.08f))
                .clickable {
                    slot.shareCode?.let {
                        clipboardManager.setPrimaryClip(ClipData.newPlainText("细胞配方接种码", it))
                    }
                }
                .padding(horizontal = 9.dp, vertical = 7.dp),
        ) {
            Text(
                slot.shareCode?.let { "共享 $it" } ?: "共享码未生成",
                color = if (occupied) TextPrimary else TextSecondary,
                fontSize = 11.sp,
                fontWeight = FontWeight.Bold,
                maxLines = 1,
            )
        }
        Spacer(Modifier.weight(1f))
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(6.dp),
        ) {
            CloudActionButton(
                text = "送入舱",
                modifier = Modifier.weight(1f),
                onClick = onUpload,
            )
            CloudActionButton(
                text = "载入",
                modifier = Modifier.weight(1f),
                onClick = onImport,
            )
        }
        Spacer(Modifier.height(6.dp))
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(6.dp),
        ) {
            CloudActionButton(
                text = "释放",
                modifier = Modifier.weight(1f),
                onClick = onExport,
            )
            CloudActionButton(
                text = "命名",
                modifier = Modifier.weight(1f),
                onClick = onRename,
            )
        }
        Spacer(Modifier.height(6.dp))
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(6.dp),
        ) {
            CloudActionButton(
                text = "采集码",
                modifier = Modifier.weight(1f),
                onClick = {
                    slot.shareCode?.let {
                        clipboardManager.setPrimaryClip(ClipData.newPlainText("细胞配方接种码", it))
                    }
                },
            )
            CloudActionButton(
                text = "清空舱",
                destructive = true,
                modifier = Modifier.weight(1f),
                onClick = onDelete,
            )
        }
    }
}

@Composable
private fun CloudNotice(message: String) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .clip(CellShapes.reversePanel(18.dp))
            .background(ThemeStore.tile(HomeBlue))
            .border(1.dp, Color(0xFFD5EAF8), CellShapes.reversePanel(18.dp))
            .padding(horizontal = 14.dp, vertical = 12.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Box(
            modifier = Modifier
                .size(8.dp)
                .clip(CircleShape)
                .background(HomeBlue),
        )
        Spacer(Modifier.width(10.dp))
        Text(
            message,
            color = TextPrimary,
            fontSize = 13.sp,
            fontWeight = FontWeight.Bold,
            letterSpacing = 0.sp,
        )
    }
}

@Composable
private fun CloudMiniButton(text: String, onClick: () -> Unit) {
    CloudMiniButton(text = text, modifier = Modifier, onClick = onClick)
}

@Composable
private fun CloudMiniButton(
    text: String,
    modifier: Modifier,
    onClick: () -> Unit,
) {
    val interactionSource = remember { MutableInteractionSource() }
    val pressed by interactionSource.collectIsPressedAsState()
    val pressScale by animateFloatAsState(
        targetValue = if (pressed) 0.94f else 1f,
        animationSpec = spring(stiffness = 560f, dampingRatio = 0.76f),
        label = "cloud-mini-button-scale",
    )
    val clickScale = remember { Animatable(1f) }
    val scope = rememberCoroutineScope()
    Text(
        text = text,
        modifier = modifier
            .scale(pressScale * clickScale.value)
            .clip(CellShapes.control(8.dp))
            .background(if (text == "清空舱") WbcWorkbenchTokens.DangerSoft else ThemeStore.surfaceVariant)
            .clickable(
                interactionSource = interactionSource,
                indication = null,
                onClick = {
                    scope.launch {
                        clickScale.snapTo(0.92f)
                        clickScale.animateTo(1f, spring(stiffness = 720f, dampingRatio = 0.58f))
                    }
                    onClick()
                },
            )
            .padding(horizontal = 10.dp, vertical = 7.dp),
        color = if (text == "清空舱") WbcWorkbenchTokens.Danger else TextPrimary,
        fontSize = 12.sp,
        fontWeight = FontWeight.Bold,
        letterSpacing = 0.sp,
        textAlign = TextAlign.Center,
    )
}

@Composable
private fun CloudActionButton(
    text: String,
    modifier: Modifier = Modifier,
    destructive: Boolean = false,
    onClick: () -> Unit,
) {
    val interactionSource = remember { MutableInteractionSource() }
    val pressed by interactionSource.collectIsPressedAsState()
    val pressScale by animateFloatAsState(
        targetValue = if (pressed) 0.965f else 1f,
        animationSpec = spring(stiffness = 560f, dampingRatio = 0.76f),
        label = "cloud-action-button-scale",
    )
    val clickScale = remember { Animatable(1f) }
    val scope = rememberCoroutineScope()
    Box(
        modifier = modifier
            .scale(pressScale * clickScale.value)
            .height(36.dp)
            .clip(CellShapes.control(12.dp))
            .background(if (destructive) WbcWorkbenchTokens.DangerSoft.copy(alpha = 0.62f) else ThemeStore.tile(HomeBlue))
            .border(
                width = 1.dp,
                color = if (destructive) WbcWorkbenchTokens.Danger.copy(alpha = 0.26f) else Color(0xFFD5EAF8),
                shape = CellShapes.control(12.dp),
            )
            .clickable(
                interactionSource = interactionSource,
                indication = null,
                onClick = {
                    scope.launch {
                        clickScale.snapTo(0.94f)
                        clickScale.animateTo(1f, spring(stiffness = 720f, dampingRatio = 0.58f))
                    }
                    onClick()
                },
            ),
        contentAlignment = Alignment.Center,
    ) {
        Text(
            text,
            color = if (destructive) WbcWorkbenchTokens.Danger else HomeBlue,
            fontSize = 14.sp,
            fontWeight = FontWeight.ExtraBold,
            letterSpacing = 0.sp,
        )
    }
}

@Composable
private fun RenameCloudConfigDialog(
    initialName: String,
    onDismiss: () -> Unit,
    onSave: (String) -> Unit,
) {
    var draft by remember(initialName) { mutableStateOf(initialName) }
    Dialog(onDismissRequest = onDismiss) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .shadow(26.dp, CellShapes.panel(30.dp))
                .clip(CellShapes.panel(30.dp))
                .background(ThemeStore.cardSurface)
                .border(1.dp, Color(0x33FFFFFF), CellShapes.panel(30.dp))
                .padding(20.dp),
        ) {
                Text("重命名远端配方舱", color = TextPrimary, fontSize = 18.sp, fontWeight = FontWeight.ExtraBold)
            Spacer(Modifier.height(14.dp))
            Box(
                modifier = Modifier
                    .fillMaxWidth()
                    .clip(CellShapes.control(12.dp))
                    .background(ThemeStore.chipFill)
                    .border(1.dp, Color(0x14000000), CellShapes.control(12.dp)),
            ) {
                BasicTextField(
                    value = draft,
                    onValueChange = { draft = it },
                    modifier = Modifier
                        .fillMaxWidth()
                        .padding(horizontal = 16.dp, vertical = 12.dp),
                    singleLine = true,
                    textStyle = TextStyle(
                        color = TextPrimary,
                        fontSize = 14.sp,
                        fontWeight = FontWeight.SemiBold,
                    ),
                    cursorBrush = SolidColor(HomeBlue),
                    keyboardOptions = KeyboardOptions(
                        keyboardType = KeyboardType.Text,
                        imeAction = ImeAction.Done,
                    ),
                    keyboardActions = KeyboardActions(
                        onDone = { onSave(draft) },
                    ),
                )
            }
            Spacer(Modifier.height(18.dp))
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.End,
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Text(
                    "返回配方舱",
                    modifier = Modifier
                        .clip(CellShapes.control(10.dp))
                        .clickable(onClick = onDismiss)
                        .padding(horizontal = 16.dp, vertical = 9.dp),
                    color = TextSecondary,
                    fontSize = 13.sp,
                    fontWeight = FontWeight.Bold,
                )
                Spacer(Modifier.width(10.dp))
                Text(
                    "写入名称",
                    modifier = Modifier
                        .clip(CellShapes.control(12.dp))
                        .background(TextPrimary)
                        .clickable { onSave(draft) }
                        .padding(horizontal = 18.dp, vertical = 9.dp),
                    color = Color.White,
                    fontSize = 13.sp,
                    fontWeight = FontWeight.Bold,
                )
            }
        }
    }
}

private fun formatBytes(bytes: Long): String {
    if (bytes <= 0L) return "-"
    val units = arrayOf("B", "KB", "MB", "GB")
    var value = bytes.toDouble()
    var unit = 0
    while (value >= 1024.0 && unit < units.lastIndex) {
        value /= 1024.0
        unit++
    }
    return if (unit == 0) {
        "${bytes} B"
    } else {
        String.format(Locale.US, "%.2f %s", value, units[unit])
    }
}

@Composable
private fun UserProfileScreen(
    bitmap: ImageBitmap,
    suPath: String,
    isLandscape: Boolean,
    bottomClearance: Dp,
    onSaveSuPath: (String) -> Unit,
    onOpenConfigManager: () -> Unit,
    modifier: Modifier = Modifier,
) {
    val context = LocalContext.current
    var kernel by remember { mutableStateOf<KernelInfo?>(null) }
    var rootStatus by remember { mutableStateOf<RootStatus>(RootStatus.Loading) }
    var showSuDialog by remember { mutableStateOf(false) }
    val totalRamGb = remember(context) { collectTotalRamGb(context) }
    val remaining = "本地运行"
    val profileName = "本机用户"
    val identityCode = "CELL-LOCAL"

    LaunchedEffect(suPath) {
        rootStatus = RootStatus.Loading
        val result = RootShell.checkRoot()
        rootStatus = if (result.exitCode == 0) {
            RootStatus.Granted(result.stdout.ifBlank { "?" })
        } else {
            RootStatus.Denied(result.stderr.ifBlank { "exit=${result.exitCode}" })
        }
    }
    LaunchedEffect(Unit) {
        kernel = KernelDetector.detect()
    }

    Column(
        modifier = modifier
            .verticalScroll(rememberScrollState())
            .padding(bottom = bottomClearance)
            .widthIn(max = if (isLandscape) 680.dp else androidx.compose.ui.unit.Dp.Unspecified),
    ) {
        Spacer(Modifier.height(if (isLandscape) 24.dp else 42.dp))
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
            verticalAlignment = Alignment.Bottom,
        ) {
            Column {
                Text(
                    text = "细胞档案",
                    color = TextPrimary,
                    fontSize = 28.sp,
                    fontWeight = FontWeight.Black,
                    letterSpacing = 0.sp,
                )
                Text(
                    text = "IDENTITY / LIVE NODE",
                    color = HomeBlue,
                    fontSize = 11.sp,
                    fontWeight = FontWeight.ExtraBold,
                    letterSpacing = 0.sp,
                )
            }
        }
        Spacer(Modifier.height(26.dp))

        ProfileIdentityBand(
            bitmap = bitmap,
            name = profileName,
            identityCode = identityCode,
            remaining = remaining,
        )

        Spacer(Modifier.height(30.dp))
        Text(
            text = "样本活性读数",
            color = TextSecondary,
            fontSize = 12.sp,
            fontWeight = FontWeight.ExtraBold,
            letterSpacing = 0.sp,
        )
        Spacer(Modifier.height(12.dp))
        Row(
            modifier = Modifier.fillMaxWidth(),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            ProfileMetric(
                label = "ROOT",
                value = when (val state = rootStatus) {
                    RootStatus.Loading -> "扫描中"
                    is RootStatus.Granted -> if (state.uid == "0") "已接通" else "UID ${state.uid}"
                    is RootStatus.Denied -> "未接通"
                },
                accent = if (rootStatus is RootStatus.Granted) ReadyGreen else Color(0xFFE05B6F),
                modifier = Modifier.weight(1f),
            )
            ProfileMetricDivider()
            ProfileMetric(
                label = "MEMORY",
                value = if (totalRamGb > 0) "%.1f GB".format(totalRamGb) else "--",
                accent = HomeBlue,
                modifier = Modifier.weight(1f),
            )
            ProfileMetricDivider()
            ProfileMetric(
                label = "KERNEL",
                value = kernel?.versionLabel ?: "扫描中",
                accent = WbcWorkbenchTokens.Accent,
                modifier = Modifier.weight(1f),
            )
        }

        Spacer(Modifier.height(30.dp))
        ProfileDeviceLine(kernel = kernel)

        Spacer(Modifier.height(34.dp))
        Text(
            text = "实验操作轨道",
            color = TextSecondary,
            fontSize = 12.sp,
            fontWeight = FontWeight.ExtraBold,
            letterSpacing = 0.sp,
        )
        Spacer(Modifier.height(8.dp))
        ProfileActionRow(
            index = "01",
            title = "核心样本",
            detail = "管理 WBC 运行配方与日志",
            action = "接入",
            accent = WbcWorkbenchTokens.Accent,
            onClick = onOpenConfigManager,
        )
        ProfileActionRow(
            index = "02",
            title = "权限通道",
            detail = "当前执行入口：$suPath",
            action = "重构",
            accent = HomeBlue,
            onClick = { showSuDialog = true },
        )
        Spacer(Modifier.height(28.dp))
    }

    if (showSuDialog) {
        SuPathDialog(
            initialPath = suPath,
            onDismiss = { showSuDialog = false },
            onSave = {
                onSaveSuPath(it)
                showSuDialog = false
            },
        )
    }
}

@Composable
private fun ProfileIdentityBand(
    bitmap: ImageBitmap,
    name: String,
    identityCode: String,
    remaining: String,
) {
    val motion = rememberInfiniteTransition(label = "profile-cell-motion")
    val breath by motion.animateFloat(
        initialValue = 0.96f,
        targetValue = 1.04f,
        animationSpec = infiniteRepeatable(
            animation = tween(2600, easing = FastOutSlowInEasing),
            repeatMode = RepeatMode.Reverse,
        ),
        label = "profile-cell-breath",
    )
    Row(
        modifier = Modifier.fillMaxWidth(),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Box(
            modifier = Modifier.size(92.dp),
            contentAlignment = Alignment.Center,
        ) {
            Canvas(
                modifier = Modifier
                    .fillMaxSize()
                    .scale(breath),
            ) {
                drawCircle(Color(0x229BCDDD), radius = size.minDimension * 0.49f)
                drawCircle(
                    color = HomeBlue.copy(alpha = 0.45f),
                    radius = size.minDimension * 0.45f,
                    style = Stroke(width = 2.dp.toPx()),
                )
                repeat(6) { index ->
                    val angle = index * Math.PI.toFloat() / 3f
                    drawCircle(
                        color = WbcWorkbenchTokens.AccentHover.copy(alpha = 0.62f),
                        radius = 2.2.dp.toPx(),
                        center = Offset(
                            center.x + kotlin.math.cos(angle) * size.minDimension * 0.43f,
                            center.y + kotlin.math.sin(angle) * size.minDimension * 0.43f,
                        ),
                    )
                }
            }
            Image(
                bitmap = bitmap,
                contentDescription = null,
                modifier = Modifier
                    .size(68.dp)
                    .clip(CellShapes.icon),
            )
        }
        Spacer(Modifier.width(18.dp))
        Column(modifier = Modifier.weight(1f)) {
            Text(
                text = name,
                color = TextPrimary,
                fontSize = 22.sp,
                fontWeight = FontWeight.Black,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
                letterSpacing = 0.sp,
            )
            Spacer(Modifier.height(4.dp))
            Text(
                text = identityCode,
                color = TextSecondary,
                fontSize = 12.sp,
                fontWeight = FontWeight.Bold,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
                letterSpacing = 0.sp,
            )
        }
        Column(horizontalAlignment = Alignment.End) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Box(
                    modifier = Modifier
                        .size(7.dp)
                        .clip(CircleShape)
                        .background(ReadyGreen),
                )
                Spacer(Modifier.width(6.dp))
                Text(
                    text = "ACTIVE",
                    color = ReadyGreen,
                    fontSize = 10.sp,
                    fontWeight = FontWeight.Black,
                    letterSpacing = 0.sp,
                )
            }
            Spacer(Modifier.height(8.dp))
            Text(
                text = remaining,
                color = TextPrimary,
                fontSize = 13.sp,
                fontWeight = FontWeight.Bold,
                letterSpacing = 0.sp,
            )
        }
    }
}

@Composable
private fun ProfileMetric(
    label: String,
    value: String,
    accent: Color,
    modifier: Modifier = Modifier,
) {
    Column(modifier = modifier.padding(vertical = 6.dp)) {
        Box(
            modifier = Modifier
                .width(28.dp)
                .height(3.dp)
                .background(accent),
        )
        Spacer(Modifier.height(10.dp))
        Text(
            text = value,
            color = TextPrimary,
            fontSize = 16.sp,
            fontWeight = FontWeight.Black,
            maxLines = 1,
            overflow = TextOverflow.Ellipsis,
            letterSpacing = 0.sp,
        )
        Spacer(Modifier.height(3.dp))
        Text(
            text = label,
            color = TextSecondary,
            fontSize = 9.sp,
            fontWeight = FontWeight.Bold,
            letterSpacing = 0.sp,
        )
    }
}

@Composable
private fun ProfileMetricDivider() {
    Box(
        modifier = Modifier
            .padding(horizontal = 12.dp)
            .width(1.dp)
            .height(56.dp)
            .background(DividerColor),
    )
}

@Composable
private fun ProfileDeviceLine(kernel: KernelInfo?) {
    val model = (Build.MODEL ?: Build.DEVICE).trim()
    val abi = Build.SUPPORTED_ABIS.firstOrNull() ?: "--"
    Row(
        modifier = Modifier.fillMaxWidth(),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Canvas(Modifier.size(48.dp)) {
            drawBioMembrane(HomeBlue, fillAlpha = 0.08f)
            drawCircle(WbcWorkbenchTokens.Accent, radius = size.minDimension * 0.11f, center = center)
        }
        Spacer(Modifier.width(14.dp))
        Column(modifier = Modifier.weight(1f)) {
            Text(
                text = model,
                color = TextPrimary,
                fontSize = 15.sp,
                fontWeight = FontWeight.ExtraBold,
                letterSpacing = 0.sp,
            )
            Spacer(Modifier.height(3.dp))
            Text(
                text = "Android ${Build.VERSION.RELEASE} / API ${Build.VERSION.SDK_INT} / $abi",
                color = TextSecondary,
                fontSize = 11.sp,
                fontWeight = FontWeight.Medium,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
                letterSpacing = 0.sp,
            )
        }
        Text(
            text = kernel?.seriesLabel ?: "系统探测中",
            color = HomeBlue,
            fontSize = 11.sp,
            fontWeight = FontWeight.Bold,
            letterSpacing = 0.sp,
        )
    }
}

@Composable
private fun ProfileActionRow(
    index: String,
    title: String,
    detail: String,
    action: String,
    accent: Color,
    onClick: () -> Unit,
) {
    val interactionSource = remember { MutableInteractionSource() }
    val pressed by interactionSource.collectIsPressedAsState()
    val scale by animateFloatAsState(
        targetValue = if (pressed) 0.985f else 1f,
        animationSpec = spring(stiffness = 620f, dampingRatio = 0.78f),
        label = "profile-action-scale-$index",
    )
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .scale(scale)
            .clickable(
                interactionSource = interactionSource,
                indication = null,
                onClick = onClick,
            )
            .padding(vertical = 18.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Text(
            text = index,
            color = accent,
            fontSize = 18.sp,
            fontWeight = FontWeight.Black,
            letterSpacing = 0.sp,
        )
        Spacer(Modifier.width(18.dp))
        Box(
            modifier = Modifier
                .width(2.dp)
                .height(40.dp)
                .background(accent.copy(alpha = 0.72f)),
        )
        Spacer(Modifier.width(16.dp))
        Column(modifier = Modifier.weight(1f)) {
            Text(
                text = title,
                color = TextPrimary,
                fontSize = 15.sp,
                fontWeight = FontWeight.ExtraBold,
                letterSpacing = 0.sp,
            )
            Spacer(Modifier.height(3.dp))
            Text(
                text = detail,
                color = TextSecondary,
                fontSize = 11.sp,
                fontWeight = FontWeight.Medium,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
                letterSpacing = 0.sp,
            )
        }
        Text(
            text = action,
            color = accent,
            fontSize = 12.sp,
            fontWeight = FontWeight.ExtraBold,
            letterSpacing = 0.sp,
        )
    }
    HorizontalDivider(color = DividerColor.copy(alpha = 0.72f), thickness = 1.dp)
}

@Composable
private fun SuPathDialog(
    initialPath: String,
    onDismiss: () -> Unit,
    onSave: (String) -> Unit,
) {
    var draft by remember(initialPath) { mutableStateOf(initialPath) }
    val dirty = draft.trim() != initialPath
    Dialog(onDismissRequest = onDismiss) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .shadow(26.dp, CellShapes.panel(30.dp))
                .clip(CellShapes.panel(30.dp))
                .background(ThemeStore.cardSurface)
                .border(1.dp, Color(0x33FFFFFF), CellShapes.panel(30.dp))
                .padding(20.dp),
        ) {
            Text(
                "重构 Root 执行入口",
                color = TextPrimary,
                fontSize = 18.sp,
                fontWeight = FontWeight.ExtraBold,
            )
            Spacer(Modifier.height(6.dp))
            Text(
                "Magisk / KernelSU / 私有 su 可指定绝对接入路径；留空使用基础 `su` 链路。",
                color = TextSecondary,
                fontSize = 12.sp,
            )
            Spacer(Modifier.height(16.dp))
            Box(
                modifier = Modifier
                    .fillMaxWidth()
                    .clip(CellShapes.control(12.dp))
                    .background(ThemeStore.chipFill)
                    .border(1.dp, Color(0x14000000), CellShapes.control(12.dp)),
            ) {
                BasicTextField(
                    value = draft,
                    onValueChange = { draft = it },
                    modifier = Modifier
                        .fillMaxWidth()
                        .padding(horizontal = 16.dp, vertical = 12.dp),
                    singleLine = true,
                    textStyle = TextStyle(
                        color = TextPrimary,
                        fontSize = 14.sp,
                        fontWeight = FontWeight.SemiBold,
                        fontFamily = androidx.compose.ui.text.font.FontFamily.Monospace,
                    ),
                    cursorBrush = SolidColor(HomeBlue),
                    keyboardOptions = KeyboardOptions(
                        keyboardType = KeyboardType.Ascii,
                        imeAction = ImeAction.Done,
                    ),
                    keyboardActions = KeyboardActions(
                        onDone = { if (dirty) onSave(draft) },
                    ),
                )
            }
            Spacer(Modifier.height(18.dp))
            Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                DialogPill(
                    modifier = Modifier.weight(1f),
                    text = "保持原入口",
                    textColor = TextSecondary,
                    fill = ThemeStore.chipFill,
                    onClick = onDismiss,
                )
                DialogPill(
                    modifier = Modifier.weight(1f),
                    text = "接入新入口",
                    textColor = Color.White,
                    fill = HomeBlue,
                    enabled = dirty,
                    onClick = { if (dirty) onSave(draft) },
                )
            }
        }
    }
}

@Composable
private fun DialogPill(
    modifier: Modifier,
    text: String,
    textColor: Color,
    fill: Color,
    enabled: Boolean = true,
    onClick: () -> Unit,
) {
    val interactionSource = remember { MutableInteractionSource() }
    val pressed by interactionSource.collectIsPressedAsState()
    val s by animateFloatAsState(
        targetValue = if (pressed) 0.96f else 1f,
        animationSpec = spring(stiffness = 520f, dampingRatio = 0.78f),
        label = "dialog-pill"
    )
    Box(
        modifier = modifier
            .height(42.dp)
            .scale(s)
            .clip(CellShapes.control(12.dp))
            .background(if (enabled) fill else fill.copy(alpha = 0.4f))
            .clickable(
                interactionSource = interactionSource,
                indication = null,
                enabled = enabled,
                onClick = onClick,
            ),
        contentAlignment = Alignment.Center,
    ) {
        Text(
            text,
            color = if (enabled) textColor else textColor.copy(alpha = 0.5f),
            fontSize = 14.sp,
            fontWeight = FontWeight.Bold,
        )
    }
}

private fun collectTotalRamGb(context: Context): Double {
    val am = context.getSystemService(Context.ACTIVITY_SERVICE) as? ActivityManager
        ?: return 0.0
    val info = ActivityManager.MemoryInfo()
    am.getMemoryInfo(info)
    return info.totalMem.toDouble() / (1024.0 * 1024.0 * 1024.0)
}

private fun androidx.compose.ui.graphics.drawscope.DrawScope.drawBioMembrane(
    tint: Color,
    fillAlpha: Float = 0.12f,
) {
    val w = size.width
    val h = size.height
    val membrane = Path().apply {
        moveTo(w * 0.50f, h * 0.08f)
        cubicTo(w * 0.67f, h * 0.03f, w * 0.76f, h * 0.15f, w * 0.86f, h * 0.22f)
        cubicTo(w * 0.96f, h * 0.34f, w * 0.88f, h * 0.45f, w * 0.93f, h * 0.57f)
        cubicTo(w * 0.86f, h * 0.76f, w * 0.69f, h * 0.92f, w * 0.53f, h * 0.87f)
        cubicTo(w * 0.34f, h * 0.96f, w * 0.20f, h * 0.82f, w * 0.14f, h * 0.68f)
        cubicTo(w * 0.03f, h * 0.54f, w * 0.15f, h * 0.40f, w * 0.10f, h * 0.28f)
        cubicTo(w * 0.22f, h * 0.12f, w * 0.37f, h * 0.16f, w * 0.50f, h * 0.08f)
        close()
    }
    drawPath(membrane, tint.copy(alpha = fillAlpha))
    drawPath(membrane, tint, style = Stroke(width = size.minDimension * 0.07f))
}

@Composable
private fun CoreLaunchIcon(modifier: Modifier = Modifier, tint: Color) {
    Canvas(modifier = modifier) {
        drawBioMembrane(tint, fillAlpha = 0.16f)
        val r = size.minDimension
        val deep = if (tint == Color.White) tint else WbcWorkbenchTokens.Text
        drawCircle(deep, r * 0.17f, Offset(size.width * 0.43f, size.height * 0.48f))
        drawCircle(deep.copy(alpha = 0.88f), r * 0.14f, Offset(size.width * 0.61f, size.height * 0.40f))
        drawCircle(deep.copy(alpha = 0.78f), r * 0.14f, Offset(size.width * 0.59f, size.height * 0.63f))
        drawCircle(WbcWorkbenchTokens.AccentHover, r * 0.055f, Offset(size.width * 0.80f, size.height * 0.27f))
    }
}

@Composable
private fun DriverLibraryIcon(modifier: Modifier = Modifier, tint: Color) {
    Canvas(modifier = modifier) {
        drawBioMembrane(tint, fillAlpha = 0.10f)
        val r = size.minDimension
        val points = listOf(
            Offset(size.width * 0.36f, size.height * 0.38f),
            Offset(size.width * 0.65f, size.height * 0.38f),
            Offset(size.width * 0.50f, size.height * 0.65f),
        )
        drawLine(tint.copy(alpha = 0.55f), points[0], points[1], r * 0.055f)
        drawLine(tint.copy(alpha = 0.55f), points[1], points[2], r * 0.055f)
        drawLine(tint.copy(alpha = 0.55f), points[2], points[0], r * 0.055f)
        points.forEachIndexed { index, point ->
            drawCircle(if (index == 1) WbcWorkbenchTokens.Accent else tint, r * 0.11f, point)
            drawCircle(Color.White.copy(alpha = 0.72f), r * 0.035f, point)
        }
    }
}

@Composable
private fun RuntimeConfigIcon(modifier: Modifier = Modifier, tint: Color) {
    Canvas(modifier = modifier) {
        drawBioMembrane(tint, fillAlpha = 0.10f)
        val r = size.minDimension
        val ys = listOf(0.34f, 0.50f, 0.66f)
        val knobs = listOf(0.39f, 0.65f, 0.49f)
        ys.forEachIndexed { index, y ->
            drawLine(tint, Offset(size.width * 0.25f, size.height * y), Offset(size.width * 0.75f, size.height * y), r * 0.055f)
            drawCircle(
                color = if (index == 1) WbcWorkbenchTokens.Accent else WbcWorkbenchTokens.Accent,
                radius = r * 0.09f,
                center = Offset(size.width * knobs[index], size.height * y),
            )
        }
    }
}

@Composable
private fun ChevronRightIcon(modifier: Modifier = Modifier, tint: Color) {
    Canvas(modifier = modifier) {
        val stroke = 3.dp.toPx()
        val path = Path().apply {
            moveTo(size.width * 0.36f, size.height * 0.22f)
            lineTo(size.width * 0.68f, size.height * 0.50f)
            lineTo(size.width * 0.36f, size.height * 0.78f)
        }
        drawPath(path, tint, style = Stroke(width = stroke))
    }
}

@Composable
private fun ControlCellIcon(modifier: Modifier = Modifier, tint: Color) {
    Canvas(modifier = modifier) {
        drawBioMembrane(tint, fillAlpha = 0.12f)
        val r = size.minDimension
        val center = Offset(size.width / 2f, size.height / 2f)
        drawCircle(WbcWorkbenchTokens.Accent, r * 0.16f, center)
        drawCircle(WbcWorkbenchTokens.Accent, r * 0.075f, center)
        val nodes = listOf(
            Offset(size.width * 0.50f, size.height * 0.22f),
            Offset(size.width * 0.78f, size.height * 0.50f),
            Offset(size.width * 0.50f, size.height * 0.78f),
            Offset(size.width * 0.22f, size.height * 0.50f),
        )
        nodes.forEachIndexed { index, point ->
            drawLine(tint.copy(alpha = 0.72f), center, point, r * 0.055f)
            drawCircle(if (index % 2 == 0) WbcWorkbenchTokens.AccentHover else tint, r * 0.065f, point)
        }
    }
}

@Preview(showBackground = true, showSystemUi = true)
@Composable
fun DopamineScreenPreview() {
    DopamineScreen()
}
