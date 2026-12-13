package com.wbc.kernel.util

import android.content.Context
import android.content.SharedPreferences
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.net.Uri
import android.os.Process
import java.io.File
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.withContext
import org.json.JSONObject

data class QqAvatarCandidate(
    val sourcePath: String,
    val localPath: String,
    val label: String,
)

private data class ScannedAvatar(
    val candidate: QqAvatarCandidate,
    val modifiedAt: Long,
)

class QqAvatarStore(context: Context) {

    private val appContext = context.applicationContext
    private val prefs: SharedPreferences =
        appContext.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
    private val previewDir = File(appContext.cacheDir, "qq_avatar_candidates")
    private var cachedCandidates: List<QqAvatarCandidate> = emptyList()
    private var cachedAtMs: Long = 0L

    private val _selectedAvatarPath = MutableStateFlow(loadSelectedAvatarPath())
    val selectedAvatarPath: StateFlow<String?> = _selectedAvatarPath.asStateFlow()

    suspend fun scanQqAvatars(): List<QqAvatarCandidate> = withContext(Dispatchers.IO) {
        val now = System.currentTimeMillis()
        if (cachedAtMs > 0L && now - cachedAtMs < CACHE_TTL_MS &&
            cachedCandidates.all { File(it.localPath).isFile && isReadableImage(it.localPath) }
        ) {
            return@withContext cachedCandidates
        }

        previewDir.deleteRecursively()
        previewDir.mkdirs()

        val rootCandidates = listOf(
            "/storage/emulated/0/Android/data/com.tencent.mobileqq/Tencent/MobileQQ",
            "/storage/emulated/0/Android/data/com.tencent.mobileqq/Tencent/MobileQQ/portrait",
            "/storage/emulated/0/Android/data/com.tencent.mobileqq/Tencent/MobileQQ/head",
            "/storage/emulated/0/Android/media/com.tencent.mobileqq/Tencent/MobileQQ",
            "/storage/emulated/0/Android/media/com.tencent.mobileqq/Tencent/MobileQQ/portrait",
            "/storage/emulated/0/Android/media/com.tencent.mobileqq/Tencent/MobileQQ/head",
            "/storage/emulated/0/Tencent/MobileQQ",
            "/storage/emulated/0/Tencent/MobileQQ/portrait",
            "/storage/emulated/0/Tencent/MobileQQ/head",
            "/storage/emulated/0/Android/data/com.tencent.tim/Tencent/MobileQQ",
            "/storage/emulated/0/Android/media/com.tencent.tim/Tencent/MobileQQ",
            "/storage/emulated/0/Android/data/com.tencent.mobileqqi/Tencent/MobileQQ",
            "/storage/emulated/0/Android/media/com.tencent.mobileqqi/Tencent/MobileQQ",
            "/data/media/0/Android/data/com.tencent.mobileqq/Tencent/MobileQQ",
            "/data/media/0/Android/media/com.tencent.mobileqq/Tencent/MobileQQ",
            "/data/media/0/Tencent/MobileQQ",
            "/sdcard/Android/data/com.tencent.mobileqq/Tencent/MobileQQ",
            "/sdcard/Android/data/com.tencent.mobileqq/Tencent/MobileQQ/portrait",
            "/sdcard/Android/data/com.tencent.mobileqq/Tencent/MobileQQ/head",
            "/sdcard/Android/media/com.tencent.mobileqq/Tencent/MobileQQ",
            "/sdcard/Android/media/com.tencent.mobileqq/Tencent/MobileQQ/portrait",
            "/sdcard/Android/media/com.tencent.mobileqq/Tencent/MobileQQ/head",
            "/sdcard/Tencent/MobileQQ",
            "/sdcard/Tencent/MobileQQ/portrait",
            "/sdcard/Tencent/MobileQQ/head",
            "/sdcard/Android/data/com.tencent.tim/Tencent/MobileQQ",
            "/sdcard/Android/media/com.tencent.tim/Tencent/MobileQQ",
        ).distinct()

        val rootArgs = rootCandidates.joinToString(" ") { it.shellQuoted() }
        val uid = Process.myUid()
        val cachePath = previewDir.absolutePath
        val command = """
            cache=${cachePath.shellQuoted()}
            rm -rf "${'$'}cache" && mkdir -p "${'$'}cache"
            uin=
            avatar=
            avatar_mtime=0
            avatar_priority=0
            visited=0
            is_uin_candidate() {
              case "${'$'}1" in
                ''|0*) return 1 ;;
                *[!0-9]*) return 1 ;;
              esac
              len=${'$'}{#1}
              [ "${'$'}len" -ge 5 ] && [ "${'$'}len" -le 12 ]
            }
            has_image_ext() {
              ext="${'$'}{1##*.}"
              ext="${'$'}{ext%_}"
              case "${'$'}ext" in
                png|PNG|jpg|JPG|jpeg|JPEG|webp|WEBP) return 0 ;;
                *) case "${'$'}1" in *.*) return 1 ;; *) return 0 ;; esac ;;
              esac
            }
            is_avatar_cache_path() {
              case "${'$'}1" in
                */tencent/mobileqq/portrait/cache/*) return 0 ;;
                */tencent/mobileqq/portrait/fhdavatar/*) return 0 ;;
                */tencent/mobileqq/head/_ssohd/*) return 0 ;;
                */tencent/mobileqq/head/_hd/*) return 0 ;;
                */tencent/mobileqq/*/portrait/cache/*) return 0 ;;
                */tencent/mobileqq/*/portrait/fhdavatar/*) return 0 ;;
                */tencent/mobileqq/*/head/_ssohd/*) return 0 ;;
                */tencent/mobileqq/*/head/_hd/*) return 0 ;;
                *) return 1 ;;
              esac
            }
            is_blocked_avatar_path() {
              case "${'$'}1" in
                */app_.profilecard/*|*/qvip*|*/vas_*|*/cmshow*|*/apollo*|*/troop_*|*/new_troop_*|*/emoticon_*|*/ai_avatar_keyword*) return 0 ;;
                *) return 1 ;;
              esac
            }
            avatar_priority_for() {
              case "${'$'}1" in
                */tencent/mobileqq/portrait/cache/*) echo 400 ;;
                */tencent/mobileqq/portrait/fhdavatar/*) echo 300 ;;
                */tencent/mobileqq/head/_ssohd/*) echo 200 ;;
                */tencent/mobileqq/head/_hd/*) echo 100 ;;
                *) echo 0 ;;
              esac
            }
            scan_dir() {
              dir="${'$'}1"
              depth="${'$'}2"
              [ "${'$'}depth" -lt 0 ] && return
              [ "${'$'}avatar_priority" -ge 400 ] && return
              visited=${'$'}((visited + 1))
              [ "${'$'}visited" -gt 6000 ] && return
              [ -d "${'$'}dir" ] || return
              for child in "${'$'}dir"/*; do
                [ -e "${'$'}child" ] || continue
                name="${'$'}{child##*/}"
                if [ "${'$'}name" = "." ] || [ "${'$'}name" = ".." ]; then
                  continue
                fi
                if [ -d "${'$'}child" ]; then
                  if [ -z "${'$'}uin" ] && is_uin_candidate "${'$'}name"; then
                    uin="${'$'}name"
                  fi
                  if [ "${'$'}depth" -gt 0 ]; then
                    scan_dir "${'$'}child" ${'$'}((depth - 1))
                  fi
                  [ "${'$'}avatar_priority" -ge 400 ] && return
                  [ "${'$'}visited" -gt 6000 ] && return
                  continue
                fi
                [ -f "${'$'}child" ] || continue
                has_image_ext "${'$'}name" || continue
                bytes=${'$'}(wc -c < "${'$'}child" 2>/dev/null || echo 0)
                [ "${'$'}bytes" -gt 0 ] || continue
                [ "${'$'}bytes" -le 5242880 ] || continue
                lower=${'$'}(printf '%s' "${'$'}child" | tr '[:upper:]' '[:lower:]')
                is_avatar_cache_path "${'$'}lower" || continue
                is_blocked_avatar_path "${'$'}lower" && continue
                priority=${'$'}(avatar_priority_for "${'$'}lower")
                modified=${'$'}(stat -c %Y "${'$'}child" 2>/dev/null || echo 0)
                uin_match=0
                if [ -n "${'$'}uin" ]; then
                  case "${'$'}lower" in *"${'$'}uin"*) uin_match=1 ;; esac
                fi
                replace=0
                if [ -z "${'$'}avatar" ]; then
                  replace=1
                elif [ "${'$'}priority" -gt "${'$'}avatar_priority" ]; then
                  replace=1
                elif [ "${'$'}uin_match" -eq 1 ]; then
                  case "${'$'}avatar" in *"${'$'}uin"*) ;; *) replace=1 ;; esac
                elif [ "${'$'}priority" -eq "${'$'}avatar_priority" ] && [ "${'$'}modified" -gt "${'$'}avatar_mtime" ]; then
                  replace=1
                fi
                if [ "${'$'}replace" -eq 1 ]; then
                  avatar="${'$'}child"
                  avatar_mtime="${'$'}modified"
                  avatar_priority="${'$'}priority"
                  [ "${'$'}avatar_priority" -ge 400 ] && return
                fi
              done
            }
            for root in $rootArgs; do
              [ -d "${'$'}root" ] || continue
              scan_dir "${'$'}root" 5
              [ "${'$'}avatar_priority" -ge 400 ] && break
              [ "${'$'}visited" -gt 6000 ] && break
            done
            [ -n "${'$'}avatar" ] || exit 0
            ext="${'$'}{avatar##*.}"
            ext="${'$'}{ext%_}"
            case "${'$'}ext" in
              png|PNG) ext=png ;;
              jpg|JPG|jpeg|JPEG) ext=jpg ;;
              webp|WEBP) ext=webp ;;
              *) ext=jpg ;;
            esac
            dst="${'$'}cache/avatar_0.${'$'}ext"
            cp "${'$'}avatar" "${'$'}dst" 2>/dev/null || exit 0
            chown $uid:$uid "${'$'}dst" 2>/dev/null || true
            chmod 600 "${'$'}dst" 2>/dev/null || true
            printf '%s\t%s\t%s\n' "${'$'}avatar_mtime" "${'$'}avatar" "${'$'}dst"
        """.trimIndent()

        val result = ShellUtils.execRoot(command)
        if (result.exitCode != 0 || result.stdout.isBlank()) {
            cachedCandidates = emptyList()
            cachedAtMs = now
            return@withContext emptyList()
        }

        val scanned = result.stdout
            .lineSequence()
            .mapNotNull { line ->
                val parts = line.split('\t', limit = 3)
                if (parts.size != 3) return@mapNotNull null
                val modified = parts[0].trim().toLongOrNull() ?: 0L
                val source = parts[1].trim()
                val local = parts[2].trim()
                if (!isReadableImage(local)) return@mapNotNull null
                ScannedAvatar(
                    candidate = QqAvatarCandidate(
                        sourcePath = source,
                        localPath = local,
                        label = labelFor(source),
                    ),
                    modifiedAt = modified,
                )
            }
            .distinctBy { it.candidate.sourcePath }
            .sortedByDescending { it.modifiedAt }
            .toList()
        val candidates = scanned.map { it.candidate }
        cachedCandidates = candidates
        cachedAtMs = now
        candidates
    }

