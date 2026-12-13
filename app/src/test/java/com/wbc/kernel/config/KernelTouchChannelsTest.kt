package com.wbc.kernel.config

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

class KernelTouchChannelsTest {
    private val kinds = listOf(NativeDriverKind.Paradise, NativeDriverKind.Hook, NativeDriverKind.TWT)

    @Test fun allThreeDriversKeepKernelTouchRoutes() {
        for (kind in kinds) {
            val caps = DriverCapabilities.of(kind)
            assertTrue(caps.supportsKernelTouch)
            assertFalse(caps.supportsWriteTouch)
            assertEquals(NativeTapMode.DriverTouch, caps.defaultTapMode)
            val cfg = NativeRuntimeConfig(
                driverKind = kind, aimMoveMode = NativeMoveMode.DriverTouch,
                recoilMoveMode = NativeMoveMode.Gyro, tapMode = NativeTapMode.DriverTouch,
            ).withAutomaticInputChannels()
            assertEquals(NativeMoveMode.DriverTouch, cfg.aimMoveMode)
            assertEquals(NativeMoveMode.Gyro, cfg.recoilMoveMode)
            assertEquals(NativeTapMode.DriverTouch, cfg.tapMode)
        }
    }

    @Test fun legacyWriteTouchRemapsToKernelTouch() {
        for (kind in kinds) {
            val cfg = NativeRuntimeConfig(driverKind = kind, tapMode = NativeTapMode.WriteTouch)
                .withAutomaticInputChannels()
            assertEquals(NativeTapMode.DriverTouch, cfg.tapMode)
            assertEquals(NativeMoveMode.Gyro, cfg.aimMoveMode)
        }
    }

    @Test fun explicitDisabledIsNotOverwrittenOnLoadOrDriverSwitch() {
        for (kind in kinds) {
            val cfg = NativeRuntimeConfig(driverKind = kind, tapMode = NativeTapMode.Disabled)
                .withAutomaticInputChannels()
            assertEquals(NativeTapMode.Disabled, cfg.tapMode)
        }
    }
}
