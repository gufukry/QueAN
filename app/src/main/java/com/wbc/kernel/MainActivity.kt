package com.wbc.kernel

import android.content.res.Configuration
import android.os.Bundle
import android.os.Build
import androidx.activity.ComponentActivity
import androidx.activity.SystemBarStyle
import androidx.activity.compose.BackHandler
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.compose.animation.AnimatedContent
import androidx.compose.animation.core.Animatable
import androidx.compose.animation.core.FastOutSlowInEasing
import androidx.compose.animation.core.LinearEasing
import androidx.compose.animation.core.RepeatMode
import androidx.compose.animation.core.animateFloat
import androidx.compose.animation.core.infiniteRepeatable
import androidx.compose.animation.core.rememberInfiniteTransition
import androidx.compose.animation.core.tween
import androidx.compose.animation.fadeIn
import androidx.compose.animation.fadeOut
import androidx.compose.animation.scaleIn
import androidx.compose.animation.scaleOut
import androidx.compose.animation.slideInHorizontally
import androidx.compose.animation.slideOutHorizontally
import androidx.compose.animation.togetherWith
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.graphics.nativeCanvas
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.core.splashscreen.SplashScreen.Companion.installSplashScreen
import com.wbc.kernel.ui.screen.DopamineScreen
import com.wbc.kernel.ui.screen.ConfigManagerScreen
import com.wbc.kernel.ui.screen.DriverFlashScreen
import com.wbc.kernel.ui.screen.RemoteUpdateDialog
import com.wbc.kernel.ui.screen.TerminalLaunch
import com.wbc.kernel.ui.screen.TerminalScreen
import com.wbc.kernel.ui.components.WhiteCellMotionBackground
import com.wbc.kernel.ui.theme.ThemeStore
import com.wbc.kernel.update.RemoteUpdateCheckResult
import com.wbc.kernel.update.RemoteUpdateInfo
import com.wbc.kernel.update.RemoteUpdateRepository
import com.wbc.kernel.ui.theme.TitanKernelTheme
import kotlinx.coroutines.coroutineScope
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import kotlin.math.cos
import kotlin.math.sin

private sealed interface RootScreen {
    data object Home : RootScreen
    data object ConfigManager : RootScreen
    data object DriverFlash : RootScreen
    data class Terminal(val launch: TerminalLaunch) : RootScreen
}

