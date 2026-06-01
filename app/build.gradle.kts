plugins {
    alias(libs.plugins.androidApplication)
}

android {
    namespace = "com.example.purecpppermonitor2"
    compileSdk = 34

    signingConfigs {
        create("platform") {
            storeFile = rootProject.file(project.findProperty("SIGNING_STORE_FILE")?.toString() ?: "platform.jks")
            storePassword = project.findProperty("SIGNING_STORE_PASSWORD")?.toString() ?: ""
            keyAlias = project.findProperty("SIGNING_KEY_ALIAS")?.toString() ?: ""
            keyPassword = project.findProperty("SIGNING_KEY_PASSWORD")?.toString() ?: ""
        }
    }

    defaultConfig {
        applicationId = "com.example.purecpppermonitor2"
        minSdk = 24
        targetSdk = 34
        versionCode = 1
        versionName = "1.0"

        testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner"
    }

    buildTypes {
        debug {
            signingConfig = signingConfigs.getByName("platform")
        }
        release {
            isMinifyEnabled = false
            signingConfig = signingConfigs.getByName("platform")
            proguardFiles(
                getDefaultProguardFile("proguard-android-optimize.txt"),
                "proguard-rules.pro"
            )
        }
    }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_1_8
        targetCompatibility = JavaVersion.VERSION_1_8
    }
    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }
    buildFeatures {
        viewBinding = true
    }
}

dependencies {

    implementation(libs.appcompat)
    implementation(libs.material)
    implementation(libs.constraintlayout)
    implementation(libs.mpandroidchart)

    testImplementation(libs.junit)
    androidTestImplementation(libs.ext.junit)
    androidTestImplementation(libs.espresso.core)
}