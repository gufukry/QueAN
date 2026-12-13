import java.util.Properties
import java.security.MessageDigest

plugins {
    alias(libs.plugins.android.application)
    alias(libs.plugins.kotlin.android)
    alias(libs.plugins.kotlin.compose)
}

val titanExecutableName = "WBC"
val titanPreferredNdkVersions = listOf("27.0.12077973", "30.0.14904198", "27.0.11718014")
val titanNativeDir = layout.projectDirectory.dir("src/main/titan-native")
val titanBuildDir = layout.buildDirectory.dir("titan-native")
val titanGeneratedAssetsDir = layout.buildDirectory.dir("generated/assets/titan")
val titanGeneratedJniLibsDir = layout.buildDirectory.dir("generated/jniLibs/titan")
val titanJniDir = layout.projectDirectory.dir("src/main/cpp")
val titanJniBuildDir = layout.buildDirectory.dir("titan-jni")
val titanPhysxDirDefault = titanNativeDir.dir("third_party/physx_core").asFile.absolutePath
// Optional externally supplied/protected ELF. When set, Release packaging uses
// this exact file as WBC and skips rebuilding/UPX-compressing the native ELF.
// This keeps the normal Android packaging/signing pipeline intact.
val titanExternalElfPath = providers.gradleProperty("titan.externalElf")
    .orNull
    ?.trim()
    ?.takeIf { it.isNotEmpty() }
val titanExternalElf = titanExternalElfPath?.let { file(it) }
// Keep installer payloads in source for restoration, but omit them from normal APKs.
val titanBundleDrivers = providers.gradleProperty("titan.bundleDrivers")
    .map { it.toBooleanStrict() }
    .orElse(false)
    .get()
val titanElfInputs = fileTree(titanNativeDir.asFile) {
    include("Android.mk", "Application.mk")
    include("src/**", "include/**", "third_party/**")
    exclude("src/CODV/docs/**")
    exclude("src/CODV/third_party/**")
    exclude("src/ImGui/misc/git_freetype/armeabi-v7a/**")
    exclude("src/ImGui/misc/git_freetype/x86/**")
    exclude("src/ImGui/misc/git_freetype/x86_64/**")
}

fun localProperty(name: String): String? {
    val propertiesFile = rootProject.file("local.properties")
    if (!propertiesFile.isFile) return null
    return Properties().apply {
        propertiesFile.inputStream().use(::load)
    }.getProperty(name)
}

// signing.properties 走 rootProject 根目录,不入 git。
// 必填四字段:storeFile=<绝对路径.jks>  storePassword=xxx  keyAlias=xxx  keyPassword=xxx
// 缺失或字段不全时 release 构建回落 unsigned,不阻断日常 debug 装机。
val titanReleaseSigning: SigningInputs? = run {
    val f = rootProject.file("signing.properties")
    if (!f.isFile) return@run null
    val props = Properties().apply { f.inputStream().use(::load) }
    val storeFile = props.getProperty("storeFile")?.trim().orEmpty()
    val storePassword = props.getProperty("storePassword")
    val keyAlias = props.getProperty("keyAlias")?.trim().orEmpty()
    val keyPassword = props.getProperty("keyPassword")
    if (storeFile.isEmpty() || storePassword.isNullOrEmpty() || keyAlias.isEmpty() || keyPassword.isNullOrEmpty()) {
        logger.warn("signing.properties 存在但字段不全, release 构建将保持 unsigned")
        return@run null
    }
    val ks = file(storeFile)
    if (!ks.isFile) {
        logger.warn("signing.properties storeFile=$storeFile 不存在, release 构建将保持 unsigned")
        return@run null
    }
    SigningInputs(ks, storePassword, keyAlias, keyPassword)
}

data class SigningInputs(
    val storeFile: File,
    val storePassword: String,
    val keyAlias: String,
    val keyPassword: String,
)

fun ndkBuildExecutable(ndkRoot: File): File? {
    return listOf("ndk-build.cmd", "ndk-build")
        .map { ndkRoot.resolve(it) }
        .firstOrNull { it.isFile }
}

