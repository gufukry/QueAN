package com.wbc.kernel

import android.app.Application
import com.wbc.kernel.ui.theme.ThemeStore
import com.wbc.kernel.util.QqAvatarStore
import com.wbc.kernel.util.RootShell
import com.wbc.kernel.util.SettingsStore
import com.topjohnwu.superuser.Shell

class TitanApplication : Application() {

    lateinit var settingsStore: SettingsStore
        private set
    lateinit var qqAvatarStore: QqAvatarStore
        private set

    override fun onCreate() {
        super.onCreate()
        ThemeStore.init(this)
        settingsStore = SettingsStore(this)
        qqAvatarStore = QqAvatarStore(this)
        RootShell.suPath = settingsStore.suPath.value
        Shell.enableVerboseLogging = BuildConfig.DEBUG
        Shell.enableLegacyStderrRedirection = true
        Shell.setDefaultBuilder(
            Shell.Builder.create()
                .setTimeout(10)
        )
    }
}
