package com.wbc.kernel.util

object PtyBridge {
    init {
        System.loadLibrary("pty_session")
    }

    external fun start(command: Array<String>, rows: Int, cols: Int): Long

    external fun read(handle: Long, buffer: ByteArray): Int

    external fun write(handle: Long, data: ByteArray, length: Int): Int

    external fun waitFor(handle: Long): Int

    external fun close(handle: Long)
}