fun findNdkRoot(): File {
    localProperty("ndk.dir")?.let { ndkDir ->
        val candidate = file(ndkDir)
        if (ndkBuildExecutable(candidate) != null) return candidate
        throw GradleException("local.properties ndk.dir=$ndkDir does not contain ndk-build")
    }
    listOf("ANDROID_NDK_HOME", "ANDROID_NDK_ROOT")
        .mapNotNull { System.getenv(it) }
        .map { file(it) }
        .firstOrNull { ndkBuildExecutable(it) != null }
        ?.let { return it }

    val sdkDir = localProperty("sdk.dir")
        ?: throw GradleException("local.properties must define ndk.dir or sdk.dir before building Titan ELF.")
    val ndkRoot = file("$sdkDir/ndk")
    titanPreferredNdkVersions
        .map { ndkRoot.resolve(it) }
        .firstOrNull { ndkBuildExecutable(it) != null }
        ?.let { return it }
    return ndkRoot.listFiles()
        ?.sortedByDescending { it.name }
        ?.firstOrNull { ndkBuildExecutable(it) != null }
        ?: throw GradleException(
            "No usable NDK found. Set ndk.dir in local.properties or install an NDK under ${ndkRoot.absolutePath}."
        )
}

fun configuredNdkRootOrNull(): File? {
    localProperty("ndk.dir")?.let { ndkDir ->
        return file(ndkDir).takeIf { ndkBuildExecutable(it) != null }
    }
    listOf("ANDROID_NDK_HOME", "ANDROID_NDK_ROOT")
        .mapNotNull(System::getenv)
        .map(::file)
        .firstOrNull { ndkBuildExecutable(it) != null }
        ?.let { return it }

    val sdkDir = localProperty("sdk.dir") ?: return null
    val ndkRoot = file("$sdkDir/ndk")
    return titanPreferredNdkVersions
        .map { ndkRoot.resolve(it) }
        .firstOrNull { ndkBuildExecutable(it) != null }
        ?: ndkRoot.listFiles()
            ?.sortedByDescending { it.name }
            ?.firstOrNull { ndkBuildExecutable(it) != null }
}

fun findNdkBuild(): File {
    val ndkRoot = findNdkRoot()
    return ndkBuildExecutable(ndkRoot)
        ?: throw GradleException("ndk-build not found under ${ndkRoot.absolutePath}")
}

fun ndkRevision(ndkRoot: File): String? {
    val src = ndkRoot.resolve("source.properties")
    if (!src.isFile) return null
    return Properties().apply {
        src.inputStream().use(::load)
    }.getProperty("Pkg.Revision")?.trim()?.takeIf { it.isNotEmpty() }
}

fun ensureNativeBuildPath(nativeDir: File, buildDir: File) {
    val stamp = buildDir.resolve(".ndk-project-path")
    val expectedPath = nativeDir.canonicalFile.absolutePath
    val recordedPath = stamp.takeIf { it.isFile }?.readText()?.trim()
    if (recordedPath == expectedPath) return

    // ndk-build dependency files contain absolute source/header paths. A copied
    // build directory can otherwise mix objects compiled against different
    // struct layouts, which is an ABI-level runtime crash rather than a link error.
    buildDir.resolve("obj").deleteRecursively()
    buildDir.resolve("libs").deleteRecursively()
    buildDir.mkdirs()
    stamp.writeText(expectedPath)
    logger.lifecycle("Reset native intermediates after project path change: $recordedPath -> $expectedPath")
}

fun nativeHeaderFingerprint(nativeDir: File): String {
    val digest = MessageDigest.getInstance("SHA-256")
    val headerFiles = fileTree(nativeDir) {
        include("src/**/*.h", "src/**/*.hh", "src/**/*.hpp", "src/**/*.inl")
        include("include/**/*.h", "include/**/*.hh", "include/**/*.hpp", "include/**/*.inl")
        include("third_party/**/*.h", "third_party/**/*.hh", "third_party/**/*.hpp", "third_party/**/*.inl")
        exclude("src/CODV/docs/**")
        exclude("src/CODV/third_party/**")
    }.files.sortedBy { it.relativeTo(nativeDir).invariantSeparatorsPath }

    headerFiles.forEach { header ->
        digest.update(header.relativeTo(nativeDir).invariantSeparatorsPath.toByteArray(Charsets.UTF_8))
        header.inputStream().buffered().use { input ->
            val buffer = ByteArray(DEFAULT_BUFFER_SIZE)
            while (true) {
                val count = input.read(buffer)
                if (count < 0) break
                digest.update(buffer, 0, count)
            }
        }
    }
    return digest.digest().joinToString("") { "%02x".format(it) }
}

