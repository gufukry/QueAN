package com.wbc.kernel.ui

import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.requiredSize
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.mutableStateOf
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.test.assertIsDisplayed
import androidx.compose.ui.test.junit4.createComposeRule
import androidx.compose.ui.test.onNodeWithTag
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.unit.Density
import androidx.compose.ui.unit.dp
import com.wbc.kernel.ui.components.WorkbenchDashboardLayout
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test

/** UI slots only: no launcher, authentication, native runtime, or driver callbacks. */
class WorkbenchDashboardLayoutTest {
    @get:Rule val compose = createComposeRule()

    @Test fun resizeKeepsCardsMeasuredAndReflowsColumns() {
        val width = mutableStateOf(1024.dp)
        compose.setContent {
            // Small physical surface permits tablet-sized dp constraints on a phone too.
            CompositionLocalProvider(LocalDensity provides Density(0.5f)) {
                Box(Modifier.requiredSize(width.value, 480.dp)) {
                    WorkbenchDashboardLayout(
                        header = { Box(Modifier.fillMaxWidth().height(64.dp)) },
                        primary = { Box(Modifier.fillMaxWidth().height(160.dp).testTag("primary")) },
                        secondary = { Box(Modifier.fillMaxWidth().height(120.dp).testTag("secondary")) },
                    )
                }
            }
        }
        for (size in listOf(1024, 320, 375, 414, 768, 1024)) {
            compose.runOnIdle { width.value = size.dp }
            compose.onNodeWithTag("primary").assertIsDisplayed()
            compose.onNodeWithTag("secondary").assertIsDisplayed()
            val first = compose.onNodeWithTag("primary").fetchSemanticsNode().boundsInRoot
            val second = compose.onNodeWithTag("secondary").fetchSemanticsNode().boundsInRoot
            assertTrue("Card collapsed at $size dp", first.width > 0 && first.height > 0)
            assertTrue("Companion collapsed at $size dp", second.width > 0 && second.height > 0)
            if (size >= 840) {
                assertTrue("Wide columns overlap", second.left > first.right)
                assertTrue("Wide columns must align", kotlin.math.abs(first.top - second.top) < 1f)
            } else {
                assertTrue("Narrow cards must stack", second.top >= first.bottom)
            }
        }
    }

    @Test fun shortLandscapeCanScrollToLastAction() {
        compose.setContent {
            CompositionLocalProvider(LocalDensity provides Density(0.5f)) {
                Box(Modifier.requiredSize(1024.dp, 300.dp)) {
                    WorkbenchDashboardLayout(
                        header = { Box(Modifier.fillMaxWidth().height(64.dp)) },
                        primary = {
                            Column(Modifier.fillMaxWidth()) {
                                Spacer(Modifier.height(500.dp))
                                Box(Modifier.fillMaxWidth().height(48.dp).testTag("last-action"))
                            }
                        },
                        secondary = { Box(Modifier.fillMaxWidth().height(120.dp)) },
                    )
                }
            }
        }
        compose.onNodeWithTag("last-action").performScrollTo().assertIsDisplayed()
    }

    @Test fun shortWindowUsesCompactHeaderWithoutForcingTwoColumns() {
        compose.setContent {
            CompositionLocalProvider(LocalDensity provides Density(0.5f)) {
                Box(Modifier.requiredSize(720.dp, 300.dp)) {
                    WorkbenchDashboardLayout(
                        header = { compact ->
                            Box(Modifier.fillMaxWidth().height(48.dp)
                                .testTag(if (compact) "compact-header" else "regular-header"))
                        },
                        primary = { Box(Modifier.fillMaxWidth().height(60.dp).testTag("primary")) },
                        secondary = { Box(Modifier.fillMaxWidth().height(60.dp).testTag("secondary")) },
                    )
                }
            }
        }
        compose.onNodeWithTag("compact-header").assertIsDisplayed()
        compose.onNodeWithTag("primary").assertIsDisplayed()
        compose.onNodeWithTag("secondary").assertIsDisplayed()
        val first = compose.onNodeWithTag("primary").fetchSemanticsNode().boundsInRoot
        val second = compose.onNodeWithTag("secondary").fetchSemanticsNode().boundsInRoot
        assertTrue(second.top > first.bottom)
    }

    @Test fun largeTextFallsBackToSingleColumn() {
        compose.setContent {
            CompositionLocalProvider(LocalDensity provides Density(0.5f, fontScale = 1.5f)) {
                Box(Modifier.requiredSize(1024.dp, 480.dp)) {
                    WorkbenchDashboardLayout(
                        header = {},
                        primary = { Box(Modifier.fillMaxWidth().height(80.dp).testTag("primary")) },
                        secondary = { Box(Modifier.fillMaxWidth().height(80.dp).testTag("secondary")) },
                    )
                }
            }
        }
        val first = compose.onNodeWithTag("primary").fetchSemanticsNode().boundsInRoot
        val second = compose.onNodeWithTag("secondary").fetchSemanticsNode().boundsInRoot
        assertTrue(second.top > first.bottom)
    }
}