private fun RootScreen.depth(): Int = when (this) {
    RootScreen.Home -> 0
    RootScreen.ConfigManager, RootScreen.DriverFlash -> 1
    is RootScreen.Terminal -> 2
}

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        installSplashScreen()
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        requestMaximumRefreshRate()
        setContent {
            ThemeStore.SyncSystemDarkness()
            val isDark = ThemeStore.isDark
            LaunchedEffect(isDark) {
                // 跟随主题切换状态栏 / 导航栏对比度，避免深色背景下白字看不清。
                if (isDark) {
                    enableEdgeToEdge(
                        statusBarStyle = SystemBarStyle.dark(android.graphics.Color.TRANSPARENT),
                        navigationBarStyle = SystemBarStyle.dark(android.graphics.Color.TRANSPARENT),
                    )
                } else {
                    enableEdgeToEdge()
                }
            }
            var screen by remember { mutableStateOf<RootScreen>(RootScreen.Home) }
            var showIntro by remember { mutableStateOf(false) }
            var showUpdateDialog by remember { mutableStateOf(false) }
            var pendingUpdateInfo by remember { mutableStateOf<RemoteUpdateInfo?>(null) }

            // 更新检查挂在根页面，首次网络还没完全起来时重试两次，
            // 避免一次瞬时失败被静默吞掉后永远没有提示。
            LaunchedEffect(Unit) {
                val retryDelays = longArrayOf(0L, 1_500L, 5_000L)
                for (delayMs in retryDelays) {
                    if (delayMs > 0L) delay(delayMs)
                    when (val result = RemoteUpdateRepository.checkForUpdate()) {
                        is RemoteUpdateCheckResult.Available -> {
                            pendingUpdateInfo = result.info
                            showUpdateDialog = true
                            return@LaunchedEffect
                        }
                        is RemoteUpdateCheckResult.NoUpdate -> return@LaunchedEffect
                        is RemoteUpdateCheckResult.Failed -> {
                            // 仅在还有重试机会时继续；最终失败仍保持静默，避免离线启动被弹窗打断。
                        }
                    }
                }
            }

            LaunchedEffect(screen) {
                requestMaximumRefreshRate()
            }

            BackHandler(enabled = screen !is RootScreen.Home) {
                screen = RootScreen.Home
            }

            TitanKernelTheme(dynamicColor = false) {
            WhiteCellMotionBackground(modifier = Modifier.fillMaxSize()) {
                AnimatedContent(
                    targetState = screen,
                    modifier = Modifier.fillMaxSize(),
                    transitionSpec = {
                        fadeIn(animationSpec = tween(180)) togetherWith
                            fadeOut(animationSpec = tween(100))
                    },
                    label = "root-screen",
                    contentKey = { it::class }
                ) { current ->
                    when (current) {
                        is RootScreen.Home -> DopamineScreen(
                            onLaunchTerminal = { screen = RootScreen.Terminal(it) },
                            onLaunchDriverFlash = {
                                if (BuildConfig.BUNDLED_DRIVERS) screen = RootScreen.DriverFlash
                            },
                            onLaunchConfigManager = { screen = RootScreen.ConfigManager }
                        )
                        is RootScreen.ConfigManager -> ConfigManagerScreen(
                            onClose = { screen = RootScreen.Home }
                        )
                        is RootScreen.DriverFlash -> DriverFlashScreen(
                            onClose = { screen = RootScreen.Home },
                            onLaunchTerminal = { screen = RootScreen.Terminal(it) }
                        )
                        is RootScreen.Terminal -> TerminalScreen(
                            launch = current.launch,
                            onClose = { screen = RootScreen.Home }
                        )
                    }
                }

                if (showIntro) {
                    WhiteBloodCellIntroOverlay(onFinished = { showIntro = false })
                }
                if (showUpdateDialog) {
                    RemoteUpdateDialog(
                        initialInfo = pendingUpdateInfo,
                        onDismiss = {
                            showUpdateDialog = false
                            pendingUpdateInfo = null
                        },
                    )
                }
            }
            }
        }
    }

    override fun onResume() {
        super.onResume()
        requestMaximumRefreshRate()
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (hasFocus) {
            requestMaximumRefreshRate()
        }
    }

    override fun onConfigurationChanged(newConfig: Configuration) {
        super.onConfigurationChanged(newConfig)
        requestMaximumRefreshRate()
    }

    private fun requestMaximumRefreshRate() {
        applyMaximumRefreshRate()
        window.decorView.post { applyMaximumRefreshRate() }
        window.decorView.postDelayed({ applyMaximumRefreshRate() }, 300L)
    }

    private fun applyMaximumRefreshRate() {
        val display = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            display
        } else {
            @Suppress("DEPRECATION")
            windowManager.defaultDisplay
        } ?: return
        val bestMode = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M) {
            display.supportedModes.maxByOrNull { it.refreshRate }
        } else {
            null
        }
        val targetRefreshRate = bestMode?.refreshRate ?: display.refreshRate
        val attributes = window.attributes
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M && bestMode != null) {
            attributes.preferredDisplayModeId = bestMode.modeId
        }
        attributes.preferredRefreshRate = targetRefreshRate
        window.attributes = attributes
    }
}