fun ensureNativeHeaderLayout(nativeDir: File, buildDir: File) {
    val stamp = buildDir.resolve(".native-header-fingerprint")
    val current = nativeHeaderFingerprint(nativeDir)
    val previous = stamp.takeIf { it.isFile }?.readText()?.trim()
    if (previous == current) return

    // ndk-build dependency files are not reliable when the Windows project path
    // contains non-ASCII characters. A header layout change can otherwise leave
    // stale translation units linked against different C++ object layouts.
    buildDir.resolve("obj").deleteRecursively()
    buildDir.resolve("libs").deleteRecursively()
    buildDir.mkdirs()
    logger.lifecycle("Reset native intermediates after native header change")
}
fun findPhysxCoreDir(): File {
    localProperty("physx.dir")
        ?.let { file(it) }
        ?.takeIf { it.isDirectory }
        ?.let { return it }

    val defaultDir = file(titanPhysxDirDefault)
    if (!defaultDir.isDirectory) {
        throw GradleException(
            "PhysX core directory not found: ${defaultDir.absolutePath}\n" +
                "Set physx.dir in local.properties or restore app/src/main/titan-native/third_party/physx_core."
        )
    }
    return defaultDir
}

fun findUpx(): File {
    localProperty("upx.path")?.let { p ->
        val f = file(p)
        if (f.isFile) return f
        throw GradleException("local.properties upx.path=$p is not a file")
    }
    System.getenv("UPX")?.let { file(it) }?.takeIf { it.isFile }?.let { return it }
    val exeNames = listOf("upx.exe", "upx")
    for (dir in (System.getenv("PATH") ?: "").split(File.pathSeparator)) {
        if (dir.isBlank()) continue
        for (n in exeNames) {
            val f = File(dir, n)
            if (f.isFile) return f
        }
    }
    throw GradleException(
        "UPX not found。Release 构建需要 UPX 压缩 Titan ELF。\n" +
            "请安装 UPX 并加入 PATH，或在 local.properties 设置 upx.path=<upx 可执行文件绝对路径>。"
    )
}

val titanUpxRequested: Boolean = run {
    when (val override = localProperty("titan.upx")) {
        null -> gradle.startParameter.taskNames.any { it.contains("Release", ignoreCase = true) }
        else -> override.trim().toBoolean()
    }
}

val buildTitanElf by tasks.registering(Exec::class) {
    group = "build"
    description = "Build the Titan Android ELF executable with ndk-build."

    inputs.files(titanElfInputs)
    outputs.file(titanBuildDir.map { it.file("libs/arm64-v8a/$titanExecutableName") })
    inputs.property("titanUpxRequested", titanUpxRequested)

    onlyIf {
        if (titanExternalElf != null) {
            logger.lifecycle("Titan ELF: 使用外部文件 ${titanExternalElf.absolutePath}，跳过 ndk-build")
            false
        } else {
            true
        }
    }

    doFirst {
        val ndkBuild = findNdkBuild()
        val physxDir = findPhysxCoreDir()

        val nativeDir = titanNativeDir.asFile
        val buildDir = titanBuildDir.get().asFile
        ensureNativeBuildPath(nativeDir, buildDir)
        ensureNativeHeaderLayout(nativeDir, buildDir)
        val installedElf = buildDir.resolve("libs/arm64-v8a/$titanExecutableName")
        if (installedElf.exists() && !installedElf.delete()) {
            throw GradleException("Cannot remove stale Titan executable output: ${installedElf.absolutePath}")
        }
        commandLine(
            ndkBuild.absolutePath,
            "NDK_PROJECT_PATH=${nativeDir.absolutePath}",
            "APP_BUILD_SCRIPT=${nativeDir.resolve("Android.mk").absolutePath}",
            "NDK_APPLICATION_MK=${nativeDir.resolve("Application.mk").absolutePath}",
            "NDK_OUT=${buildDir.resolve("obj").absolutePath}",
            "NDK_LIBS_OUT=${buildDir.resolve("libs").absolutePath}",
            "NDK_DEBUG=0",
            "APP_ABI=arm64-v8a",
            "APP_MODULES=$titanExecutableName",
            "PHYSX_CORE_DIR=${physxDir.absolutePath.replace('\\', '/')}",
        )
    }

    doLast {
        val buildDir = titanBuildDir.get().asFile
        buildDir.resolve(".native-header-fingerprint")
            .writeText(nativeHeaderFingerprint(titanNativeDir.asFile))
        val libsExe = buildDir.resolve("libs/arm64-v8a/$titanExecutableName")
        if (!libsExe.isFile || libsExe.length() == 0L) {
            throw GradleException("Stripped Titan executable output not found: ${libsExe.absolutePath}")
        }

        if (titanUpxRequested) {
            val upx = findUpx()
            val before = libsExe.length()
            fun runUpx(vararg args: String): String {
                val proc = ProcessBuilder(listOf(upx.absolutePath) + args)
                    .redirectErrorStream(true)
                    .start()
                val text = proc.inputStream.bufferedReader().use { it.readText() }
                val code = proc.waitFor()
                if (code != 0) {
                    throw GradleException("UPX 压缩失败 (exit $code):\n$text")
                }
                return text
            }
            logger.lifecycle("UPX: 压缩 Release ELF ${libsExe.name}（$before 字节）…")
            runUpx("--best", "--lzma", libsExe.absolutePath)
            runUpx("-t", libsExe.absolutePath)   // 完整性自检,失败即中断构建
            val after = libsExe.length()
            val pct = if (before > 0) after * 100.0 / before else 0.0
            logger.lifecycle("UPX: 完成 → $after 字节（${String.format("%.1f", pct)}% of 原始）")
        }
    }
}

