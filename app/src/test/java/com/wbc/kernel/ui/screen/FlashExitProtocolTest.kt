package com.wbc.kernel.ui.screen

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

class FlashExitProtocolTest {
    @Test fun waitsForCompleteMarkerAndExitCodeAtEveryChunkBoundary() {
        val text = "loader done\n${EXIT_MARKER}0\n"
        for (boundary in 0 until text.length) {
            val transcript = StringBuilder(text.take(boundary))
            assertNull("boundary=$boundary", parseFlashExitCode(transcript))
            transcript.append(text.substring(boundary))
            assertEquals(0, parseFlashExitCode(transcript))
        }
    }

    @Test fun preservesFailureAndPtyLineEndings() {
        assertEquals(137, parseFlashExitCode("failed\r\n${EXIT_MARKER}137\r\n"))
        assertNull(parseFlashExitCode("${EXIT_MARKER}0"))
        assertNull(parseFlashExitCode("${EXIT_MARKER}"))
        assertNull(parseFlashExitCode("echo '${EXIT_MARKER}0'\n"))
        assertNull(parseFlashExitCode("${EXIT_MARKER}bad\n"))
    }

    @Test fun usesLastCompleteMarker() {
        assertEquals(2, parseFlashExitCode("${EXIT_MARKER}0\n${EXIT_MARKER}2\n"))
    }

    @Test fun processFailureCannotBeHiddenBySuccessMarker() {
        assertEquals(137, resolveInteractiveFlashExitCode("${EXIT_MARKER}0\n", 137))
        assertEquals(127, resolveInteractiveFlashExitCode("", 127))
        assertEquals(2, resolveInteractiveFlashExitCode("${EXIT_MARKER}2\n", 0))
        assertEquals(0, resolveInteractiveFlashExitCode("${EXIT_MARKER}0\n", 0))
        assertNull(resolveInteractiveFlashExitCode("output without result\n", 0))
    }

    @Test fun detachedResultRejectsPreviousRunAndPreservesNonzeroCode() {
        assertEquals(0, parseDetachedFlashResult("current:0\n", "current"))
        assertEquals(137, parseDetachedFlashResult("current:137\n", "current"))
        assertNull(parseDetachedFlashResult("previous:0\n", "current"))
        assertNull(parseDetachedFlashResult("current:", "current"))
        assertNull(parseDetachedFlashResult("current:0\nextra", "current"))
    }
}
