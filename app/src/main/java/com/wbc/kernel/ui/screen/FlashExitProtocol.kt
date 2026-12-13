package com.wbc.kernel.ui.screen

internal const val EXIT_MARKER = "__TITAN_EXIT_CODE__:"

// A tail/PTY read may end inside the marker or exit code. Only a complete
// marker line is authoritative; in particular, "0" could still become "01".
private val flashExitLine = Regex(
    """(?m)^${Regex.escape(EXIT_MARKER)}([0-9]+)\r?\n"""
)

internal fun parseFlashExitCode(transcript: CharSequence): Int? =
    flashExitLine.findAll(transcript).lastOrNull()?.groupValues?.get(1)?.toIntOrNull()

internal fun resolveInteractiveFlashExitCode(transcript: CharSequence, processExitCode: Int): Int? =
    if (processExitCode != 0) processExitCode else parseFlashExitCode(transcript)

// Detached output is display-formatted (deduplicated/trimmed), not a byte
// stream. Read its result from an atomically published, per-run tagged file.
internal fun parseDetachedFlashResult(text: String, token: String): Int? {
    val value = text.trim()
    val prefix = "$token:"
    if (!value.startsWith(prefix)) return null
    val code = value.removePrefix(prefix)
    if (code.isEmpty() || code.any { it !in '0'..'9' }) return null
    return code.toIntOrNull()
}