val packageTitanElf by tasks.registering(Sync::class) {
    group = "build"
    description = "Copy the Titan ELF into generated APK assets."
    if (titanExternalElf != null) {
        inputs.file(titanExternalElf)
        doFirst {
            if (!titanExternalElf.isFile || titanExternalElf.length() == 0L) {
                throw GradleException("外部 Titan ELF 不存在或为空: ${titanExternalElf.absolutePath}")
            }
        }
        from(titanExternalElf)
        rename { titanExecutableName }
    } else {
        dependsOn(buildTitanElf)
        from(titanBuildDir.map { it.file("libs/arm64-v8a/$titanExecutableName") })
    }
    into(titanGeneratedAssetsDir.map { it.dir("titan/arm64-v8a") })
}

val buildTitanJniLibs by tasks.registering(Exec::class) {
    group = "build"
    description = "Build the PTY JNI library with ndk-build."

    inputs.files(
        titanJniDir.file("Android.mk"),
        titanJniDir.file("Application.mk"),
        titanJniDir.file("pty_session.cpp"),
    )
    outputs.files(
        titanGeneratedJniLibsDir.map { it.file("arm64-v8a/libpty_session.so") },
    )

    doFirst {
        val ndkBuild = findNdkBuild()
        val sourceDir = titanJniDir.asFile
        val buildDir = titanJniBuildDir.get().asFile
        val outputDir = titanGeneratedJniLibsDir.get().asFile
        commandLine(
            ndkBuild.absolutePath,
            "NDK_PROJECT_PATH=${sourceDir.absolutePath}",
            "APP_BUILD_SCRIPT=${sourceDir.resolve("Android.mk").absolutePath}",
            "NDK_APPLICATION_MK=${sourceDir.resolve("Application.mk").absolutePath}",
            "NDK_OUT=${buildDir.resolve("obj").absolutePath}",
            "NDK_LIBS_OUT=${outputDir.absolutePath}",
            "NDK_DEBUG=0",
            "APP_ABI=arm64-v8a",
            "APP_MODULES=pty_session",
        )
    }

    doLast {
        listOf("libpty_session.so").forEach { name ->
            val output = titanGeneratedJniLibsDir.get().asFile.resolve("arm64-v8a/$name")
            if (!output.isFile || output.length() == 0L) {
                throw GradleException("JNI output missing or empty: ${output.absolutePath}")
            }
        }
    }
}