@Composable
private fun WhiteBloodCellIntroOverlay(onFinished: () -> Unit) {
    val reveal = remember { Animatable(0f) }
    val deployment = remember { Animatable(0f) }
    val overlayAlpha = remember { Animatable(1f) }
    val motion = rememberInfiniteTransition(label = "startup-cell-motion")
    val motionPhase by motion.animateFloat(
        initialValue = 0f,
        targetValue = 1f,
        animationSpec = infiniteRepeatable(
            animation = tween(1800, easing = LinearEasing),
            repeatMode = RepeatMode.Restart,
        ),
        label = "startup-cell-phase",
    )
    val supportAlpha by motion.animateFloat(
        initialValue = 0.22f,
        targetValue = 1f,
        animationSpec = infiniteRepeatable(
            animation = tween(820, easing = FastOutSlowInEasing),
            repeatMode = RepeatMode.Reverse,
        ),
        label = "startup-support-fade",
    )

    LaunchedEffect(Unit) {
        coroutineScope {
            launch { reveal.animateTo(1f, tween(620, easing = FastOutSlowInEasing)) }
            launch { deployment.animateTo(1f, tween(2500, easing = FastOutSlowInEasing)) }
        }
        delay(180)
        overlayAlpha.animateTo(0f, tween(420, easing = FastOutSlowInEasing))
        onFinished()
    }

    val revealProgress = FastOutSlowInEasing.transform(reveal.value)
    val breathing = sin(motionPhase * Math.PI.toFloat() * 2f)
    val wobble = sin(motionPhase * Math.PI.toFloat() * 4f)

    Box(
        modifier = Modifier
            .fillMaxSize()
            .alpha(overlayAlpha.value),
        contentAlignment = Alignment.Center,
    ) {
        WhiteCellMotionBackground(
            modifier = Modifier.fillMaxSize(),
            dark = true,
        )
        Box(
            modifier = Modifier
                .fillMaxSize()
                .background(Color(0x663C1022)),
        )
        Column(
            horizontalAlignment = Alignment.CenterHorizontally,
        ) {
            Box(
                modifier = Modifier.size(258.dp),
                contentAlignment = Alignment.Center,
            ) {
                Canvas(
                    modifier = Modifier
                        .fillMaxSize()
                        .alpha(revealProgress * overlayAlpha.value),
                ) {
                    val ringProgress = (motionPhase * 1.7f) % 1f
                    val ringAlpha = (1f - ringProgress) * 0.42f
                    drawCircle(
                        color = Color(0xFFC3E2EE).copy(alpha = ringAlpha),
                        radius = size.minDimension * (0.30f + ringProgress * 0.19f),
                        style = Stroke(width = 2.dp.toPx()),
                    )
                }
                AnimatedWhiteCellMark(
                    revealProgress = revealProgress,
                    breathing = breathing,
                    wobble = wobble,
                )
            }

            Spacer(Modifier.height(12.dp))
            Text(
                text = "正在构建细胞培养环境",
                color = Color.White,
                fontSize = 14.sp,
                fontWeight = FontWeight.Bold,
            )
            Spacer(Modifier.height(11.dp))
            Box(
                modifier = Modifier
                    .width(238.dp)
                    .height(4.dp)
                    .background(Color.White.copy(alpha = 0.18f)),
            ) {
                Box(
                    modifier = Modifier
                        .fillMaxWidth(deployment.value.coerceIn(0f, 1f))
                        .height(4.dp)
                        .background(Color(0xFFC3E2EE)),
                )
            }
            Spacer(Modifier.height(9.dp))
            Text(
                text = "${(deployment.value * 100).toInt().coerceIn(0, 100)}%",
                color = Color.White.copy(alpha = 0.62f),
                fontSize = 11.sp,
                fontWeight = FontWeight.SemiBold,
            )
            Spacer(Modifier.height(26.dp))
            Text(
                text = "This project is technically supported by WBC.",
                modifier = Modifier
                    .alpha(supportAlpha * overlayAlpha.value)
                    .padding(horizontal = 24.dp),
                color = Color.White.copy(alpha = 0.76f),
                fontSize = 11.sp,
            )
        }
    }
}

