package com.wbc.kernel.update

import android.content.Context
import com.wbc.kernel.BuildConfig
import java.io.File
import java.io.FileOutputStream
import java.net.HttpURLConnection
import java.net.URL
import java.security.MessageDigest
import java.util.Locale
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import org.json.JSONObject

data class RemoteUpdateInfo(
    val versionCode: Long?,
    val versionName: String,
    val changelog: String?,
    val title: String? = null,
    val apkUrl: String,
    val apkName: String,
    val apkSha256: String?,
    val apkSize: Long?,
    val force: Boolean,
    val source: String,
    val releasePageUrl: String?,
) {
    val displayVersion: String
        get() = versionCode?.let { "$versionName ($it)" } ?: versionName
}

data class RemoteUpdateProgress(
    val phase: String,
    val downloadedBytes: Long = 0L,
    val totalBytes: Long = -1L,
    val done: Boolean = false,
)

sealed interface RemoteUpdateCheckResult {
    data class Available(val info: RemoteUpdateInfo) : RemoteUpdateCheckResult
    data class NoUpdate(val message: String) : RemoteUpdateCheckResult
    data class Failed(val message: String) : RemoteUpdateCheckResult
}

object RemoteUpdateRepository {
    private const val GITEE_OWNER = "xiaoyiqwq"
    private const val GITEE_REPO = "WBC"
    private const val GITEE_WEB_BASE = "https://gitee.com/$GITEE_OWNER/$GITEE_REPO"
    private const val GITEE_MANIFEST_URL = "$GITEE_WEB_BASE/raw/master/version.json"
    private const val GITEE_LATEST_RELEASE_API =
        "https://gitee.com/api/v5/repos/$GITEE_OWNER/$GITEE_REPO/releases/latest"
    private const val USER_AGENT = "WBCKernel/${BuildConfig.VERSION_NAME} AndroidUpdater"
    private const val APK_MIME = "application/vnd.android.package-archive"
    private val SHA256_PATTERN = Regex("^[a-fA-F0-9]{64}$")

    suspend fun checkForUpdate(): RemoteUpdateCheckResult = withContext(Dispatchers.IO) {
        // Gitee 是云更新的唯一来源。只要 version.json 可用，就以它的版本、标题、
        // 更新说明和校验字段为准。
        var giteeError: String? = null
        val giteeResult = runCatching {
            // Gitee raw 响应会被 CDN 缓存；启动时若刚发布了新版本，固定 URL 可能短时间拿到旧 JSON。
            // 加一个时间戳只用于 manifest，不改变下载地址和签名校验流程。
            val manifestUrl = "$GITEE_MANIFEST_URL?ts=${System.currentTimeMillis()}"
            val manifest = fetchJsonOrNull(manifestUrl)?.let { parseManifest(it, "Gitee version.json") }
            val remote = manifest ?: fetchJsonOrNull(GITEE_LATEST_RELEASE_API)?.let(::parseRelease)
            when {
                remote == null -> null
                isRemoteNewer(remote) -> RemoteUpdateCheckResult.Available(remote)
                else -> RemoteUpdateCheckResult.NoUpdate("已是最新版：${BuildConfig.VERSION_NAME} (${BuildConfig.VERSION_CODE})")
            }
        }.onFailure { error ->
            giteeError = error.message
        }.getOrNull()
        if (giteeResult != null) return@withContext giteeResult

        return@withContext RemoteUpdateCheckResult.Failed(
            giteeError ?: "检查更新失败"
        )
    }

    suspend fun downloadApk(
        context: Context,
        info: RemoteUpdateInfo,
        onProgress: suspend (RemoteUpdateProgress) -> Unit = {},
    ): File = withContext(Dispatchers.IO) {
        validateDownloadMetadata(info)
        val updatesDir = File(context.cacheDir, "titan_updates").apply { mkdirs() }
        val target = File(updatesDir, sanitizeApkName(info.apkName.ifBlank { "WBC-${info.versionName}.apk" }))

        if (target.isFile && target.length() > 0L) {
            runCatching { verifyDownloadedApk(target, info) }.onSuccess {
                onProgress(
                    RemoteUpdateProgress(
                        phase = "使用已下载安装包",
                        downloadedBytes = target.length(),
                        totalBytes = target.length(),
                        done = true,
                    )
                )
                return@withContext target
            }.onFailure {
                target.delete()
            }
        }

        var lastError: Throwable? = null
        repeat(3) { attempt ->
            try {
                return@withContext downloadApkOnce(info, target, attempt + 1, onProgress)
            } catch (e: Exception) {
                lastError = e
                File(target.parentFile, "${target.name}.download").delete()
                if (attempt < 2) {
                    onProgress(RemoteUpdateProgress(phase = "下载失败，正在重试 ${attempt + 2}/3"))
                    Thread.sleep(700L * (attempt + 1))
                }
            }
        }
        throw IllegalStateException(lastError?.message ?: "下载安装包失败")
    }

