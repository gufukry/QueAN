package com.wbc.kernel.ui.components

import com.wbc.kernel.ui.theme.WbcWorkbenchTokens

import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import android.graphics.BitmapFactory
import androidx.compose.animation.core.animateFloatAsState
import androidx.compose.animation.core.spring
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.interaction.collectIsPressedAsState
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.produceState
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.scale
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.compose.ui.window.Dialog
import com.wbc.kernel.util.QqAvatarCandidate
import com.wbc.kernel.util.QqAvatarStore
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext

private val AvatarBlue = WbcWorkbenchTokens.Accent
private val AvatarText = WbcWorkbenchTokens.Text
private val AvatarSubtle = WbcWorkbenchTokens.Muted
private val AvatarBorder = Color(0x99C3E2EE)

@Composable
fun QqAvatarImage(
    avatarPath: String?,
    fallbackBitmap: ImageBitmap,
    size: Dp,
    modifier: Modifier = Modifier,
    onClick: (() -> Unit)? = null,
) {
    val bitmap = rememberImageBitmap(avatarPath) ?: fallbackBitmap
    val interactionSource = remember { MutableInteractionSource() }
    val pressed by interactionSource.collectIsPressedAsState()
    val scale by animateFloatAsState(
        targetValue = if (pressed && onClick != null) 0.96f else 1f,
        animationSpec = spring(stiffness = 520f, dampingRatio = 0.78f),
        label = "avatar-press",
    )
    var avatarModifier = modifier
        .size(size)
        .scale(scale)
        .clip(CircleShape)
        .background(Color.White.copy(alpha = 0.42f))
        .border(2.dp, AvatarBorder, CircleShape)
    if (onClick != null) {
        avatarModifier = avatarModifier.clickable(
            interactionSource = interactionSource,
            indication = null,
            onClick = onClick,
        )
    }
    Image(
        bitmap = bitmap,
        contentDescription = null,
        modifier = avatarModifier,
        contentScale = ContentScale.Crop,
    )
}

