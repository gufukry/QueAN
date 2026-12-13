package com.wbc.kernel.ui.screen

import java.nio.ByteBuffer
import java.nio.CharBuffer
import java.nio.charset.CodingErrorAction

internal const val NATIVE_OUTPUT_CHUNK_BYTES = 65536

internal data class NativeOutputChunk(
    val identity: String,
    val start: Long,
    val size: Long,
    val base64: String,
)

// Base64 keeps RootShell's line joining/trim() from altering blank lines,
// repeated prints, spaces or a UTF-8 character split between reads.
internal fun buildNativeOutputReadCommand(path: String, offset: Long, identity: String): String {
    require(offset >= 0)
    require(identity.isEmpty() || identity.matches(Regex("[0-9]+:[0-9]+")))
    val quotedPath = "'" + path.replace("'", "'\\''") + "'"
    return """
        [ -e $quotedPath ] || exit 0
        exec 3< $quotedPath || exit 1
        metadata=${'$'}(stat -L -c '%d:%i:%s' /proc/${'$'}${'$'}/fd/3) || exit 1
        identity=${'$'}{metadata%:*}
        size=${'$'}{metadata##*:}
        start=$offset
        if [ "${'$'}identity" != '$identity' ] || [ "${'$'}size" -lt "${'$'}start" ]; then start=0; fi
        count=${'$'}((size - start))
        if [ "${'$'}count" -gt $NATIVE_OUTPUT_CHUNK_BYTES ]; then count=$NATIVE_OUTPUT_CHUNK_BYTES; fi
        printf 'WBC_OUTPUT_V1 %s %s %s\n' "${'$'}identity" "${'$'}start" "${'$'}size"
        if [ "${'$'}count" -gt 0 ]; then
            tail -c +${'$'}((start + 1)) <&3 | head -c "${'$'}count" | base64
        fi
        printf '\nWBC_OUTPUT_END\n'
    """.trimIndent()
}

internal fun parseNativeOutputChunk(wire: String): NativeOutputChunk? {
    val lines = wire.trim().lines()
    if (lines.size < 2 || lines.last() != "WBC_OUTPUT_END") return null
    val header = lines.first().split(' ')
    if (header.size != 4 || header[0] != "WBC_OUTPUT_V1") return null
    if (!header[1].matches(Regex("[0-9]+:[0-9]+"))) return null
    val start = header[2].toLongOrNull() ?: return null
    val size = header[3].toLongOrNull() ?: return null
    if (start < 0 || size < start) return null
    return NativeOutputChunk(header[1], start, size, lines.subList(1, lines.lastIndex).joinToString(""))
}

// One cursor is shared by live display, final drain, copy and export. Callers
// serialize access so the same file bytes are never appended twice.
internal class NativeOutputCursor {
    var offset: Long = 0
        private set
    var identity: String = ""
        private set
    private val decoder = Charsets.UTF_8.newDecoder()
        .onMalformedInput(CodingErrorAction.REPLACE)
        .onUnmappableCharacter(CodingErrorAction.REPLACE)
    private var pending = byteArrayOf()

    fun accept(chunk: NativeOutputChunk, bytes: ByteArray): String? {
        val reset = chunk.identity != identity || chunk.size < offset
        val expectedStart = if (reset) 0L else offset
        if (chunk.start != expectedStart) return null
        if (bytes.size > NATIVE_OUTPUT_CHUNK_BYTES || bytes.size.toLong() > chunk.size - chunk.start) return null
        if (reset) {
            decoder.reset()
            pending = byteArrayOf()
        }
        val input = ByteBuffer.wrap(pending + bytes)
        val output = CharBuffer.allocate(input.remaining() + 1)
        decoder.decode(input, output, false)
        pending = ByteArray(input.remaining()).also { input.get(it) }
        identity = chunk.identity
        offset = chunk.start + bytes.size
        output.flip()
        return output.toString()
    }
}
