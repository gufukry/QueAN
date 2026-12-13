package com.wbc.kernel

import androidx.compose.ui.test.assertIsEnabled
import androidx.compose.ui.test.hasSetTextAction
import androidx.compose.ui.test.hasText
import androidx.compose.ui.test.junit4.createComposeRule
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performImeAction
import androidx.compose.ui.test.performTextInput
import androidx.test.ext.junit.runners.AndroidJUnit4
import com.wbc.kernel.ui.screen.TerminalLaunch
import com.wbc.kernel.ui.screen.TerminalScreen
import org.junit.Rule
import org.junit.Test
import org.junit.runner.RunWith

/** Requires an app-authorized root device; only exercises the terminal input chain. */
@RunWith(AndroidJUnit4::class)
class TerminalInputTest {
    @get:Rule val compose = createComposeRule()

    @Test fun terminalInputReachesRootPtyViaKeyboardSend() {
        verifyInput("1", keyboardSend = true)
    }

    @Test fun terminalInputReachesRootPtyViaSendButton() {
        verifyInput("2", keyboardSend = false)
    }

    @Test fun terminalAcceptsEmptyEnterForDefaultChoice() {
        verifyInput("", keyboardSend = false)
    }

    @Test fun earlyProcessFailureIsNotReportedAsNormalCompletion() {
        compose.setContent {
            TerminalScreen(TerminalLaunch(title = "无害退出测试", prepare = { "exit 23" }), onClose = {})
        }
        waitForOutput("植入失败（退出码 23）")
    }

    @Test fun exitWithoutResultIsNotReportedAsConfirmedSuccess() {
        compose.setContent {
            TerminalScreen(TerminalLaunch(title = "无害退出测试", prepare = { "exit 0" }), onClose = {})
        }
        waitForOutput("植入结果未知：未收到退出标记")
    }

    private fun verifyInput(choice: String, keyboardSend: Boolean) {
        // Exercise the full terminal UI/JNI/root-PTY chain with a harmless
        // stdin read/echo instead of any driver payload.
        val safeLaunch = TerminalLaunch(
            title = "终端输入测试",
            prepare = {
                "printf 'INPUT_READY\\n'; IFS= read -r choice; " +
                    "printf 'INPUT_ACCEPTED:%s\\n' \"\$choice\""
            },
        )
        compose.setContent { TerminalScreen(launch = safeLaunch, onClose = {}) }
        val input = compose.onNode(hasSetTextAction())
        input.assertIsEnabled()
        waitForOutput("INPUT_READY")
        if (choice.isNotEmpty()) input.performTextInput(choice)
        if (keyboardSend) {
            input.performImeAction()
        } else {
            compose.onNodeWithText("注入").assertIsEnabled().performClick()
        }
        waitForOutput("INPUT_ACCEPTED:$choice")
    }

    private fun waitForOutput(text: String) {
        compose.waitUntil(timeoutMillis = 15_000) {
            compose.onAllNodes(hasText(text, substring = true))
                .fetchSemanticsNodes().isNotEmpty()
        }
    }
}