    suspend fun selectAvatar(candidate: QqAvatarCandidate) = withContext(Dispatchers.IO) {
        val ext = candidate.localPath.substringAfterLast('.', "png").lowercase()
            .let { if (it in setOf("png", "jpg", "jpeg", "webp")) it else "png" }
        val target = File(appContext.filesDir, "selected_qq_avatar_${System.currentTimeMillis()}.$ext")
        File(candidate.localPath).copyTo(target, overwrite = true)
        persistSelectedAvatar(target, candidate.sourcePath)
        syncNativeIdentity(username = null, userId = null, sourcePath = candidate.sourcePath, avatarPath = target.absolutePath)
    }

    suspend fun syncSelectedAvatarToNative(username: String? = null, userId: String? = null) = withContext(Dispatchers.IO) {
        var avatarPath = _selectedAvatarPath.value
        var sourcePath = prefs.getString(KEY_SELECTED_SOURCE_PATH, null)
        if (avatarPath == null) {
            scanQqAvatars().firstOrNull()?.let { candidate ->
                selectAvatar(candidate)
                avatarPath = _selectedAvatarPath.value
                sourcePath = candidate.sourcePath
            }
        }
        syncNativeIdentity(username = username, userId = userId, sourcePath = sourcePath, avatarPath = avatarPath)
    }

