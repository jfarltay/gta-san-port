plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}
dependencies {
    implementation("androidx.documentfile:documentfile:1.0.1")
    testImplementation("junit:junit:4.13.2")
}

android {
    namespace = "com.matrix.gtasan"
    compileSdk = 35
    defaultConfig {
        applicationId = "com.matrix.gtasan"
        minSdk = 26
        targetSdk = 35
        versionCode = 2
        versionName = "0.2.0"
        ndk {
            abiFilters += listOf("arm64-v8a")
        }
        externalNativeBuild {
            cmake {
                cppFlags += listOf("-std=c++17")
                if (System.getenv("GTASAN_BUILD_UPSTREAM_RENDERER_SLICE") == "1") {
                    arguments += listOf(
                        "-DGTASAN_ENABLE_UPSTREAM_RENDERER_SLICE=ON",
                        "-DGTASAN_SA_MODERN_ROOT=${rootProject.projectDir}/sa_modern"
                    )
                }
                if (System.getenv("GTASAN_BUILD_UPSTREAM_GAME_CORE") == "1") {
                    arguments += listOf(
                        "-DGTASAN_ENABLE_UPSTREAM_GAME_CORE=ON",
                        "-DGTASAN_SA_MODERN_ROOT=${rootProject.projectDir}/sa_modern"
                    )
                }
            }
        }
    }
    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }
    buildTypes { release { isMinifyEnabled = false } }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions { jvmTarget = "17" }
}