val verifyAndroidShellContract by tasks.registering {
    group = "verification"
    description = "Verify the launcher, update provider, and required Android shell resources."

    val manifestFile = layout.projectDirectory.file("src/main/AndroidManifest.xml")
    val providerPathsFile = layout.projectDirectory.file("src/main/res/xml/update_file_paths.xml")
    val updateRepositoryFile = layout.projectDirectory.file(
        "src/main/java/com/wbc/kernel/update/RemoteUpdateRepository.kt"
    )
    inputs.files(manifestFile, providerPathsFile, updateRepositoryFile)

    doLast {
        fun parseXml(file: File) = javax.xml.parsers.DocumentBuilderFactory
            .newInstance()
            .apply { isNamespaceAware = true }
            .newDocumentBuilder()
            .parse(file)

        val androidNs = "http://schemas.android.com/apk/res/android"
        val manifest = parseXml(manifestFile.asFile)
        val application = manifest.getElementsByTagName("application").item(0)
            as? org.w3c.dom.Element
            ?: throw GradleException("AndroidManifest.xml must declare an application")
        check(application.getAttributeNS(androidNs, "name") == ".TitanApplication") {
            "AndroidManifest.xml must use .TitanApplication"
        }

        val permissions = manifest.getElementsByTagName("uses-permission")
        val permissionNames = (0 until permissions.length)
            .map { permissions.item(it) as org.w3c.dom.Element }
            .map { it.getAttributeNS(androidNs, "name") }
            .toSet()
        check("android.permission.INTERNET" in permissionNames) {
            "AndroidManifest.xml must request INTERNET"
        }
        check("android.permission.REQUEST_INSTALL_PACKAGES" in permissionNames) {
            "AndroidManifest.xml must request REQUEST_INSTALL_PACKAGES"
        }

        val activities = manifest.getElementsByTagName("activity")
        val mainActivity = (0 until activities.length)
            .map { activities.item(it) as org.w3c.dom.Element }
            .firstOrNull { it.getAttributeNS(androidNs, "name") == ".MainActivity" }
            ?: throw GradleException("AndroidManifest.xml must declare .MainActivity")
        check(mainActivity.getAttributeNS(androidNs, "exported") == "true") {
            "MainActivity must be exported for its launcher intent filter"
        }
        val actions = mainActivity.getElementsByTagName("action")
        check((0 until actions.length).any {
            (actions.item(it) as org.w3c.dom.Element)
                .getAttributeNS(androidNs, "name") == "android.intent.action.MAIN"
        }) { "MainActivity must have the MAIN action" }

        val providers = manifest.getElementsByTagName("provider")
        val updateProvider = (0 until providers.length)
            .map { providers.item(it) as org.w3c.dom.Element }
            .firstOrNull {
                it.getAttributeNS(androidNs, "name") == "androidx.core.content.FileProvider"
            }
            ?: throw GradleException("AndroidManifest.xml must declare the update FileProvider")
        check(
            updateProvider.getAttributeNS(androidNs, "authorities") ==
                "\${applicationId}.update.fileprovider"
        ) { "Update FileProvider authority does not match RemoteUpdateInstaller" }
        check(updateProvider.getAttributeNS(androidNs, "exported") == "false") {
            "Update FileProvider must not be exported"
        }

        val paths = parseXml(providerPathsFile.asFile)
        val cachePath = paths.getElementsByTagName("cache-path").item(0)
            as? org.w3c.dom.Element
            ?: throw GradleException("update_file_paths.xml must declare a cache-path")
        check(cachePath.getAttribute("path") == "titan_updates/") {
            "FileProvider cache path must be titan_updates/"
        }
        check(
            updateRepositoryFile.asFile.readText()
                .contains("File(context.cacheDir, \"titan_updates\")")
        ) { "FileProvider path must match RemoteUpdateRepository's cache directory" }

        val installer = layout.projectDirectory.file(
            "src/main/java/com/wbc/kernel/update/RemoteUpdateInstaller.kt"
        ).asFile.readText()
        check(installer.contains("verifyPackageIdentity(context, apk)")) {
            "RemoteUpdateInstaller must verify package identity before creating the install intent"
        }
        check(installer.contains("archiveSigners == installedSigners")) {
            "RemoteUpdateInstaller must reject APKs signed by a different certificate set"
        }

        val homeScreen = layout.projectDirectory.file(
            "src/main/java/com/wbc/kernel/ui/screen/DopamineScreen.kt"
        ).asFile.readText()
        check(!homeScreen.contains("ImageBitmap.imageResource(R.drawable.white_blood_cell_foreground)")) {
            "white_blood_cell_foreground is a VectorDrawable; use painterResource or a bitmap resource"
        }
        check(!homeScreen.contains("ImageBitmap.imageResource(R.drawable.core_launch_emblem)")) {
            "core_launch_emblem is a VectorDrawable; use painterResource or a bitmap resource"
        }
    }
}

