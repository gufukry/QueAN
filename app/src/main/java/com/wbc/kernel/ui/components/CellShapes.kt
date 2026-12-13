package com.wbc.kernel.ui.components

import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.ui.graphics.Shape
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp

/** Soft APK surfaces; legacy parameter names keep existing callers compatible. */
object CellShapes {
    fun panel(cut: Dp = 20.dp): Shape = RoundedCornerShape(cut.coerceIn(0.dp, 24.dp))

    fun reversePanel(cut: Dp = 20.dp): Shape = panel(cut)

    fun control(cut: Dp = 12.dp): Shape = RoundedCornerShape(cut.coerceIn(0.dp, 20.dp))

    val icon: Shape = RoundedCornerShape(12.dp)
}
