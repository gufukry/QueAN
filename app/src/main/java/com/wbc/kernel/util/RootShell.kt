package com.wbc.kernel.util

import java.io.BufferedReader
import java.io.InputStreamReader
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext

object RootShell {

    /**
     * Path to the `su` binary used for all root-elevated commands. Default is
     * the literal `su` (PATH-resolved). Overridable by the user from the home
     * "我的" panel and persisted via [SettingsStore]; the application object
     * pushes the persisted value here at startup so this object stays a
     * singleton without needing Context.
     */
    @Volatile
    var suPath: String = SettingsStore.DEFAULT_SU_PATH

    suspend fun exec(command: String): ShellUtils.Result = withContext(Dispatchers.IO) {
        runCatching {
            execWithSu(command)
        }.getOrElse { error ->
            ShellUtils.Result(
                -1,
                "",
                error.message ?: "无法启动 su，请确认设备已 Root，并在 Root 管理器里允许白细胞获取权限。"
            )
        }
    }

    suspend fun checkRoot(): ShellUtils.Result = exec("id -u")

    fun shellCommand(command: String): Array<String> {
        val effectiveSu = suPath.trim().ifBlank { SettingsStore.DEFAULT_SU_PATH }
        return if (effectiveSu == SettingsStore.DEFAULT_SU_PATH) {
            arrayOf(effectiveSu, "--mount-master", "-c", command)
        } else {
            arrayOf(effectiveSu, "-c", command)
        }
    }

    /**
     * argv for opening a bare interactive root shell (no `-c`), mirroring Zenith's
     * `["su","--mount-master"]` selection. `--mount-master` is only appended for the
     * default `su` binary (KernelSU / APatch custom binaries drop it, same as [shellCommand]).
     */
    fun interactiveArgv(): Array<String> {
        val effectiveSu = suPath.trim().ifBlank { SettingsStore.DEFAULT_SU_PATH }
        return if (effectiveSu == SettingsStore.DEFAULT_SU_PATH) {
            arrayOf(effectiveSu, "--mount-master")
        } else {
            arrayOf(effectiveSu)
        }
    }

    /**
     * ZEN 式("写好可用")root 命令交付,完全对照 Zenith `ElfManager.execRootScript`。
     *
     * 不用 `su --mount-master -c "<payload>"`(复杂 payload 会被部分 su fork——KernelSU /
     * APatch / 某些 Magisk——解析出错,报假 usage / "Permission denied",导致那部分人 ELF
     * 根本起不来),而是:开一个裸的 `su --mount-master` root 壳 → `exec` 一个干净的
     * `/system/bin/sh` → 把脚本喂进它的 stdin、以 EOF 结束。命令解析交给可靠的 system sh
     * 而非 su,跨各家 root 管理器行为一致。
     *
     * @param payload 要执行的脚本(多行;由 system sh 解析)。
     * @param readOutput 是否收集 stdout(启动路径需要读回 `echo $pid`)。
     */
    suspend fun execScript(payload: String, readOutput: Boolean = true): ShellUtils.Result =
        withContext(Dispatchers.IO) {
            runCatching {
                val process = ProcessBuilder(*interactiveArgv())
                    .redirectErrorStream(false)
                    .start()

                // 后台线程抽干 stderr,避免话痨 su 把管道写满而死锁(对照 ElfManager 的 drain 线程)。
                val stderr = StringBuilder()
                val errThread = process.errorStream.readerThread(stderr)

                // 喂 stdin:exec 干净 sh → 脚本本体 → exit(EOF),对照 ElfManager 的结构。
                // 注意:必须按 UTF-8 写字节。不能用 DataOutputStream.writeBytes —— 它只保留每个
                // char 的低 8 位,会把 payload 里的中文/`·`(如 "渲染 OpenGL · 驱动 …" 摘要行)
                // 打成乱码。ZEN 的命令是纯 ASCII 才没踩到;Titan 的 payload 含中文,必须 UTF-8。
                val script = buildString {
                    append("exec /system/bin/sh\n")
                    append(payload)
                    if (!payload.endsWith("\n")) append('\n')
                    append("exit\n")
                }
                process.outputStream.use { os ->
                    os.write(script.toByteArray(Charsets.UTF_8))
                    os.flush()
                }

                val stdout = StringBuilder()
                if (readOutput) {
                    BufferedReader(InputStreamReader(process.inputStream, Charsets.UTF_8)).useLines { lines ->
                        lines.forEach { line ->
                            if (stdout.isNotEmpty()) stdout.append('\n')
                            stdout.append(line)
                        }
                    }
                } else {
                    process.inputStream.close()
                }

                val exitCode = process.waitFor()
                errThread.join(1000)

                ShellUtils.Result(
                    exitCode = exitCode,
                    stdout = stdout.toString().trim(),
                    stderr = stderr.toString().trim()
                )
            }.getOrElse { error ->
                ShellUtils.Result(
                    -1,
                    "",
                    error.message ?: "无法启动 su，请确认设备已 Root，并在 Root 管理器里允许白细胞获取权限。"
                )
            }
        }

    private fun execWithSu(command: String): ShellUtils.Result {
        val process = ProcessBuilder(*shellCommand(command))
            .redirectErrorStream(false)
            .start()

        val stdout = StringBuilder()
        val stderr = StringBuilder()
        val outThread = process.inputStream.readerThread(stdout)
        val errThread = process.errorStream.readerThread(stderr)

        val exitCode = process.waitFor()
        outThread.join(1000)
        errThread.join(1000)

        return ShellUtils.Result(
            exitCode = exitCode,
            stdout = stdout.toString().trim(),
            stderr = stderr.toString().trim()
        )
    }

    private fun java.io.InputStream.readerThread(target: StringBuilder): Thread {
        return Thread {
            BufferedReader(InputStreamReader(this, Charsets.UTF_8)).useLines { lines ->
                lines.forEach { line ->
                    if (target.isNotEmpty()) target.append('\n')
                    target.append(line)
                }
            }
        }.also { it.start() }
    }
}
