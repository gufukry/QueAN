package com.wbc.kernel.ui.screen

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class NativeOutputProtocolTest {
    private fun chunk(identity: String, start: Long, size: Long) =
        NativeOutputChunk(identity, start, size, "")

    @Test fun preservesRepeatedLinesWhitespaceAndFinalPrompt() {
        val text = "  ready\n\nrepeat\nrepeat\n---\n__TITAN_LOG_SIZE__=123\nprompt:  "
        val bytes = text.toByteArray()
        val cursor = NativeOutputCursor()
        assertEquals(text, cursor.accept(chunk("1:1", 0, bytes.size.toLong()), bytes))
        assertEquals(bytes.size.toLong(), cursor.offset)
        assertEquals("", cursor.accept(chunk("1:1", cursor.offset, cursor.offset), byteArrayOf()))
    }

    @Test fun decodesChineseAndEmojiAtEveryByteBoundary() {
        val text = "天堂驱动🙂\n最后一行"
        val bytes = text.toByteArray(Charsets.UTF_8)
        for (boundary in 0..bytes.size) {
            val cursor = NativeOutputCursor()
            val first = cursor.accept(chunk("1:1", 0, bytes.size.toLong()), bytes.copyOfRange(0, boundary))
            val last = cursor.accept(chunk("1:1", boundary.toLong(), bytes.size.toLong()), bytes.copyOfRange(boundary, bytes.size))
            assertEquals("boundary=$boundary", text, first + last)
        }
    }

    @Test fun advancesByBytesActuallyReadAndRejectsReplay() {
        val cursor = NativeOutputCursor()
        assertEquals("abc", cursor.accept(chunk("1:1", 0, 99), "abc".toByteArray()))
        assertEquals(3L, cursor.offset)
        assertNull(cursor.accept(chunk("1:1", 0, 99), "abc".toByteArray()))
        assertEquals(3L, cursor.offset)
        assertEquals("tail", cursor.accept(chunk("1:1", 3, 7), "tail".toByteArray()))
    }

    @Test fun resetsOnTruncationOrReplacementWithoutJoiningOldPartialUtf8() {
        val cursor = NativeOutputCursor()
        val chinese = "中".toByteArray()
        assertEquals("", cursor.accept(chunk("1:1", 0, 3), chinese.copyOfRange(0, 2)))
        assertEquals("new", cursor.accept(chunk("1:2", 0, 3), "new".toByteArray()))
        assertEquals("x", cursor.accept(chunk("1:2", 0, 1), "x".toByteArray()))
        assertEquals(1L, cursor.offset)
    }

    @Test fun validatesFramingWithoutTrimmingDecodedOutput() {
        val parsed = parseNativeOutputChunk("WBC_OUTPUT_V1 1:2 0 2\nIAo=\n\nWBC_OUTPUT_END\n")
        assertNotNull(parsed)
        assertEquals("IAo=", parsed!!.base64)
        assertEquals(2L, parsed.size)
        assertNull(parseNativeOutputChunk("old logcat line"))
        assertNull(parseNativeOutputChunk("WBC_OUTPUT_V1 1:2 0 2\nIAo="))
        assertNull(parseNativeOutputChunk("WBC_OUTPUT_V1 1:2 3 2\nWBC_OUTPUT_END"))
        assertNull(parseNativeOutputChunk("WBC_OUTPUT_V1 bad 0 2\nWBC_OUTPUT_END"))
    }

    @Test fun commandReadsOnlyTheNamedFileAndQuotesItsPath() {
        val command = buildNativeOutputReadCommand("/tmp/WBC's output", 9, "1:2")
        assertTrue(command.contains("'/tmp/WBC'\\''s output'"))
        assertTrue(command.contains("start=9"))
        assertTrue(command.contains("count=65536"))
        assertTrue(command.contains("/proc/$$/fd/3"))
        assertFalse(command.contains("logcat"))
        assertFalse(command.contains("session-"))
    }
}