    suspend fun selectCustomAvatar(uri: Uri) = withContext(Dispatchers.IO) {
        val ext = customAvatarExtension(uri)
        val target = File(appContext.filesDir, "selected_custom_avatar_${System.currentTimeMillis()}.$ext")
        val input = appContext.contentResolver.openInputStream(uri)
            ?: throw IllegalArgumentException("无法读取头像文件")
        input.use { source ->
            target.outputStream().use { output ->
                source.copyTo(output)
            }
        }
        if (!isReadableImage(target.absolutePath)) {
            runCatching { target.delete() }
            throw IllegalArgumentException("请选择图片文件")
        }
        persistSelectedAvatar(target, "custom")
        syncNativeIdentity(username = null, userId = null, sourcePath = "custom", avatarPath = target.absolutePath)
    }

    suspend fun clearSelectedAvatar() = withContext(Dispatchers.IO) {
        val previous = _selectedAvatarPath.value
        prefs.edit()
            .remove(KEY_SELECTED_LOCAL_PATH)
            .remove(KEY_SELECTED_SOURCE_PATH)
            .apply()
        _selectedAvatarPath.value = null
        previous?.let { old -> runCatching { File(old).delete() } }
        syncNativeIdentity(username = null, userId = null, sourcePath = null, avatarPath = null)
    }