@Composable
private fun AnimatedWhiteCellMark(
    revealProgress: Float,
    breathing: Float,
    wobble: Float,
) {
    val context = LocalContext.current
    val brandTypeface = remember(context) {
        runCatching {
            android.graphics.Typeface.createFromAsset(context.assets, "fonts/yousi.otf")
        }.getOrDefault(android.graphics.Typeface.DEFAULT_BOLD)
    }
    Canvas(
        modifier = Modifier
            .size(214.dp)
            .graphicsLayer {
                alpha = revealProgress
                scaleX = 0.72f + revealProgress * 0.28f + breathing * 0.035f
                scaleY = 0.72f + revealProgress * 0.28f - breathing * 0.018f
                rotationZ = (1f - revealProgress) * -5f + wobble * 1.8f
            },
    ) {
        val center = Offset(size.width / 2f, size.height / 2f)
        val radius = size.minDimension * 0.43f
        val membrane = Path()
        val pointCount = 28
        repeat(pointCount) { index ->
            val angle = Math.PI.toFloat() * 2f * index / pointCount
            val shapePulse = 1f +
                sin(angle * 3f + wobble * 1.4f) * 0.055f +
                cos(angle * 5f - breathing * 1.2f) * 0.028f
            val point = Offset(
                center.x + cos(angle) * radius * shapePulse,
                center.y + sin(angle) * radius * shapePulse,
            )
            if (index == 0) membrane.moveTo(point.x, point.y) else membrane.lineTo(point.x, point.y)
        }
        membrane.close()

        drawPath(
            path = membrane,
            color = Color(0xFF3C2755).copy(alpha = 0.42f),
            style = Stroke(width = radius * 0.052f),
        )
        drawPath(
            path = membrane,
            color = Color(0xFFC3E2EE),
            style = Stroke(width = radius * 0.037f),
        )

        // Match the launcher mark: a three-lobed nucleus tucked behind the first glyph.
        val nucleusRadius = radius * (0.205f + breathing * 0.008f)
        val nucleusOffsets = listOf(
            Offset(-radius * 0.60f, -radius * 0.02f),
            Offset(-radius * 0.30f, -radius * 0.12f),
            Offset(-radius * 0.42f, radius * 0.21f),
        )
        val nucleusDrift = Offset(wobble * radius * 0.025f, breathing * radius * 0.012f)
        val nucleusPoints = nucleusOffsets.map { center + it + nucleusDrift }
        nucleusPoints.zipWithNext().forEach { (start, end) ->
            drawLine(
                color = Color(0xFF3C2755),
                start = start,
                end = end,
                strokeWidth = nucleusRadius * 0.80f,
            )
            drawLine(
                color = Color(0xFF6F489B),
                start = start,
                end = end,
                strokeWidth = nucleusRadius * 0.53f,
            )
        }
        nucleusPoints.forEach { point ->
            drawCircle(Color(0xFF3C2755), nucleusRadius, point)
            drawCircle(Color(0xFF6F489B), nucleusRadius * 0.76f, point)
        }

        repeat(14) { index ->
            val angle = index * 2.21f + wobble * 0.24f
            val orbit = radius * (0.52f + (index % 3) * 0.09f)
            val drift = Offset(
                wobble * radius * (0.018f + index * 0.002f),
                breathing * radius * (if (index % 2 == 0) -0.014f else 0.010f),
            )
            drawCircle(
                color = if (index % 2 == 0) Color(0xFFB94A68) else Color(0xFF6F489B),
                radius = radius * (0.018f + (index % 4) * 0.004f),
                center = center + drift + Offset(cos(angle) * orbit, sin(angle) * orbit),
                alpha = 0.72f,
            )
        }

        val textSize = radius * 0.57f
        val textPaint = android.graphics.Paint(android.graphics.Paint.ANTI_ALIAS_FLAG).apply {
            typeface = brandTypeface
            textAlign = android.graphics.Paint.Align.CENTER
            this.textSize = textSize
            letterSpacing = 0f
            strokeJoin = android.graphics.Paint.Join.ROUND
        }
        val metrics = textPaint.fontMetrics
        val baseline = center.y + radius * 0.07f - (metrics.ascent + metrics.descent) / 2f
        drawContext.canvas.nativeCanvas.apply {
            textPaint.style = android.graphics.Paint.Style.STROKE
            textPaint.strokeWidth = radius * 0.033f
            textPaint.color = android.graphics.Color.rgb(60, 39, 85)
            drawText("白细胞", center.x, baseline, textPaint)
            textPaint.style = android.graphics.Paint.Style.FILL
            textPaint.color = android.graphics.Color.WHITE
            drawText("白细胞", center.x, baseline, textPaint)
        }
    }
}