    private suspend fun downloadApkOnce(
        info: RemoteUpdateInfo,
        target: File,
        attempt: Int,
        onProgress: suspend (RemoteUpdateProgress) -> Unit,
    ): File {
        val temp = File(target.parentFile, "${target.name}.download")
        temp.delete()

        val connection = openConnection(info.apkUrl, accept = APK_MIME)
        try {
            val code = connection.responseCode
            if (code !in 200..299) {
                throw IllegalStateException("下载安装包失败 HTTP $code")
            }
            val totalBytes = info.apkSize ?: connection.contentLengthLong
            onProgress(
                RemoteUpdateProgress(
                    phase = if (attempt > 1) "正在下载安装包 ($attempt/3)" else "正在下载安装包",
                    totalBytes = totalBytes,
                )
            )

            connection.inputStream.use { input ->
                FileOutputStream(temp).use { output ->
                    val buffer = ByteArray(DEFAULT_BUFFER_SIZE)
                    var downloaded = 0L
                    var lastEmitMs = 0L
                    while (true) {
                        val read = input.read(buffer)
                        if (read < 0) break
                        output.write(buffer, 0, read)
                        downloaded += read.toLong()
                        val now = System.currentTimeMillis()
                        if (now - lastEmitMs >= 180L || (totalBytes > 0L && downloaded >= totalBytes)) {
                            onProgress(
                                RemoteUpdateProgress(
                                    phase = "正在下载安装包",
                                    downloadedBytes = downloaded,
                                    totalBytes = totalBytes,
                                )
                            )
                            lastEmitMs = now
                        }
                    }
                }
            }
        } finally {
            connection.disconnect()
        }

        verifyDownloadedApk(temp, info)
        target.delete()
        if (!temp.renameTo(target)) {
            temp.inputStream().use { input ->
                target.outputStream().use { output -> input.copyTo(output) }
            }
            temp.delete()
        }
        onProgress(
            RemoteUpdateProgress(
                phase = "安装包下载完成",
                downloadedBytes = target.length(),
                totalBytes = target.length(),
                done = true,
            )
        )
        return target
    }

    private fun fetchJsonOrNull(url: String): JSONObject? {
        val connection = openConnection(url, accept = "application/json")
        try {
            val code = connection.responseCode
            if (code == 404) return null
            if (code !in 200..299) {
                val detail = connection.errorStream?.bufferedReader()?.use { it.readText() }.orEmpty()
                throw IllegalStateException("远端响应 HTTP $code ${detail.take(120)}".trim())
            }
            val body = connection.inputStream.bufferedReader(Charsets.UTF_8).use { it.readText() }.trim()
            if (body.isBlank() || body.startsWith("<")) return null
            return JSONObject(body)
        } finally {
            connection.disconnect()
        }
    }

    private fun parseManifest(json: JSONObject, source: String): RemoteUpdateInfo {
        val versionName = json.optStringOrNull("versionName", "version_name", "name", "tagName", "tag_name")
            ?: throw IllegalStateException("version.json 缺少 versionName")
        val apkUrl = json.optStringOrNull("apkUrl", "apk_url", "downloadUrl", "download_url", "url")
            ?: throw IllegalStateException("version.json 缺少 apkUrl")
        val absoluteApkUrl = toAbsoluteGiteeUrl(apkUrl)
        return RemoteUpdateInfo(
            versionCode = json.optLongOrNull("versionCode", "version_code", "code"),
            versionName = normalizeVersionLabel(versionName),
            changelog = json.optStringOrNull("changelog", "changeLog", "body", "notes", "message"),
            title = json.optStringOrNull("title", "displayName", "display_name"),
            apkUrl = absoluteApkUrl,
            apkName = json.optStringOrNull("apkName", "apk_name", "fileName", "filename")
                ?: fileNameFromUrl(absoluteApkUrl),
            apkSha256 = normalizeRemoteSha256(
                json.optStringOrNull("apkSha256", "apk_sha256", "sha256")
            ),
            apkSize = json.optLongOrNull("apkSize", "apk_size", "size"),
            force = json.optBoolean("force", json.optBoolean("forced", false)),
            source = source,
            releasePageUrl = json.optStringOrNull("releasePageUrl", "release_page_url", "htmlUrl", "html_url")
                ?.let(::toAbsoluteGiteeUrl),
        )
    }