    private fun persistSelectedAvatar(target: File, sourcePath: String) {
        val previous = _selectedAvatarPath.value
        prefs.edit()
            .putString(KEY_SELECTED_LOCAL_PATH, target.absolutePath)
            .putString(KEY_SELECTED_SOURCE_PATH, sourcePath)
            .apply()
        _selectedAvatarPath.value = target.absolutePath
        previous?.let { old ->
            if (old != target.absolutePath) runCatching { File(old).delete() }
        }
    }

    private suspend fun syncNativeIdentity(username: String?, userId: String?, sourcePath: String?, avatarPath: String?) {
        val uin = username
            ?.trim()
            ?.takeIf { it.isNotEmpty() && it.all(Char::isDigit) }
            ?: sourcePath?.let { extractUin(it) }
        val userCenterSuffix = userId
            ?.trim()
            ?.filter { it.isDigit() }
            ?.takeIf { it.isNotEmpty() }
            ?.takeLast(5)
        val displayName = userCenterSuffix
            ?.let { "#$it" }
            ?: uin
            ?: username?.trim()?.takeIf { it.isNotEmpty() }
            ?: "白细胞"

        val identityJson = JSONObject()
            .put("schemaVersion", 1)
            .put("name", displayName)
            .put("account", displayName)
            .put("uin", displayName)
            .put("qq", uin ?: "")
            .put("user_id", userId ?: "")
            .put("selected_source_path", sourcePath ?: "")

        val nativeAvatar = avatarPath
            ?.takeIf { File(it).isFile && isReadableImage(it) }
            ?.let { createNativeAvatarPng(it) }
        if (nativeAvatar == null) {
            runCatching { File(appContext.filesDir, "loader_identity_avatar.png").delete() }
        }
        runCatching {
            ShellUtils.updateTitanNativeConfig { root ->
                root.put("identity", identityJson)
            }
        }
    }

    private fun createNativeAvatarPng(avatarPath: String): File? {
        val bitmap = BitmapFactory.decodeFile(avatarPath) ?: return null
        val target = File(appContext.filesDir, "loader_identity_avatar.png")
        return try {
            target.outputStream().use { output ->
                bitmap.compress(Bitmap.CompressFormat.PNG, 100, output)
            }
            target.takeIf { isReadableImage(it.absolutePath) }
        } finally {
            bitmap.recycle()
        }
    }

    private fun customAvatarExtension(uri: Uri): String {
        val fromMime = when (appContext.contentResolver.getType(uri)?.lowercase()) {
            "image/png" -> "png"
            "image/jpeg", "image/jpg" -> "jpg"
            "image/webp" -> "webp"
            else -> null
        }
        if (fromMime != null) return fromMime
        return uri.lastPathSegment
            ?.substringAfterLast('.', "")
            ?.lowercase()
            ?.takeIf { it in setOf("png", "jpg", "jpeg", "webp") }
            ?: "png"
    }

    private fun loadSelectedAvatarPath(): String? {
        if (prefs.getInt(KEY_SCAN_VERSION, 0) != SCAN_VERSION) {
            prefs.edit()
                .putInt(KEY_SCAN_VERSION, SCAN_VERSION)
                .remove(KEY_SELECTED_LOCAL_PATH)
                .remove(KEY_SELECTED_SOURCE_PATH)
                .apply()
            return null
        }
        val path = prefs.getString(KEY_SELECTED_LOCAL_PATH, null) ?: return null
        return path.takeIf { File(it).isFile && isReadableImage(it) }
    }

    private fun isReadableImage(path: String): Boolean {
        val options = BitmapFactory.Options().apply { inJustDecodeBounds = true }
        BitmapFactory.decodeFile(path, options)
        return options.outWidth > 0 && options.outHeight > 0
    }

    private fun labelFor(path: String): String {
        val uin = extractUin(path)
        return if (uin != null) "QQ $uin" else "QQ 头像"
    }

    private fun extractUin(path: String): String? =
        Regex("""(?<!\d)([1-9]\d{4,11})(?!\d)""").find(path)?.value

    private fun String.shellQuoted(): String = with(ShellUtils) { shellQuote() }

    companion object {
        private const val PREFS = "titan_qq_avatar"
        private const val KEY_SELECTED_LOCAL_PATH = "selected_local_path"
        private const val KEY_SELECTED_SOURCE_PATH = "selected_source_path"
        private const val KEY_SCAN_VERSION = "scan_version"
        private const val SCAN_VERSION = 6
        private const val CACHE_TTL_MS = 60_000L
    }
}
