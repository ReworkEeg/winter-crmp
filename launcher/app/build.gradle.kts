plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

fun prop(name: String, def: String = ""): String =
    (project.findProperty(name) as String?) ?: def

fun quoted(v: String) = "\"" + v.replace("\\", "\\\\").replace("\"", "\\\"") + "\""

android {
    namespace = "ru.winterrp.launcher"
    compileSdk = 34

    defaultConfig {
        applicationId = "ru.winterrp.launcher"
        minSdk = 21
        targetSdk = 34
        versionCode = 2
        versionName = "0.2"

        buildConfigField("String", "PROJECT_NAME", quoted(prop("winter.projectName", "Winter RP")))
        buildConfigField("String", "SERVERS", quoted(prop("winter.servers", "Winter RP|127.0.0.1:7777")))
        buildConfigField("String", "CLIENT_PACKAGE", quoted(prop("winter.clientPackage")))
        buildConfigField("String", "CLIENT_DOWNLOAD_URL", quoted(prop("winter.clientDownloadUrl")))
        buildConfigField("String", "SINGLE_PACKAGE", quoted(prop("winter.singlePackage", "com.rockstargames.gtasa")))
        buildConfigField("String", "SITE_URL", quoted(prop("winter.siteUrl")))
        buildConfigField("String", "TELEGRAM_URL", quoted(prop("winter.telegramUrl")))
        buildConfigField("String", "VK_URL", quoted(prop("winter.vkUrl")))
        buildConfigField("String", "NEWS_URL", quoted(prop("winter.newsUrl")))
        resValue("string", "app_name", prop("winter.projectName", "Winter RP"))
    }

    buildFeatures { buildConfig = true }

    buildTypes {
        release {
            isMinifyEnabled = false
            // Для публикации подпиши своим ключом; сейчас — отладочным, чтобы APK сразу ставился.
            signingConfig = signingConfigs.getByName("debug")
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions { jvmTarget = "17" }
}
