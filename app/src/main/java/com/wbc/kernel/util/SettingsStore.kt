package com.wbc.kernel.util

import android.content.Context
import android.content.SharedPreferences
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow

/**
 * App-wide user preferences. Currently just the custom `su` binary path so
 * users on devices with a non-standard root setup (e.g. KernelSU's `/data/
 * adb/ksud`, Magisk's `/system/bin/su` mounted elsewhere, or a private script)
 * can point Titan at the right binary without rebuilding.
 */
class SettingsStore(context: Context) {

    private val prefs: SharedPreferences =
        context.applicationContext.getSharedPreferences(PREFS, Context.MODE_PRIVATE)

    private val _suPath = MutableStateFlow(prefs.getString(KEY_SU_PATH, DEFAULT_SU_PATH) ?: DEFAULT_SU_PATH)
    val suPath: StateFlow<String> = _suPath.asStateFlow()

    fun setSuPath(path: String) {
        val effective = path.trim().ifBlank { DEFAULT_SU_PATH }
        prefs.edit().putString(KEY_SU_PATH, effective).apply()
        _suPath.value = effective
        RootShell.suPath = effective
    }

    companion object {
        const val DEFAULT_SU_PATH = "su"
        private const val PREFS = "titan_settings"
        private const val KEY_SU_PATH = "su_path"
    }
}