@Composable
fun QqAvatarPickerDialog(
    store: QqAvatarStore,
    fallbackBitmap: ImageBitmap,
    allowCustomUpload: Boolean = false,
    onDismiss: () -> Unit,
) {
    val scope = rememberCoroutineScope()
    var loading by remember { mutableStateOf(true) }
    var error by remember { mutableStateOf<String?>(null) }
    var candidates by remember { mutableStateOf<List<QqAvatarCandidate>>(emptyList()) }
    val selectedAvatarPath by store.selectedAvatarPath.collectAsState()
    val customAvatarLauncher = rememberLauncherForActivityResult(
        contract = ActivityResultContracts.GetContent(),
    ) { uri ->
        if (uri == null) return@rememberLauncherForActivityResult
        scope.launch {
            runCatching { store.selectCustomAvatar(uri) }
                .onSuccess { onDismiss() }
                .onFailure { error = it.message ?: "身份图谱写入失败" }
        }
    }

    LaunchedEffect(Unit) {
        loading = true
        error = null
        candidates = runCatching { store.scanQqAvatars() }
            .onFailure { error = it.message ?: "身份图谱扫描失败" }
            .getOrDefault(emptyList())
        loading = false
    }

    Dialog(onDismissRequest = onDismiss) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .heightIn(max = 520.dp)
                .clip(CellShapes.panel(28.dp))
                .background(Color(0xFAFFFFFF))
                .border(1.dp, Color(0x33FFFFFF), CellShapes.panel(28.dp))
                .padding(20.dp),
        ) {
            Text(
                "选择身份图谱",
                color = AvatarText,
                fontSize = 18.sp,
                fontWeight = FontWeight.ExtraBold,
            )
            Spacer(Modifier.height(6.dp))
            Text(
                if (loading) "正在读取本机身份图谱" else "点击图谱后接入当前细胞身份",
                color = AvatarSubtle,
                fontSize = 12.sp,
            )
            if (allowCustomUpload) {
                Spacer(Modifier.height(12.dp))
                AvatarUploadAction(
                    text = "注入自定义图谱",
                    onClick = { customAvatarLauncher.launch("image/*") },
                )
            }
            if (selectedAvatarPath != null) {
                Spacer(Modifier.height(10.dp))
                AvatarUploadAction(
                    text = "清除已接入图谱",
                    textColor = WbcWorkbenchTokens.Danger,
                    fill = WbcWorkbenchTokens.DangerSoft.copy(alpha = 0.62f),
                    border = Color(0x22E5484D),
                    onClick = {
                        scope.launch {
                            store.clearSelectedAvatar()
                            onDismiss()
                        }
                    },
                )
            }
            Spacer(Modifier.height(18.dp))

            when {
                loading -> {
                    Box(
                        modifier = Modifier
                            .fillMaxWidth()
                            .height(132.dp),
                        contentAlignment = Alignment.Center,
                    ) {
                        CircularProgressIndicator(color = AvatarBlue, strokeWidth = 2.4.dp)
                    }
                }
                candidates.isEmpty() -> {
                    Column(horizontalAlignment = Alignment.CenterHorizontally) {
                        QqAvatarImage(
                            avatarPath = null,
                            fallbackBitmap = fallbackBitmap,
                            size = 84.dp,
                        )
                        Spacer(Modifier.height(12.dp))
                        Text(
                            error ?: "未找到可用身份图谱",
                            color = AvatarSubtle,
                            fontSize = 13.sp,
                        )
                    }
                }
                else -> {
                    Column(
                        modifier = Modifier
                            .fillMaxWidth()
                            .verticalScroll(rememberScrollState()),
                        verticalArrangement = Arrangement.spacedBy(14.dp),
                    ) {
                        candidates.chunked(3).forEach { row ->
                            Row(
                                modifier = Modifier.fillMaxWidth(),
                                horizontalArrangement = Arrangement.SpaceEvenly,
                                verticalAlignment = Alignment.CenterVertically,
                            ) {
                                row.forEach { candidate ->
                                    Column(
                                        horizontalAlignment = Alignment.CenterHorizontally,
                                    ) {
                                        QqAvatarImage(
                                            avatarPath = candidate.localPath,
                                            fallbackBitmap = fallbackBitmap,
                                            size = 72.dp,
                                            onClick = {
                                                scope.launch {
                                                    store.selectAvatar(candidate)
                                                    onDismiss()
                                                }
                                            },
                                        )
                                        Spacer(Modifier.height(6.dp))
                                        Text(
                                            candidate.label,
                                            color = AvatarSubtle,
                                            fontSize = 11.sp,
                                            maxLines = 1,
                                        )
                                    }
                                }
                                repeat(3 - row.size) { Spacer(Modifier.width(72.dp)) }
                            }
                        }
                    }
                }
            }
        }
    }
}

@Composable
private fun AvatarUploadAction(
    text: String,
    textColor: Color = AvatarText,
    fill: Color = Color(0xFFF7F7F8),
    border: Color = Color(0xFFE4E4E6),
    onClick: () -> Unit,
) {
    val interactionSource = remember { MutableInteractionSource() }
    val pressed by interactionSource.collectIsPressedAsState()
    val scale by animateFloatAsState(
        targetValue = if (pressed) 0.97f else 1f,
        animationSpec = spring(stiffness = 520f, dampingRatio = 0.78f),
        label = "avatar-upload-press",
    )
    Box(
        modifier = Modifier
            .fillMaxWidth()
            .height(42.dp)
            .scale(scale)
            .clip(CellShapes.control(16.dp))
            .background(fill)
            .border(1.dp, border, CellShapes.control(16.dp))
            .clickable(
                interactionSource = interactionSource,
                indication = null,
                onClick = onClick,
            ),
        contentAlignment = Alignment.Center,
    ) {
        Text(
            text,
            color = textColor,
            fontSize = 13.sp,
            fontWeight = FontWeight.Bold,
        )
    }
}

@Composable
private fun rememberImageBitmap(path: String?): ImageBitmap? {
    val bitmap by produceState<ImageBitmap?>(initialValue = null, path) {
        value = withContext(Dispatchers.IO) {
            path?.let { BitmapFactory.decodeFile(it)?.asImageBitmap() }
        }
    }
    return bitmap
}
