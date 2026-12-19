plugins {
    alias(libs.plugins.android.application)
}

android {
    namespace = "com.ltrworks.connect"
    compileSdk {
        version = release(37)
    }

    defaultConfig {
        applicationId = "com.ltrworks.connect"
        minSdk = 26
        targetSdk = 37
        versionCode = 32
        versionName = "1.7.3"

        testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner"
    }

    buildFeatures {
        buildConfig = true
    }

    // v1.6.2: dos versiones de la misma app.
    //  - cliente:    la normal. Las pestañas de cada módulo solo aparecen con el módulo conectado.
    //  - desarrollo: solo para Lautaro. Todas las pestañas visibles siempre ("MODO DESARROLLO").
    //                Se instala junto a la de cliente (otro applicationId) y se llama "LTR Connect DEV".
    // En Android Studio se elige en Build > Select Build Variant (clienteDebug, desarrolloDebug, ...).
    flavorDimensions += "distribucion"
    productFlavors {
        create("cliente") {
            dimension = "distribucion"
            buildConfigField("boolean", "DEV_BUILD", "false")
        }
        create("desarrollo") {
            dimension = "distribucion"
            applicationIdSuffix = ".dev"
            versionNameSuffix = "-dev"
            buildConfigField("boolean", "DEV_BUILD", "true")
        }
    }

    // v1.7.1: clave de firma propia del proyecto para las compilaciones de prueba (debug).
    // Así el APK compilado en Android Studio y el compilado en la nube llevan la misma firma
    // y se puede instalar uno encima del otro sin desinstalar. NO usar para publicar en Google Play.
    // El keystore NO está en el repo (está en la Biblioteca del proyecto y en el PC). Si falta, se usa la firma debug normal.
    val devKeystore = rootProject.file("keystore/ltrconnect-dev.jks")
    signingConfigs {
        if (devKeystore.exists()) getByName("debug") {
            storeFile = rootProject.file("keystore/ltrconnect-dev.jks")
            storePassword = "ltrconnect"
            keyAlias = "ltrconnect-dev"
            keyPassword = "ltrconnect"
        }
    }

    buildTypes {
        getByName("debug") {
            if (devKeystore.exists()) signingConfig = signingConfigs.getByName("debug")
        }
        release {
            optimization {
                enable = true
                packageScope = setOf("androidx.**", "kotlin.**", "kotlinx.**")
            }
        }
    }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_11
        targetCompatibility = JavaVersion.VERSION_11
    }
}

dependencies {
    implementation(libs.androidx.activity.ktx)
    implementation(libs.androidx.appcompat)
    implementation(libs.androidx.constraintlayout)
    implementation(libs.androidx.core.ktx)
    implementation(libs.material)
    implementation(libs.androidx.viewpager2)
    testImplementation(libs.junit)
    androidTestImplementation(libs.androidx.espresso.core)
    androidTestImplementation(libs.androidx.junit)
}