android {
    namespace = "com.wbc.kernel"
    compileSdk {
        version = release(37)
    }
    // Do not make harmless Gradle tasks (help/tasks/manifest inspection) require
    // a local NDK. Native build tasks still call findNdkRoot() and fail with a
    // precise setup error when an NDK is genuinely needed.
    configuredNdkRootOrNull()?.let { root ->
        ndkRevision(root)?.let { ndkVersion = it }
    }

    defaultConfig {
        applicationId = "com.wbc.kernel"
        minSdk = 24
        targetSdk = 36
        versionCode = 5
        versionName = "1.0.4"
        buildConfigField("boolean", "BUNDLED_DRIVERS", titanBundleDrivers.toString())

        testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner"
        ndk {
            abiFilters += "arm64-v8a"
        }
    }

    signingConfigs {
        titanReleaseSigning?.let { s ->
            create("release") {
                storeFile = s.storeFile
                storePassword = s.storePassword
                keyAlias = s.keyAlias
                keyPassword = s.keyPassword
            }
        }
    }

    buildTypes {
        release {
            isMinifyEnabled = true
            isShrinkResources = true
            isDebuggable = false
            isJniDebuggable = false
            isPseudoLocalesEnabled = false
            proguardFiles(
                getDefaultProguardFile("proguard-android-optimize.txt"),
                "proguard-rules.pro"
            )
            if (titanReleaseSigning != null) {
                signingConfig = signingConfigs.getByName("release")
            }
        }
    }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_11
        targetCompatibility = JavaVersion.VERSION_11
    }
    kotlin {
        compilerOptions {
            jvmTarget.set(org.jetbrains.kotlin.gradle.dsl.JvmTarget.JVM_11)
        }
    }
    buildFeatures {
        compose = true
        buildConfig = true
    }
    androidResources {
        // Keep the protected ELF byte-exact. Driver installers are optional and can
        // be restored with -Ptitan.bundleDrivers=true without changing their payloads.
        noCompress += listOf(titanExecutableName)
        ignoreAssetsPattern = if (titanBundleDrivers) "AGENTS.md" else "AGENTS.md:drivers"
    }
    sourceSets["main"].assets.srcDir(titanGeneratedAssetsDir)
    sourceSets["main"].jniLibs.srcDir(titanGeneratedJniLibsDir)
}

dependencies {
    implementation(libs.androidx.core.ktx)
    implementation(libs.androidx.lifecycle.runtime.ktx)
    implementation(libs.androidx.activity.compose)
    implementation(platform(libs.androidx.compose.bom))
    implementation(libs.androidx.compose.ui)
    implementation(libs.androidx.compose.ui.graphics)
    implementation(libs.androidx.compose.ui.tooling.preview)
    implementation(libs.androidx.compose.material3)
    implementation(libs.kyant.backdrop)
    implementation(libs.kyant.shapes)
    implementation(libs.androidx.splashscreen)
    implementation(libs.libsu.core)
    testImplementation(libs.junit)
    androidTestImplementation(libs.androidx.junit)
    androidTestImplementation(libs.androidx.espresso.core)
    androidTestImplementation(platform(libs.androidx.compose.bom))
    androidTestImplementation(libs.androidx.compose.ui.test.junit4)
    debugImplementation(libs.androidx.compose.ui.tooling)
    debugImplementation(libs.androidx.compose.ui.test.manifest)
}

tasks.matching { it.name == "preBuild" }.configureEach {
    dependsOn(packageTitanElf, buildTitanJniLibs)
}

// Source and test data stay UTF-8 independently of the Gradle daemon's charset.
// The daemon needs the native charset for Windows JDK 17 worker @argfiles.
tasks.withType<JavaCompile>().configureEach {
    options.encoding = "UTF-8"
}
tasks.withType<Test>().configureEach {
    defaultCharacterEncoding = "UTF-8"
}

tasks.matching { it.name == "check" }.configureEach {
    dependsOn(verifyAndroidShellContract)
}