    private fun parseRelease(json: JSONObject): RemoteUpdateInfo {
        val tagName = json.optStringOrNull("tag_name", "tagName", "name")
            ?: throw IllegalStateException("Release 缺少 tag_name")
        val body = json.optStringOrNull("body", "description").orEmpty()
        parseEmbeddedManifest(body)?.let { embedded ->
            val merged = JSONObject(embedded.toString())
            if (!merged.has("versionName")) merged.put("versionName", tagName)
            if (!merged.has("changelog")) merged.put("changelog", body)
            if (!merged.has("releasePageUrl")) {
                json.optStringOrNull("html_url", "htmlUrl")?.let { merged.put("releasePageUrl", it) }
            }
            return parseManifest(merged, "Gitee Release")
        }

        val asset = findApkAsset(json)
            ?: throw IllegalStateException("远端 Release 未包含 APK 安装包")
        val downloadUrl = asset.optStringOrNull("browser_download_url", "download_url", "url")
            ?: throw IllegalStateException("远端 APK 缺少下载地址")
        val absoluteApkUrl = toAbsoluteGiteeUrl(downloadUrl)
        return RemoteUpdateInfo(
            versionCode = parseVersionCode(body),
            versionName = normalizeVersionLabel(tagName),
            changelog = body.takeIf { it.isNotBlank() },
            apkUrl = absoluteApkUrl,
            apkName = asset.optStringOrNull("name", "filename", "fileName") ?: fileNameFromUrl(absoluteApkUrl),
            apkSha256 = parseSha256(body),
            apkSize = asset.optLongOrNull("size"),
            force = body.contains("force=true", ignoreCase = true),
            source = "Gitee Release",
            releasePageUrl = json.optStringOrNull("html_url", "htmlUrl"),
        )
    }

    private fun findApkAsset(json: JSONObject): JSONObject? {
        val arrays = listOf("assets", "attach_files", "files")
        for (key in arrays) {
            val values = json.optJSONArray(key) ?: continue
            for (i in 0 until values.length()) {
                val item = values.optJSONObject(i) ?: continue
                val name = item.optStringOrNull("name", "filename", "fileName").orEmpty()
                val url = item.optStringOrNull("browser_download_url", "download_url", "url").orEmpty()
                if (name.endsWith(".apk", ignoreCase = true) || url.substringBefore('?').endsWith(".apk", ignoreCase = true)) {
                    return item
                }
            }
        }
        return null
    }

    private fun parseEmbeddedManifest(body: String): JSONObject? {
        val trimmed = body.trim()
        val jsonText = when {
            trimmed.startsWith("{") -> trimmed
            else -> Regex("```(?:json)?\\s*(\\{[\\s\\S]*?\\})\\s*```", RegexOption.IGNORE_CASE)
                .find(trimmed)
                ?.groupValues
                ?.getOrNull(1)
        } ?: return null
        return runCatching { JSONObject(jsonText) }.getOrNull()
            ?.takeIf { it.optStringOrNull("apkUrl", "apk_url", "downloadUrl", "download_url", "url") != null }
    }

    private fun isRemoteNewer(info: RemoteUpdateInfo): Boolean {
        info.versionCode?.let { code ->
            return code > BuildConfig.VERSION_CODE.toLong()
        }
        val compare = compareVersionNames(info.versionName, BuildConfig.VERSION_NAME)
        return if (compare != 0) compare > 0 else false
    }

    private fun compareVersionNames(remote: String, local: String): Int {
        val remoteParts = versionParts(remote)
        val localParts = versionParts(local)
        if (remoteParts.isEmpty() || localParts.isEmpty()) {
            return remote.compareTo(local, ignoreCase = true)
        }
        val count = maxOf(remoteParts.size, localParts.size)
        for (i in 0 until count) {
            val a = remoteParts.getOrElse(i) { 0 }
            val b = localParts.getOrElse(i) { 0 }
            if (a != b) return a.compareTo(b)
        }
        return 0
    }

    private fun versionParts(value: String): List<Int> =
        Regex("\\d+").findAll(value).mapNotNull { it.value.toIntOrNull() }.toList()

    private fun parseVersionCode(body: String): Long? =
        Regex("versionCode\\s*[:=]\\s*(\\d+)", RegexOption.IGNORE_CASE)
            .find(body)
            ?.groupValues
            ?.getOrNull(1)
            ?.toLongOrNull()

    private fun parseSha256(body: String): String? =
        Regex("sha256\\s*[:=]\\s*([a-fA-F0-9]{64})", RegexOption.IGNORE_CASE)
            .find(body)
            ?.groupValues
            ?.getOrNull(1)
            ?.lowercase(Locale.US)

    /**
     * Some published manifests contain one accidental trailing hex character
     * after an otherwise valid SHA-256 digest. Keep the strict verification
     * below, but normalize this recoverable metadata typo before download.
     */
    private fun normalizeRemoteSha256(value: String?): String? {
        val normalized = value?.trim()?.lowercase(Locale.US) ?: return null
        if (SHA256_PATTERN.matches(normalized)) return normalized
        return normalized
            .takeIf { it.length == 65 && SHA256_PATTERN.matches(it.dropLast(1)) }
            ?.dropLast(1)
            ?: normalized
    }

    private fun verifyDownloadedApk(file: File, info: RemoteUpdateInfo) {
        if (!file.isFile || file.length() <= 0L) {
            throw IllegalStateException("下载的安装包为空")
        }
        info.apkSize?.let { expected ->
            if (expected > 0L && file.length() != expected) {
                throw IllegalStateException("安装包大小不匹配：${file.length()} / $expected")
            }
        }
        info.apkSha256?.takeIf { it.isNotBlank() }?.let { expected ->
            if (!SHA256_PATTERN.matches(expected)) {
                throw IllegalStateException(
                    "云端 APK SHA-256 配置错误：应为 64 位十六进制字符，当前为 ${expected.length} 位"
                )
            }
            val actual = sha256(file)
            if (!actual.equals(expected, ignoreCase = true)) {
                throw IllegalStateException("安装包 SHA-256 校验失败")
            }
        }
    }

    private fun validateDownloadMetadata(info: RemoteUpdateInfo) {
        require(info.apkUrl.startsWith("https://", ignoreCase = true)) {
            "安装包地址必须使用 HTTPS"
        }
        info.apkSize?.let { expected ->
            require(expected > 0L) { "云端 APK 大小配置错误" }
        }
        info.apkSha256?.takeIf { it.isNotBlank() }?.let { expected ->
            require(SHA256_PATTERN.matches(expected)) {
                "云端 APK SHA-256 配置错误：应为 64 位十六进制字符，当前为 ${expected.length} 位"
            }
        }
    }

    private fun sha256(file: File): String {
        val digest = MessageDigest.getInstance("SHA-256")
        file.inputStream().use { input ->
            val buffer = ByteArray(DEFAULT_BUFFER_SIZE)
            while (true) {
                val read = input.read(buffer)
                if (read < 0) break
                digest.update(buffer, 0, read)
            }
        }
        return digest.digest().joinToString("") { "%02x".format(it) }
    }

    private fun openConnection(url: String, accept: String): HttpURLConnection =
        (URL(url).openConnection() as HttpURLConnection).apply {
            connectTimeout = 15_000
            readTimeout = 120_000
            instanceFollowRedirects = true
            setRequestProperty("User-Agent", USER_AGENT)
            setRequestProperty("Accept", accept)
            setRequestProperty("Cache-Control", "no-cache")
            setRequestProperty("Pragma", "no-cache")
        }

    private fun JSONObject.optStringOrNull(vararg keys: String): String? {
        for (key in keys) {
            if (!has(key) || isNull(key)) continue
            val value = optString(key, "").trim()
            if (value.isNotEmpty()) return value
        }
        return null
    }

    private fun JSONObject.optLongOrNull(vararg keys: String): Long? {
        for (key in keys) {
            if (!has(key) || isNull(key)) continue
            val raw = opt(key)
            val value = when (raw) {
                is Number -> raw.toLong()
                is String -> raw.trim().toLongOrNull()
                else -> null
            }
            if (value != null) return value
        }
        return null
    }

    private fun toAbsoluteGiteeUrl(value: String): String {
        val raw = value.trim()
        if (raw.startsWith("http://", ignoreCase = true) || raw.startsWith("https://", ignoreCase = true)) {
            return raw
        }
        if (raw.startsWith("//")) return "https:$raw"
        val path = raw.trimStart('/')
        return when {
            path.startsWith("releases/download/") -> "$GITEE_WEB_BASE/$path"
            path.startsWith("raw/") -> "$GITEE_WEB_BASE/$path"
            path.startsWith("$GITEE_OWNER/$GITEE_REPO/") -> "https://gitee.com/$path"
            else -> "$GITEE_WEB_BASE/raw/master/$path"
        }
    }

    private fun normalizeVersionLabel(value: String): String =
        value.trim().removePrefix("refs/tags/").removePrefix("release-").ifBlank {
            BuildConfig.VERSION_NAME
        }

    private fun fileNameFromUrl(url: String): String =
        url.substringBefore('?').substringAfterLast('/').ifBlank { "WBC-update.apk" }

    private fun sanitizeApkName(name: String): String {
        val safe = name.replace(Regex("[^A-Za-z0-9._-]"), "_")
        return if (safe.endsWith(".apk", ignoreCase = true)) safe else "$safe.apk"
    }
}
