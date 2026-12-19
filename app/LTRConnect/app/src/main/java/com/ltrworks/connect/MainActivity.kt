package com.ltrworks.connect

import android.app.AlertDialog

import android.Manifest
import android.app.Activity
import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothDevice
import android.bluetooth.BluetoothGatt
import android.bluetooth.BluetoothGattCallback
import android.bluetooth.BluetoothGattCharacteristic
import android.bluetooth.BluetoothGattDescriptor
import android.bluetooth.BluetoothProfile
import android.bluetooth.BluetoothManager
import android.bluetooth.le.ScanCallback
import android.bluetooth.le.ScanResult
import android.bluetooth.le.ScanSettings
import android.bluetooth.le.ScanFilter
import android.content.Context
import android.content.Intent
import android.content.SharedPreferences
import android.content.pm.PackageManager
import android.location.Location
import android.location.LocationListener
import android.location.LocationManager
import android.graphics.Color
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.Path
import android.graphics.RectF
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.os.Build
import android.os.Bundle
import android.os.Looper
import android.os.ParcelUuid
import android.os.SystemClock
import android.os.Handler
import android.view.Gravity
import android.view.MotionEvent
import android.animation.ObjectAnimator
import android.animation.ValueAnimator
import android.graphics.drawable.Drawable
import android.graphics.drawable.RippleDrawable
import android.graphics.drawable.StateListDrawable
import android.view.ViewGroup
import android.view.View
import android.widget.Button
import android.widget.EditText
import android.widget.Switch
import android.widget.Toast
import android.widget.Spinner
import android.widget.ArrayAdapter
import android.widget.FrameLayout
import android.widget.LinearLayout
import android.widget.ImageView
import android.widget.ScrollView
import android.widget.SeekBar
import android.widget.TextView
import java.util.UUID
import org.json.JSONArray
import org.json.JSONObject
import android.text.InputFilter
import android.util.Log
import android.text.SpannableString
import android.text.Spanned
import android.text.style.ForegroundColorSpan
import kotlin.math.sqrt
import kotlin.math.roundToInt

class MainActivity : Activity() {
    private data class HeaderIllustration(
        val id: String,
        val title: String,
        val description: String,
        val drawableRes: Int
    )

    // Catálogo ampliable: para añadir una cabecera nueva basta con incorporar
    // su recurso drawable-nodpi y una entrada aquí. El selector se genera solo.
    private val headerIllustrations = listOf(
        HeaderIllustration(
            id = "montero",
            title = "Mitsubishi Montero V20",
            description = "Coche y montaña",
            drawableRes = R.drawable.brand_montero
        ),
        HeaderIllustration(
            id = "mitsubishi_montero_v60",
            title = "Mitsubishi Montero V60",
            description = "Mitsubishi Montero V60",
            drawableRes = R.drawable.mitsubishi_montero_v60
        ),
        HeaderIllustration(
            id = "nissan_patrol",
            title = "Nissan Patrol GR",
            description = "Nissan Patrol GR",
            drawableRes = R.drawable.nissan_patrol
        ),
        HeaderIllustration(
            id = "nissan_patrol_gr_y60",
            title = "Nissan Patrol GR Y60",
            description = "Nissan Patrol GR Y60",
            drawableRes = R.drawable.nissan_patrol_gr_y60
        ),
        HeaderIllustration(
            id = "nissan_patrol_gr_y61",
            title = "Nissan Patrol GR Y61",
            description = "Nissan Patrol GR Y61",
            drawableRes = R.drawable.nissan_patrol_gr_y61
        ),
        HeaderIllustration(
            id = "jeep_wrangler",
            title = "Jeep Wrangler",
            description = "Jeep Wrangler",
            drawableRes = R.drawable.jeep_wrangler
        ),
        HeaderIllustration(
            id = "nissan_terrano_2",
            title = "Nissan Terrano II",
            description = "Nissan Terrano II",
            drawableRes = R.drawable.nissan_terrano_2
        ),
        HeaderIllustration(
            id = "tronco_movil",
            title = "Tronco Movil",
            description = "Tronco Movil",
            drawableRes = R.drawable.tronco_movil
        )

    )


    companion object {
        private const val REQUEST_BLE_PERMISSIONS = 100
        private const val REQUEST_GPS_PERMISSIONS = 101
        private const val REQUEST_SAVE_MAG_CSV = 102
        private const val PREFS_SETTINGS = "ltr_connect_settings"
        private const val PREFS_BLE = "ltr_connect_ble"
        private const val VEHICLE_GRACE_MS = 8000L
        private const val DEFAULT_HEADER_TEXT = "LTR Connect"
        private const val DEFAULT_HEADER_STYLE = "none"
        private const val DEFAULT_SCAN_SECONDS = 60
        private const val SERVICE_UUID = "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
        private const val CHAR_DATA_UUID = "beb5483e-36e1-4688-b7f5-ea07361b26a9"
        private const val CHAR_CONTROL_UUID = "beb5483e-36e1-4688-b7f5-ea07361b26aa"
        private const val CHAR_STATE_UUID = "beb5483e-36e1-4688-b7f5-ea07361b26ab"
        private val CCCD_UUID = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb")
    }

    private val serviceUuid = UUID.fromString(SERVICE_UUID)
    private val dataUuid = UUID.fromString(CHAR_DATA_UUID)
    private val controlUuid = UUID.fromString(CHAR_CONTROL_UUID)
    private val stateUuid = UUID.fromString(CHAR_STATE_UUID)

    // Paleta centralizada: conserva el aspecto oscuro de la app anterior y
    // ofrece el tema claro basado en la pantalla diurna de la consola.
    private val BLACK: Int get() = if (darkTheme) 0xFF080D13.toInt() else 0xFFDBE9F4.toInt()
    private val WHITE: Int get() = if (darkTheme) Color.WHITE else 0xFF10396D.toInt()
    private val BLUE: Int get() = if (darkTheme) 0xFF6399FF.toInt() else 0xFF0755F5.toInt()
    private val GREEN: Int get() = if (darkTheme) 0xFF31D28C.toInt() else 0xFF168579.toInt()
    private val GRIS: Int get() = if (darkTheme) 0xFF6B7296.toInt() else 0xFF52698E.toInt()
    // v1.6.2: color de los avisos del modo desarrollo.
    private val DEV_ORANGE: Int get() = if (darkTheme) 0xFFFF9F1C.toInt() else 0xFFC25E00.toInt()
    private val DARK: Int get() = if (darkTheme) 0xFF101722.toInt() else 0xFFF5FDFF.toInt()
    private val STROKE: Int get() = if (darkTheme) 0xFF6B7296.toInt() else 0xFF9AAEC4.toInt()

    private val settingsPrefs: SharedPreferences by lazy { getSharedPreferences(PREFS_SETTINGS, MODE_PRIVATE) }
    private val blePrefs: SharedPreferences by lazy { getSharedPreferences(PREFS_BLE, MODE_PRIVATE) }
    private var darkTheme = true
    private var autoConnectOnOpen = true // v1.7.1: por defecto se conectan al abrir todos los módulos guardados.
    private var autoReconnectEnabled = true // Mantiene la reconexión que ofrecía la app operativa.
    private var scanTimeoutSeconds = DEFAULT_SCAN_SECONDS
    private var showGpsEnabled = true // Mantiene visible el GPS que ya ofrecía la app anterior.
    private var vibrationEnabled = false
    private var keepScreenOnEnabled = true

    private var menuTextSize = "Normal"
    private var temperatureUnit = "°C"
    private var pressureUnit = "hPa"
    private var altitudeUnit = "m"
    private var headerText = DEFAULT_HEADER_TEXT
    private var headerStyle = DEFAULT_HEADER_STYLE
    private var lastTelemetryAt = 0L
    private var latestTelemetry = listOf<String>()
    private val magDiagnosticSamples = mutableListOf<String>()
    private var magDiagnosticActive = false
    private var magDiagnosticMtu = 23
    private var magDiagnosticMtuOk = false
    private lateinit var magDiagnosticStatusView: TextView
    private var magCalibrationState = "IDLE"
    private var magCalibrationProgress = 0
    private var magCalibrationError = ""
    private lateinit var magCalibrationStatusView: TextView
    private lateinit var altitudeReferenceStatusView: TextView
    private lateinit var magOffsetStatusView: TextView
    private var magOffsetStatusText = "Offset: esperando confirmación del ESP32"
    private var altitudeReferenceMeters = Float.NaN
    private var exteriorTemperatureOffset = 0.0f
    private var interiorTemperatureOffset = 0.0f
    private var longitudinalAlarmEnabled = false
    private var lateralAlarmEnabled = false
    private var longitudinalAlarmThreshold = Float.NaN
    private var lateralAlarmThreshold = Float.NaN
    private var lastLocation: Location? = null
    private var appInForeground = false
    private var hasConnectedThisSession = false
    private var manualDisconnect = false
    private var pendingScanPurpose = "MANUAL"
    private var pendingScanTarget: String? = null
    private var pendingSavedConnectAddress: String? = null
    private var scanPurpose = "MANUAL"
    // v1.7.3: botones de Conexión que muestran lo que está pasando (buscando / conectando).
    private var scanButton: Button? = null
    private var connectAllButton: Button? = null
    private var scanEndsAt = 0L
    private var connectAllQueued = 0
    private var scanTargetAddress: String? = null
    private var reconnectDeadline = 0L
    private var scanDeadlineElapsed = 0L
    private val discoveredDevices = linkedMapOf<String, Pair<BluetoothDevice, String>>()
    private lateinit var appRoot: FrameLayout
    private lateinit var menuScrim: View
    private lateinit var settingsContent: LinearLayout
    private lateinit var headerTitleView: TextView
    private lateinit var headerBrandBlock: LinearLayout
    private lateinit var gpsCard: LinearLayout

    private lateinit var statusView: TextView
    private lateinit var deviceList: LinearLayout
    private lateinit var menuPanel: LinearLayout
    private lateinit var configOptions: LinearLayout
    private lateinit var gpsView: TextView
    private lateinit var latitudeValueView: TextView
    private lateinit var longitudeValueView: TextView
    private lateinit var inclineLongitudinalView: TextView
    private lateinit var inclineLateralView: TextView
    private lateinit var longitudinalCarView: VehicleTiltView
    private lateinit var lateralCarView: VehicleTiltView
    private lateinit var pressureGaugeView: PressureGaugeView
    private lateinit var pressureValueView: TextView
    private lateinit var menuButton: Button
    private lateinit var telemetryOutside: TextView
    private lateinit var telemetryInside: TextView
    private lateinit var humidityOutside: TextView
    private lateinit var humidityInside: TextView
    private lateinit var headingView: TextView
    private val courtesyStateViews = mutableListOf<TextView>()
    private val courtesyPercentViews = mutableListOf<TextView>()
    private val courtesyBulbViews = mutableListOf<ImageView>()
    private val courtesyCardViews = mutableListOf<View>()
    private val courtesyPercentValues = IntArray(4) { 0 }
    private val courtesyOnValues = BooleanArray(4) { false }
    private val courtesyRemainingMs = LongArray(4) { 0L }
    private var courtesyRemainingKnown = false
    private var courtesyStateKnown = false
    private var courtesyConfigKnown = false
    private val lightingTimeValues = IntArray(8)
    private val lightingTimeViews = mutableListOf<TextView>()
    private val lightingTimeSeekViews = mutableListOf<SeekBar>()
    private val lightingRanges = intArrayOf(300000, 300000, 600000, 300000, 600000, 300000, 120000, 120000)
    private val lightingCommands = listOf("LIGHT_UNLOCK_MS", "LIGHT_LOCK_MS", "LIGHT_DOOR_MAX_MS", "LIGHT_DOOR_DELAY_MS", "LIGHT_MANUAL_MS", "LIGHT_CONTACT_MS", "LIGHT_FADE_IN_MS", "LIGHT_FADE_OUT_MS")
    private val lightingInfo = listOf(
        "Tiempo durante el cual las luces de cortesía permanecen activadas tras desbloquear el vehículo.",
        "Tiempo de espera antes de iniciar el apagado de las luces tras bloquear el vehículo.",
        "Tiempo máximo que las luces de cortesía permanecerán activadas por una puerta abierta. Al alcanzar este límite, no se reactivarán mientras la puerta siga abierta.",
        "Tiempo que transcurre desde el cierre de la puerta antes de iniciar el apagado de las luces.",
        "Tiempo máximo que una luz activada manualmente permanecerá encendida. El temporizador funciona individualmente para cada luz.",
        "Tiempo durante el cual las luces de cortesía permanecen activadas después de retirar el contacto del vehículo.",
        "Tiempo que tardan las luces en aumentar progresivamente su intensidad hasta alcanzar el nivel establecido.",
        "Tiempo que tardan las luces en disminuir progresivamente su intensidad hasta apagarse."
    )
    private var courtesyPopupIndex: Int? = null
    private var courtesyPopupSeek: SeekBar? = null
    private var courtesyPopupValue: TextView? = null
    private var courtesyPopupCurrent: TextView? = null
    // v1.7.0/1.7.1: módulos LTR. Cada módulo detectado tiene su pestaña en el menú y su página en la
    // pantalla principal. Se ve si ese módulo está conectado e identificado (MODULE,...) o si hay acceso
    // técnico (versión DEV). Si deja de detectarse, su pestaña y su página desaparecen.
    private enum class LtrModulo(val pestana: String, val etiquetaMenu: String, val nombreCorto: String, val idBle: String) {
        NAV("Módulo Navegación", "Módulo\nNavegación", "Navegación", "MODULE,LTR_CONSOLE_V1"),
        CTRL("Módulo Control", "Módulo\nControl", "Control", "MODULE,LTR_CTRL_V1"),
        CONF("Módulo Confort", "Módulo\nConfort", "Confort", "MODULE,LTR_CONF_V1"),
        CRUC("Control Crucero", "Control\nCrucero", "Crucero", "MODULE,LTR_CRUC_V1"),
        SEC("Módulo Seguridad", "Módulo\nSeguridad", "Seguridad", "MODULE,LTR_SEC_V1")
    }

    // v1.7.1: un enlace BLE por módulo guardado. La app se conecta a todos a la vez.
    private inner class BleLink(val address: String) {
        var gatt: BluetoothGatt? = null
        var data: BluetoothGattCharacteristic? = null
        var control: BluetoothGattCharacteristic? = null
        var state: BluetoothGattCharacteristic? = null
        var connected = false        // enlace GATT establecido
        var ready = false            // notificaciones activas: ya se pueden enviar órdenes
        var module: LtrModulo? = null
        var mtu = 23
        var waitingAuto = false      // conexión en espera: Android la completa cuando el módulo aparezca
        var manualDisconnect = false // desconectado por el usuario: no se reconecta solo
        val pendingNotifications = mutableListOf<BluetoothGattCharacteristic>()
        val queue = ArrayDeque<String>()
        var writeInProgress = false
        var pendingBrightness: String? = null
        val writeRetry = Runnable { writeNextCommand(this) }
        val connectTimeout = Runnable { onConnectTimeout(this) }
        val name: String get() = blePrefs.getString("device_name_$address", "Módulo LTR") ?: "Módulo LTR"
    }
    private val links = linkedMapOf<String, BleLink>()
    // v1.8.0: vehículos
    @Volatile private var activeVehicleId: String? = null
    private var vehicleSwitchGraceUntil = 0L
    private lateinit var vehicleNoticeView: TextView
    private fun linkForGatt(gatt: BluetoothGatt): BleLink? = links.values.firstOrNull { it.gatt === gatt }
    // v1.8.0: solo cuentan los enlaces del vehículo activo; los de otro vehículo quedan «aparcados».
    private fun linkFor(module: LtrModulo): BleLink? = links.values.firstOrNull { it.ready && it.module == module && isActiveLink(it) }
    private fun moduleConnected(module: LtrModulo): Boolean = linkFor(module) != null
    private fun connectedModules(): List<LtrModulo> = links.values.filter { it.ready && isActiveLink(it) }.mapNotNull { it.module }.distinct()
    private fun anyLinkReady(): Boolean = links.values.any { it.ready && isActiveLink(it) }
    // Compatibilidad: el código del Módulo Navegación sigue usando estos nombres, ahora referidos a su enlace.
    private val navLink: BleLink? get() = linkFor(LtrModulo.NAV)
    private val connectedGatt: BluetoothGatt? get() = navLink?.gatt
    private val gattReady: Boolean get() = navLink != null
    private val noQueue = ArrayDeque<String>()
    private val commandQueue: ArrayDeque<String> get() = navLink?.queue ?: noQueue.also { it.clear() }
    private val commandWriteInProgress: Boolean get() = navLink?.writeInProgress == true
    private var pendingBrightnessCommand: String?
        get() = navLink?.pendingBrightness
        set(value) { navLink?.pendingBrightness = value }
    private val navigationModuleDetected: Boolean get() = moduleConnected(LtrModulo.NAV)
    private val fixedCategories = listOf("Conexión", "Apariencia", "Preferencias", "Cabecera", "Información")
    private val navigationSubpages = setOf("Sensores y calibración", "Iluminación", "Energía y reposo", "Sensor de luz")
    // v1.7.0: datos del Módulo Control (firmware CTRL v0.1.0, sensor DS18B20 "T1").
    private var ctrlT1: Float? = null
    private var ctrlT1State = -1               // -1 sin datos · 0 normal · 1 alarma · 2 sensor averiado
    private var ctrlAlarmKnown = false
    private var ctrlAlarmEnabled = false
    private var ctrlAlarmThreshold = 30.0f     // °C, siempre en °C (es lo que guarda el módulo)
    private var ctrlFirmware: String? = null
    private var ctrlSensorName: String? = null
    private var ctrlLastAlarmAt = 0L
    private var ctrlPageValueView: TextView? = null
    private var ctrlPageStateView: TextView? = null
    private var ctrlThresholdView: TextView? = null
    private var ctrlAlarmSwitch: Switch? = null
    private var ctrlConfigView: TextView? = null
    private var ctrlUpdatingUi = false
    private val ctrlThresholdRange = -40.0f..125.0f
    private lateinit var controlDashboardCard: LinearLayout
    private lateinit var controlDashboardValue: TextView
    private lateinit var controlDashboardState: TextView
    private val ctrlSendAlarmRunnable = Runnable { sendControlAlarmConfig() }
    // v1.6.2: acceso técnico. Si está activo, las pestañas de los módulos se ven aunque no haya
    // conexión (los comandos siguen sin enviarse: sendCommand exige conexión).
    // Hoy solo lo activa la versión de desarrollo (sabor "desarrollo", BuildConfig.DEV_BUILD),
    // y en ella se puede alternar entre vista desarrollador y vista usuario (devViewEnabled).
    // Más adelante se añadirá aquí el desbloqueo por desafío firmado para soporte a clientes.
    private var devViewEnabled = true
    private var devModeBadge: TextView? = null
    private val devAccessActive: Boolean get() = BuildConfig.DEV_BUILD && devViewEnabled
    private fun navigationModuleVisible(): Boolean = moduleVisible(LtrModulo.NAV)
    private fun moduleVisible(module: LtrModulo): Boolean = moduleConnected(module) || devAccessActive
    private fun pageVisible(page: String): Boolean {
        LtrModulo.values().firstOrNull { it.pestana == page }?.let { return moduleVisible(it) }
        if (page in navigationSubpages) return moduleVisible(LtrModulo.NAV)
        return true
    }
    // v1.5.9: configuración sencilla (valores predeterminados) o avanzada (sliders y +/-).
    private var advancedSettings = false
    // Valores predeterminados del modo sencillo, en ms, en el orden de lightingCommands.
    private val lightingPresets = listOf(
        intArrayOf(15000, 30000, 60000, 120000),   // Cortesía tras desbloqueo
        intArrayOf(5000, 10000, 20000, 30000),     // Cortesía tras bloqueo
        intArrayOf(60000, 180000, 300000, 600000), // Máximo con puerta abierta
        intArrayOf(10000, 20000, 30000, 60000),    // Retardo tras cierre de puerta
        intArrayOf(60000, 180000, 300000, 600000), // Temporizador manual
        intArrayOf(10000, 20000, 30000, 60000),    // Cortesía tras retirar contacto
        intArrayOf(0, 500, 1000, 2000),            // Fade-in
        intArrayOf(0, 500, 1000, 2000)             // Fade-out
    )
    private val lightingPresetButtons = mutableListOf<List<Button>>()
    // v1.5.9: reposo (Deep Sleep) del módulo, firmware v0.9.5.
    private var sleepConfigKnown = false
    private var sleepDelaySeconds = 60          // Bloqueo -> Deep Sleep
    private var sleepBackupMinutes = 720        // Respaldo sin bloqueo (12 h)
    private var sleepLockRemainingS = -1L
    private var sleepBackupRemainingS = -1L
    private val sleepDelayPresets = intArrayOf(30, 60, 120, 300)
    private val sleepBackupPresets = intArrayOf(360, 720, 1440, 2880)
    private val sleepDelayRange = 10..3600
    private val sleepBackupRange = 1..10080
    private var sleepDelayValueView: TextView? = null
    private var sleepBackupValueView: TextView? = null
    private var sleepDelaySeek: SeekBar? = null
    private var sleepBackupSeek: SeekBar? = null
    private var sleepDelayPresetButtons: List<Button> = emptyList()
    private var sleepBackupPresetButtons: List<Button> = emptyList()
    private var sleepStatusView: TextView? = null
    // v1.6.1: sensor de luz (LDR) del módulo, firmware v0.9.9.
    private var ldrConfigKnown = false
    private var ldrAuto = false
    private var ldrThreshold = 1200            // ADC 0-4095
    private var ldrHysteresis = 200            // ADC
    private var ldrStabilitySeconds = 3
    private var ldrInverted = false
    private var ldrReading = -1                // ADC filtrado, -1 = sin lectura
    private var ldrNight = false               // tema que dicta el LDR
    private var ldrError = ""
    private val ldrThresholdRange = 50..4045
    private val ldrHysteresisRange = 20..1000
    private val ldrStabilityRange = 1..60
    // Modo sencillo: sensibilidad = luz a la que pasa a noche (sentido normal; se refleja si está invertido).
    private val ldrSensitivityPresets = intArrayOf(600, 1000, 1500, 2000)
    private val ldrSensitivityLabels = listOf("Baja", "Media", "Alta", "Muy alta")
    private var ldrAutoSwitch: Switch? = null
    private var ldrInvertSwitch: Switch? = null
    private var ldrReadingView: TextView? = null
    private var ldrThresholdValueView: TextView? = null
    private var ldrHysteresisValueView: TextView? = null
    private var ldrStabilityValueView: TextView? = null
    private var ldrThresholdSeek: SeekBar? = null
    private var ldrHysteresisSeek: SeekBar? = null
    private var ldrStabilitySeek: SeekBar? = null
    private var ldrPresetButtons: List<Button> = emptyList()
    private var ldrStatusView: TextView? = null
    private val ldrPollRunnable = object : Runnable {
        override fun run() {
            if (menuExpanded && selectedSettingsPage == "Sensor de luz") {
                if (connectedGatt != null && gattReady && commandQueue.none { it == "LDR_GET" }) sendCommand("LDR_GET")
                reconnectHandler.postDelayed(this, 1000L)
            }
        }
    }
    private lateinit var offlinePanel: LinearLayout
    private lateinit var dashboardRoot: LinearLayout
    private lateinit var dashboardFunctionalContainer: LinearLayout
    private lateinit var navigationModuleDisplay: LinearLayout
    private lateinit var navigationModuleDataContainer: LinearLayout
    private lateinit var navigationModulePlaceholder: TextView
    private lateinit var altitudeView: TextView

    private lateinit var headingLeftView: TextView

    private lateinit var headingRightView: TextView
    private lateinit var modeButtons: List<Button>
    private lateinit var bankButtons: List<Button>
    private lateinit var brightnessSeek: SeekBar
    private lateinit var ambientSeekControl: SeekBar
    private lateinit var brightnessValue: TextView
    private lateinit var sliderPanel: LinearLayout


    private val reconnectHandler = Handler(Looper.getMainLooper())
    private var scanning = false
    private var menuExpanded = false
    private var selectedSettingsPage = "Conexión"

    private val categoryButtons = mutableMapOf<String, LinearLayout>()
    private val categoryLabels = mutableMapOf<String, TextView>()
    private var locationManager: LocationManager? = null
    private var locationListener: LocationListener? = null
    private var currentProfile = 0
    private var currentBank = 0
    private val bankValues = IntArray(3) { 50 }
    private var suppressSeekCallback = false

    private val bluetoothAdapter: BluetoothAdapter?
        get() = (getSystemService(Context.BLUETOOTH_SERVICE) as BluetoothManager).adapter

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        loadAppPreferences()
        ensureVehicles()
        buildInterface()
        updateModeButtons()
        updateBankButtons()
        updateBrightnessControl()
        applyKeepScreenOn()
        // v1.7.1: sin módulos guardados se buscan; con módulos guardados se conectan todos a la vez.
        if (savedDeviceAddresses().isEmpty()) {
            checkPermissionsAndScan("INITIAL", null)
        } else if (autoConnectOnOpen) {
            // v1.8.0: unos segundos de margen para que gane el último vehículo usado si hay dos cerca.
            if (loadVehicles().size > 1) {
                vehicleSwitchGraceUntil = SystemClock.elapsedRealtime() + VEHICLE_GRACE_MS
                reconnectHandler.postDelayed(vehicleGraceRunnable, VEHICLE_GRACE_MS)
            }
            connectAllSaved()
        }
    }

    private fun buildInterface() {
        // v1.7.1: las páginas se vuelven a crear si se reconstruye la interfaz (p. ej. cambio de tema).
        pageViews.clear()
        pageModules = emptyList()
        lastShownPage = null
        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(BLACK)
            setPadding(dp(6), dp(25), dp(6), dp(14))
        }

        // Cabecera textual configurable. El catálogo de ilustraciones queda pendiente de los diseños aprobados.
        val header = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            clipChildren = false
            clipToPadding = false
        }
        menuButton = textButton("☰", 25f).apply {
            setOnClickListener { controlFeedback(this); toggleMainMenu() }
            minWidth = 0
        }
        header.addView(menuButton, LinearLayout.LayoutParams(dp(30), dp(40)))
        headerBrandBlock = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER
        }
        headerTitleView = TextView(this).apply {
            text = headerText
            textSize = 23f
            typeface = Typeface.create("sans-serif", Typeface.BOLD_ITALIC)
            setTextColor(BLUE)
            gravity = Gravity.CENTER
            maxLines = 1
        }
        // La cabecera admite dos líneas cuando se muestra la ilustración.
        header.addView(headerBrandBlock, LinearLayout.LayoutParams(0, dp(105), 1.2f))
        updateHeaderDisplay()
        val statusColumn = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER
            clipChildren = false
            clipToPadding = false
        }
        statusView = TextView(this).apply {
            text = "● Sin conexión"
            textSize = 10f
            setTextColor(BLUE)
            gravity = Gravity.CENTER
            maxWidth = dp(118)
            maxLines = 3
            setPadding(dp(4), dp(3), dp(4), dp(3))
            background = rounded(BLACK, STROKE, 2)
        }
        statusColumn.addView(statusView, LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.WRAP_CONTENT,
            LinearLayout.LayoutParams.WRAP_CONTENT
        ))
        // v1.8.0: aviso «también está cerca otro vehículo»; al tocarlo se cambia a ese vehículo.
        vehicleNoticeView = TextView(this).apply {
            textSize = 8f
            setTextColor(DEV_ORANGE)
            typeface = Typeface.DEFAULT_BOLD
            gravity = Gravity.CENTER
            maxWidth = dp(118)
            setPadding(dp(5), dp(3), dp(5), dp(3))
            background = rounded(BLACK, DEV_ORANGE, 1)
            visibility = View.GONE
            setOnClickListener {
                controlFeedback(this)
                (tag as? String)?.let { setActiveVehicle(it, auto = false) }
            }
        }
        statusColumn.addView(vehicleNoticeView, LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.WRAP_CONTENT,
            LinearLayout.LayoutParams.WRAP_CONTENT
        ).apply { topMargin = dp(3) })
        if (BuildConfig.DEV_BUILD) {
            // v1.6.2: indicador fijo de la versión de desarrollo. Al tocarlo se alterna entre
            // vista desarrollador (todas las pestañas) y vista usuario (como la app de clientes).
            devModeBadge = TextView(this).apply {
                textSize = 7f
                letterSpacing = 0.08f
                typeface = Typeface.DEFAULT_BOLD
                gravity = Gravity.CENTER
                setPadding(dp(6), dp(4), dp(6), dp(4))
                setOnClickListener { controlFeedback(this); setDevView(!devViewEnabled) }
            }
            statusColumn.addView(devModeBadge)
            updateDevModeBadge()
        }
        statusColumn.addView(TextView(this).apply {
            text = "POWERED BY"
            textSize = 6f
            letterSpacing = 0.12f
            typeface = Typeface.DEFAULT_BOLD
            setTextColor(GRIS)
            gravity = Gravity.CENTER
            translationX = dp(4).toFloat()
            translationY = dp(10).toFloat()
        })

        statusColumn.addView(TextView(this).apply {
            text = "LTR Works"
            textSize = 8f
            letterSpacing = 0.18f
            typeface = Typeface.DEFAULT_BOLD
            setTextColor(GRIS)
            gravity = Gravity.CENTER
            translationX = dp(4).toFloat()
            translationY = dp(10).toFloat()
        })
        setStatus(statusView.text, connected = false)
        header.addView(statusColumn, LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.WRAP_CONTENT,
            LinearLayout.LayoutParams.WRAP_CONTENT
        ))
        root.addView(header)

        // Panel estilizado que sustituye toda la interfaz funcional cuando no hay módulo.
        offlinePanel = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER
            setPadding(dp(20), dp(28), dp(20), dp(28))
            background = rounded(BLACK, BLUE, 2)
        }
        val btSymbol = TextView(this).apply {
            text = "ᛒ"
            textSize = 70f
            typeface = Typeface.DEFAULT
            gravity = Gravity.CENTER
            setTextColor(BLUE)
            background = rounded(BLACK, STROKE, 3)
            setPadding(dp(18), dp(6), dp(18), dp(6))
        }
        offlinePanel.addView(btSymbol, LinearLayout.LayoutParams(dp(120), dp(120)).apply { gravity = Gravity.CENTER })
        offlinePanel.addView(TextView(this).apply {
            text = "✕"
            textSize = 30f
            typeface = Typeface.DEFAULT_BOLD
            setTextColor(Color.RED)
            gravity = Gravity.CENTER
        }, LinearLayout.LayoutParams(dp(44), dp(44)).apply { gravity = Gravity.CENTER; topMargin = -dp(14) })
        offlinePanel.addView(TextView(this).apply {
            text = "Ningún módulo\nconectado"
            textSize = 25f
            typeface = Typeface.DEFAULT_BOLD
            setTextColor(BLUE)
            gravity = Gravity.CENTER
            setPadding(0, dp(8), 0, dp(12))
        })
        val divider = View(this).apply { setBackgroundColor(BLUE) }
        offlinePanel.addView(divider, LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, dp(2)).apply { topMargin = dp(10); bottomMargin = dp(18) })
        offlinePanel.addView(TextView(this).apply {
            text = "Entra en Ajustes y comprueba\nla conexión."
            textSize = 17f
            setTextColor(GRIS)
            gravity = Gravity.CENTER
            setPadding(0, dp(4), 0, dp(18))
        })
        val settingsAction = textButton("⚙  AJUSTES", 19f).apply {
            setTextColor(BLUE)
            background = rounded(BLACK, BLUE, 2)
            setOnClickListener { showSettingsOverlay("Conexión") }
        }
        offlinePanel.addView(settingsAction, LinearLayout.LayoutParams(dp(230), dp(52)).apply { gravity = Gravity.CENTER })
        // v1.7.1: el panel sin conexión va en su propio contenedor, debajo de la cabecera fija.
        offlineHolder = ScrollView(this).apply { isFillViewport = true; isVerticalScrollBarEnabled = false }
        offlineHolder.addView(LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            addView(offlinePanel, marginParams(top = 20))
        })

        // La navegación se construye como una superposición independiente al final
        // de esta función. No forma parte del flujo vertical de la pantalla principal.
        deviceList = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }

        // Contenedor del contenido que depende del módulo de navegación.
        navigationModuleDisplay = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        navigationModulePlaceholder = valueText(
            "Ningún módulo conectado, por favor, entre a ajustes y compruebe la conexión",
            14f, GRIS
        ).apply { gravity = Gravity.CENTER; setPadding(dp(12), dp(24), dp(12), dp(24)) }
        navigationModuleDisplay.addView(navigationModulePlaceholder)
        navigationModuleDataContainer = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        navigationModuleDisplay.addView(navigationModuleDataContainer)
        root.addView(navigationModuleDisplay, marginParams(top = 7))
        applyNavigationModuleDisplay()

        // Sensores ambientales y brújula: tres columnas como en el diseño aprobado.
        val climate = horizontalCard()
        val exterior = verticalColumn()
        exterior.addView(sectionTitle("EXTERIOR"))
        telemetryOutside = valueText("—.-°", 31f, WHITE)
        humidityOutside = valueText("💧 —%", 23f, GREEN)
        exterior.addView(telemetryOutside)
        exterior.addView(humidityOutside)
        val compass = verticalColumn().apply { gravity = Gravity.CENTER }
        // Iconos decorativos eliminados para compactar la tarjeta superior.

        val headingRow = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER
            translationY = -dp(6).toFloat()
        }

        headingLeftView = valueText("—", 15f, Color.GRAY)
        headingRow.addView(
            headingLeftView,
            LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1.3f)
        )

        headingView = valueText("—", 35f, GREEN).apply {
            isSingleLine = true
        }
        headingRow.addView(
            headingView,
            LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1.3f)
        )

        headingRightView = valueText("—", 15f, Color.GRAY)
        headingRow.addView(
            headingRightView,
            LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f)
        )

        compass.addView(
            headingRow,
            LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                LinearLayout.LayoutParams.WRAP_CONTENT
            )
        )

        altitudeView = valueText("— m", 25f, WHITE).apply {
            translationY = -dp(6).toFloat()
        }
        compass.addView(altitudeView)
        val interior = verticalColumn()
        interior.addView(sectionTitle("INTERIOR"))
        telemetryInside = valueText("—.-°", 31f, WHITE)
        humidityInside = valueText("💧 —%", 23f, GREEN)
        interior.addView(telemetryInside)
        interior.addView(humidityInside)
        climate.addView(exterior, LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f))
        addDivider(climate, 1, 65) // línea separadora temperatura exterior de brújula
        climate.addView(compass, LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1.05f))
        addDivider(climate, 1, )
        climate.addView(interior, LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f))
        navigationModuleDataContainer.addView(climate, marginParams(top = 0))

        // ============================================================
        // INCLINÓMETRO
        // ============================================================

        // Crea la tarjeta exterior con el título.
        val inclination = verticalCard("INCLINACIÓN").apply { setPadding(dp(8), dp(3), dp(8), dp(4)) }

        // Fila horizontal que contiene las dos columnas y el separador.
        // Gravity.CENTER: centra verticalmente el contenido de la fila.
        val inclineRow = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER
        }

        // ------------------------------------------------------------
        // COLUMNA IZQUIERDA: INCLINACIÓN LONGITUDINAL
        // ------------------------------------------------------------

        // Contenedor del coche longitudinal y su lectura.
        // HORIZONTAL: coloca el coche y el valor uno al lado del otro.
        val longitudinalColumn = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER
        }

        // Crea el dibujo del coche visto de perfil.
        longitudinalCarView = VehicleTiltView(this, sideView = true)
        longitudinalCarView.translationX = dp(10).toFloat()

        // TAMAÑO DEL COCHE LONGITUDINAL:
        // dp(99) = anchura del espacio asignado al dibujo.
        // dp(61) = altura del espacio asignado al dibujo.
        // Modifica ambos valores en la misma proporción para mantener
        // las proporciones del tamaño del dibujo.
        longitudinalColumn.addView(
            longitudinalCarView,
            LinearLayout.LayoutParams(dp(99), dp(61))
        )

// Crea el texto que muestra el ángulo longitudinal.
// 20f = tamaño del texto.
// GREEN = color del texto.
        inclineLongitudinalView = valueText("0.0°", 20f, GREEN)

// ESPACIO DEL VALOR LONGITUDINAL:
// 0 = anchura calculada automáticamente mediante weight.
// dp(48) = altura asignada al espacio del valor.
// 1f = peso relativo; determina cuánto espacio horizontal
// recibe el valor dentro de su columna.
        longitudinalColumn.addView(
            inclineLongitudinalView,
            LinearLayout.LayoutParams(0, dp(48), 1f)
        )

// ANCHURA DE LA COLUMNA IZQUIERDA:
// 0 = anchura distribuida mediante weight.
// dp(78) = altura de la columna.
// 1.3f = peso relativo frente a la columna derecha.
// Cuanto mayor sea este número, más ancha será la columna izquierda.
        inclineRow.addView(
            longitudinalColumn,
            LinearLayout.LayoutParams(0, dp(65), 1.27f)
        )

// ------------------------------------------------------------
// SEPARADOR VERTICAL
// ------------------------------------------------------------

// 1 = grosor de la línea en dp.
// 58 = altura de la línea en dp.
// Para hacerla más alta, aumenta el segundo valor.
        addDivider(inclineRow, 1, 58)

// ------------------------------------------------------------
// COLUMNA DERECHA: INCLINACIÓN LATERAL
// ------------------------------------------------------------

// Contenedor del coche frontal y su lectura.
        val lateralColumn = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER
        }

// Crea el dibujo del coche visto de frente.
        lateralCarView = VehicleTiltView(this, sideView = false)
        lateralCarView.translationX = dp(10).toFloat()

// TAMAÑO DEL COCHE FRONTAL:
// dp(61) = anchura del espacio asignado al dibujo.
// dp(54) = altura del espacio asignado al dibujo.
        val lateralCarParams = LinearLayout.LayoutParams(dp(61), dp(54))

// SEPARACIÓN RESPECTO AL SEPARADOR CENTRAL:
// dp(8) = margen izquierdo del dibujo.
// Aumenta este valor para desplazar el coche hacia la derecha.
        lateralCarParams.leftMargin = dp(8)

// Añade el coche frontal con las dimensiones y el margen anteriores.
        lateralColumn.addView(lateralCarView, lateralCarParams)

// Crea el texto que muestra el ángulo lateral.
// 20f = tamaño del texto.
// GREEN = color del texto.
        inclineLateralView = valueText("0.0°", 20f, GREEN)

// ESPACIO DEL VALOR LATERAL:
// 0 = anchura calculada automáticamente mediante weight.
// dp(48) = altura asignada al espacio del valor.
// 1f = peso relativo dentro de la columna derecha.
        lateralColumn.addView(
            inclineLateralView,
            LinearLayout.LayoutParams(0, dp(48), 1f)
        )

// ANCHURA DE LA COLUMNA DERECHA:
// 0 = anchura distribuida mediante weight.
// dp(78) = altura de la columna.
// 1f = peso relativo frente a la columna izquierda.
// Si aumentas el peso de la columna izquierda, esta tendrá
// proporcionalmente menos espacio disponible.
        inclineRow.addView(
            lateralColumn,
            LinearLayout.LayoutParams(0, dp(65), 1f)
        )

// Añade la fila completa a la tarjeta del inclinómetro.
        inclination.addView(inclineRow)

// Añade la tarjeta a la pantalla.
// top = 7 dp de separación respecto al elemento anterior.
        navigationModuleDataContainer.addView(inclination, marginParams(top = 7))


        // CONTROL DE LUCES DE CORTESÍA: zona superior toggle y menú inferior brillo.
        root.addView(sectionSeparator("LUCES DE CORTESÍA"), marginParams(top = 8))
        val courtesyLights = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER }
        courtesyStateViews.clear(); courtesyPercentViews.clear(); courtesyBulbViews.clear(); courtesyCardViews.clear()
        listOf("L1", "L2", "L3", "L4").forEachIndexed { index, label ->
            val card = LinearLayout(this).apply {
                orientation = LinearLayout.VERTICAL; gravity = Gravity.CENTER_HORIZONTAL
                setPadding(dp(4), dp(5), dp(4), dp(4)); background = rounded(BLACK, STROKE, 2)
            }
            val bulb = ImageView(this).apply {
                setImageResource(R.drawable.ic_courtesy_bulb)
                setColorFilter(GRIS)
                contentDescription = "Luz apagada"
                scaleType = ImageView.ScaleType.FIT_CENTER
            }
            val name = valueText(label, 15f, BLUE)
            val state = valueText("—", 12f, GRIS)
            val percent = valueText("—%", 12f, GRIS)
            courtesyStateViews.add(state); courtesyPercentViews.add(percent); courtesyBulbViews.add(bulb); courtesyCardViews.add(card)
            card.addView(bulb, LinearLayout.LayoutParams(dp(28), dp(28))); card.addView(name); card.addView(state); card.addView(percent)
            val settings = TextView(this).apply {
                text = "☰"; textSize = 18f; setTextColor(BLUE); gravity = Gravity.CENTER
                contentDescription = "Ajustes de $label"
            }
            card.addView(settings, LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, dp(28)))
            settings.setOnClickListener { showCourtesyLightSlider(index, label) }
            card.setOnClickListener { sendCommand("LIGHT_TOGGLE,${index + 1}") }
            courtesyLights.addView(card, LinearLayout.LayoutParams(0, dp(110), 1f).apply { if (index > 0) marginStart = dp(5) })
        }
        root.addView(courtesyLights, marginParams(top = 5))

        root.addView(sectionSeparator("LUZ AMBIENTE"), marginParams(top = 8))
        val ambientPanel = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setPadding(dp(6), dp(8), dp(6), dp(8))
            background = rounded(BLACK, STROKE, 2)
        }
        ambientPanel.addView(ImageView(this).apply {
            setImageResource(R.drawable.sun_fader)
            scaleType = ImageView.ScaleType.FIT_CENTER
            setColorFilter(GREEN)
        }, LinearLayout.LayoutParams(dp(30), dp(32)))
        val ambientValue = valueText("0 %", 17f, WHITE).apply {
            gravity = Gravity.CENTER
            background = rounded(BLACK, STROKE, 2)
            setPadding(dp(5), dp(4), dp(5), dp(4))
        }

        var lastAmbientSendAt = 0L

        ambientSeekControl = SeekBar(this).apply {
            max = 100
            progress = 0
            isEnabled = true
            progressTintList = android.content.res.ColorStateList.valueOf(BLUE)
            thumbTintList = android.content.res.ColorStateList.valueOf(BLUE)

            setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
                override fun onProgressChanged(seekBar: SeekBar, value: Int, fromUser: Boolean) {
                    ambientValue.text = "$value %"

                    if (fromUser) {
                        val now = SystemClock.elapsedRealtime()

                        if (now - lastAmbientSendAt >= 100L) {
                            lastAmbientSendAt = now
                            commandQueue.removeIf { it.startsWith("AMBIENT_PWM,") }
                            sendCommand("AMBIENT_PWM,$value")
                        }
                    }
                }

                override fun onStartTrackingTouch(seekBar: SeekBar) {
                    controlFeedback(seekBar)
                }

                override fun onStopTrackingTouch(seekBar: SeekBar) {
                    commandQueue.removeIf { it.startsWith("AMBIENT_PWM,") }
                    sendCommand("AMBIENT_PWM,${seekBar.progress}")
                }
            })
        }

        ambientPanel.addView(ambientSeekControl, LinearLayout.LayoutParams(0, dp(34), 1f))
        ambientPanel.addView(ambientValue, LinearLayout.LayoutParams(dp(62), dp(34)))
        root.addView(ambientPanel, marginParams(top = 5))

        root.addView(sectionSeparator("MODO DE PANTALLA"), marginParams(top = 8))
        val modes = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER }
        val modeLabels = listOf("DÍA\n1", "NOCHE\n1", "DÍA\n2", "NOCHE\n2")
        modeButtons = modeLabels.mapIndexed { index, label ->
            val button = textButton(label, 16f)
            button.setOnClickListener { controlFeedback(button); sendCommand("MODE,$index") }
            modes.addView(button, LinearLayout.LayoutParams(0, dp(39), 1f).apply { if (index > 0) marginStart = dp(5) })
            button
        }
        root.addView(modes, marginParams(top = 5))

        root.addView(sectionSeparator("BANCO DE BRILLO"), marginParams(top = 8))
        val banks = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER }
        bankButtons = (0..2).map { index ->
            val button = ImageButtonWithLabel(this, index)
            button.setOnClickListener { controlFeedback(button); sendCommand("BANK,$index") }
            banks.addView(button, LinearLayout.LayoutParams(0, dp(42), 1f).apply { if (index > 0) marginStart = dp(5) })
            button
        }
        root.addView(banks, marginParams(top = 5))

        sliderPanel = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setPadding(dp(6), dp(8), dp(6), dp(8))
            background = rounded(BLACK, STROKE, 2)
        }
        sliderPanel.addView(ImageView(this).apply {
            setImageResource(R.drawable.sun_fader)
            scaleType = ImageView.ScaleType.FIT_CENTER
        }, LinearLayout.LayoutParams(dp(30), dp(32)))
        brightnessSeek = SeekBar(this).apply {
            max = 100
            progress = 50
            progressTintList = android.content.res.ColorStateList.valueOf(BLUE)
            thumbTintList = android.content.res.ColorStateList.valueOf(BLUE)
            setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
                override fun onProgressChanged(seekBar: SeekBar, progress: Int, fromUser: Boolean) {
                    if (!suppressSeekCallback && fromUser) {
                        val (minimum, maximum) = brightnessLimits()
                        val safeValue = progress.coerceIn(minimum, maximum)
                        if (safeValue != progress) {
                            suppressSeekCallback = true; seekBar.progress = safeValue; suppressSeekCallback = false
                        }
                        brightnessValue.text = "$safeValue %"
                        bankValues[currentBank] = safeValue
                        sendBrightnessRealtime(safeValue)
                        updateBrightnessControlRangeOnly()
                    }
                }
                override fun onStartTrackingTouch(seekBar: SeekBar) { controlFeedback(seekBar) }
                override fun onStopTrackingTouch(seekBar: SeekBar) {
                    if (!suppressSeekCallback) {
                        val requested = seekBar.progress.coerceIn(brightnessLimits().first, brightnessLimits().second)
                        pendingBrightnessCommand = null
                        sendCommand("BRIGHT,$requested")
                    }
                }
            })
        }
        sliderPanel.addView(brightnessSeek, LinearLayout.LayoutParams(0, dp(34), 1f))
        brightnessValue = valueText("50 %", 17f, WHITE).apply {
            gravity = Gravity.CENTER
            background = rounded(BLACK, STROKE, 2)
            setPadding(dp(5), dp(4), dp(5), dp(4))
        }
        sliderPanel.addView(brightnessValue, LinearLayout.LayoutParams(dp(62), dp(34)))
        root.addView(sliderPanel, marginParams(top = 5))

        // Posición y presión en una sola tarjeta compacta.
        val location = horizontalCard().apply { setPadding(dp(5), dp(15), dp(5), dp(15)) }
        gpsCard = location
        val gpsColumn = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; gravity = Gravity.CENTER }
        gpsColumn.addView(sectionTitle("POSICIÓN (GPS móvil)").apply {
            translationY = -dp(5).toFloat()
        })
        val gpsRow = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER }
        gpsRow.addView(LocationPinView(this), LinearLayout.LayoutParams(dp(34), dp(53)))
        val coordinateColumn = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; gravity = Gravity.CENTER_VERTICAL }
        val latRow = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER_VERTICAL }
        latRow.addView(valueText("Lat:", 14f, BLUE), LinearLayout.LayoutParams(dp(34), dp(22)))
        latitudeValueView = valueText("—", 14f, GREEN)
        latRow.addView(latitudeValueView)
        coordinateColumn.addView(latRow)
        val lonRow = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER_VERTICAL }
        lonRow.addView(valueText("Lon:", 14f, BLUE), LinearLayout.LayoutParams(dp(34), dp(22)))
        longitudeValueView = valueText("—", 14f, GREEN)
        lonRow.addView(longitudeValueView)
        coordinateColumn.addView(lonRow)
        gpsRow.addView(coordinateColumn)
        gpsColumn.addView(gpsRow)
        gpsView = valueText("", 8f, STROKE)
        gpsColumn.addView(gpsView)
        location.addView(gpsColumn, LinearLayout.LayoutParams(0, dp(69), 1.25f))
        addDivider(location, 1, 55)
        val pressureColumn = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; gravity = Gravity.CENTER }
        pressureColumn.addView(sectionTitle("PRESIÓN").apply {
            translationY = -dp(5).toFloat()
        })
        val pressureRow = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER }
        pressureGaugeView = PressureGaugeView(this, 1015f)
        pressureRow.addView(pressureGaugeView, LinearLayout.LayoutParams(dp(48), dp(43)))
        val pressureTextColumn = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; gravity = Gravity.CENTER }
        pressureValueView = valueText("1015 hPa", 20f, WHITE)
        pressureTextColumn.addView(pressureValueView)
        pressureTextColumn.addView(valueText("BMP280 · ESP32", 8f, STROKE))
        pressureRow.addView(pressureTextColumn)
        pressureColumn.addView(pressureRow)
        location.addView(pressureColumn, LinearLayout.LayoutParams(0, dp(59), 1f))
        root.addView(location, marginParams(top = 7))


        // Agrupa toda la interfaz funcional en un contenedor explícito.
        dashboardFunctionalContainer = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
        }

        // v1.7.2: todo lo que va después de la cabecera (índice 0) pasa a la página del Módulo Navegación.
        // En v1.7.1 empezaba en el índice 2 y el bloque de clima, brújula e inclinómetro se quedaba fijo.
        while (root.childCount > 1) {
            val child = root.getChildAt(1)
            val params = child.layoutParams
            root.removeViewAt(1)
            dashboardFunctionalContainer.addView(child, params)
        }

        // v1.7.1: una página por módulo, deslizables a izquierda y derecha, bajo la cabecera fija.
        // Cada página tiene su propio scroll vertical; el indicador de páginas va superpuesto abajo.
        buildControlDashboardCard()
        keepHorizontalDrag(brightnessSeek)
        keepHorizontalDrag(ambientSeekControl)
        val pagesArea = FrameLayout(this)
        pagesArea.addView(offlineHolder, FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT
        ))
        buildModulePager(pagesArea)
        root.addView(pagesArea, LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f))
        root.setPadding(dp(6), dp(25), dp(6), 0)
        dashboardRoot = root
        appRoot = FrameLayout(this)
        appRoot.setBackgroundColor(BLACK)
        appRoot.addView(root, FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT
        ))
        buildPageIndicator()
        applyNavigationModuleDisplay()
        buildMenuOverlay()
        refreshModuleTabs()
        if (pageModules.isNotEmpty()) modulePager.setCurrentItem(0, false)
        setContentView(appRoot)
        gpsCard.visibility = if (showGpsEnabled) View.VISIBLE else View.GONE
        applySystemBars()
        if (menuExpanded) showSettingsOverlay(selectedSettingsPage)
    }

    // ---------------------------------------------------------------------
    // LTR CONNECT: preferencias locales, dispositivos guardados y menú overlay
    // ---------------------------------------------------------------------

    private val errorPrefs: SharedPreferences by lazy { getSharedPreferences("ltr_connect_errors", MODE_PRIVATE) }

    private fun loadAppPreferences() {
        devViewEnabled = settingsPrefs.getBoolean("dev_view", true)
        darkTheme = settingsPrefs.getBoolean("dark_theme", true)
        autoConnectOnOpen = settingsPrefs.getBoolean("auto_connect_on_open", true)
        autoReconnectEnabled = settingsPrefs.getBoolean("auto_reconnect", true)
        scanTimeoutSeconds = settingsPrefs.getInt("scan_timeout_seconds", DEFAULT_SCAN_SECONDS)
            .takeIf { it in listOf(15, 30, 60, 90, 120, 180) } ?: DEFAULT_SCAN_SECONDS
        showGpsEnabled = settingsPrefs.getBoolean("show_gps", true)
        advancedSettings = settingsPrefs.getBoolean("advanced_settings", false)
        vibrationEnabled = settingsPrefs.getBoolean("vibration", false)
        keepScreenOnEnabled = settingsPrefs.getBoolean("keep_screen_on", true)
        menuTextSize = settingsPrefs.getString("menu_text_size", "Normal")
            ?.takeIf { it in listOf("Pequeño", "Normal", "Grande") } ?: "Normal"
        temperatureUnit = settingsPrefs.getString("temperature_unit", "°C") ?: "°C"
        pressureUnit = settingsPrefs.getString("pressure_unit", "hPa") ?: "hPa"
        altitudeUnit = settingsPrefs.getString("altitude_unit", "m") ?: "m"
        headerText = settingsPrefs.getString("header_text", DEFAULT_HEADER_TEXT)
            ?.take(18)?.ifBlank { DEFAULT_HEADER_TEXT } ?: DEFAULT_HEADER_TEXT
        // Se conserva el ID estable "montero" de versiones anteriores.
        // Los IDs nuevos se validan contra el catálogo actual.
        val savedHeaderStyle = settingsPrefs.getString("header_style", DEFAULT_HEADER_STYLE)
        headerStyle = if (savedHeaderStyle == DEFAULT_HEADER_STYLE ||
            headerIllustrations.any { it.id == savedHeaderStyle }) {
            savedHeaderStyle ?: DEFAULT_HEADER_STYLE
        } else DEFAULT_HEADER_STYLE
        if (blePrefs.contains("vehicles")) applyVehicleHeader() // v1.8.0: cada vehículo tiene su cabecera
    }

    private fun menuTextScale(): Float {
        return when (menuTextSize) {
            "Pequeño" -> 1.15f
            "Grande" -> 1.50f
            else -> 1.35f
        }
    }

    private fun menuText(value: Float): Float = value * menuTextScale()

    private fun applyKeepScreenOn() {
        if (keepScreenOnEnabled) window.addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        else window.clearFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
    }

    private fun applySystemBars() {
        window.statusBarColor = BLACK
        window.navigationBarColor = BLACK
        @Suppress("DEPRECATION")
        window.decorView.systemUiVisibility = if (darkTheme) 0 else View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR or View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR
    }

    private fun savedDeviceAddresses(): List<String> =
        blePrefs.getStringSet("device_addresses", mutableSetOf<String>())?.toList()?.sorted() ?: emptyList()

    private fun saveKnownDevice(address: String, name: String, setPrimary: Boolean) {
        val addresses = savedDeviceAddresses().toMutableSet()
        addresses.add(address)
        val editor = blePrefs.edit()
            .putStringSet("device_addresses", addresses)
            .putString("device_name_$address", name.ifBlank { "Módulo LTR" })
        if (setPrimary) {
            editor.putString("primary_address", address)
                .putString("device_address", address)
        }
        editor.apply()
        refreshDeviceLists()
    }

    private fun removeSavedDevice(address: String) {
        links[address]?.let { disconnectLink(it) }
        links.remove(address)
        val addresses = savedDeviceAddresses().toMutableSet()
        addresses.remove(address)
        val editor = blePrefs.edit().putStringSet("device_addresses", addresses)
            .remove("device_name_$address")
            .remove("device_module_$address")
            .remove("device_vehicle_$address")
        if (blePrefs.getString("primary_address", null) == address) editor.remove("primary_address")
        editor.apply()
        refreshDeviceLists()
        updateConnectionStatus()
    }

    private fun connectSavedDevice(address: String) {
        if (bluetoothAdapter?.isEnabled != true) { shortToast("Bluetooth apagado: actívalo para conectar"); return }
        links[address]?.manualDisconnect = false
        connectAddress(address)
    }

    private fun setStatus(text: CharSequence, connected: Boolean = anyLinkReady()) {
        val color = if (connected) GREEN else Color.RED
        val spannable = SpannableString(text)
        if (spannable.startsWith("●")) {
            spannable.setSpan(
                ForegroundColorSpan(color),
                0,
                1,
                Spanned.SPAN_EXCLUSIVE_EXCLUSIVE
            )
        }
        statusView.text = spannable
    }

    private fun logError(category: String, message: String, code: String) {
        try {
            val old = JSONArray(errorPrefs.getString("entries", "[]") ?: "[]")
            val updated = JSONArray()
            val entry = JSONObject()
                .put("time", System.currentTimeMillis())
                .put("category", category)
                .put("message", message)
                .put("code", code)
            val start = (old.length() - 99).coerceAtLeast(0)
            for (i in start until old.length()) updated.put(old.getJSONObject(i))
            updated.put(entry)
            errorPrefs.edit().putString("entries", updated.toString()).apply()
        } catch (_: Exception) {
            // El registro no debe afectar a la comunicación BLE.
        }
    }

    private fun errorEntries(): JSONArray = try {
        JSONArray(errorPrefs.getString("entries", "[]") ?: "[]")
    } catch (_: Exception) { JSONArray() }

    private fun updateHeaderDisplay() {
        if (!::headerBrandBlock.isInitialized || !::headerTitleView.isInitialized) return
        headerBrandBlock.removeAllViews()
        val illustration = headerIllustrations.firstOrNull { it.id == headerStyle }
        if (illustration != null) {
            val logo = ImageView(this).apply {
                setImageResource(illustration.drawableRes)
                scaleType = ImageView.ScaleType.FIT_CENTER
                translationY = dp(10).toFloat()  // Baja la imagen de cabecera 10 pixeles
                contentDescription = illustration.description
            }
            headerBrandBlock.addView(logo, LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, dp(55)
            ))
            headerTitleView.text = headerText
            headerTitleView.textSize = 30f
            headerBrandBlock.addView(headerTitleView, LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, dp(65)
            ))
        } else {
            // Sin ilustración: texto un 20 % mayor que el tamaño base de 23 sp.
            headerTitleView.textSize = 27.6f
            headerTitleView.text = headerText
            headerBrandBlock.addView(headerTitleView)
            // La firma LTR WORKS se muestra debajo del indicador de conexión.
        }
    }

    private fun buildMenuOverlay() {
        menuScrim = View(this).apply {
            setBackgroundColor(0x99000000.toInt())
            visibility = View.GONE
            setOnClickListener { toggleMainMenu() }
        }
        appRoot.addView(menuScrim, FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT
        ))

        menuPanel = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(8), dp(12), dp(7), dp(10))
            setBackgroundColor(DARK)
            elevation = dp(18).toFloat()
        }
        menuPanel.addView(TextView(this).apply {
            text = "LTR CONNECT"
            textSize = 13f
            typeface = Typeface.DEFAULT_BOLD
            setTextColor(BLUE)
            setPadding(dp(4), dp(2), dp(4), dp(12))
        })
        categoryButtons.clear()
        // v1.7.0: con todas las pestañas de módulos (versión DEV) no caben: la lista se desplaza.
        val categoryList = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }

        // v1.7.1: primero las pestañas fijas; debajo, las de los módulos detectados (reordenables).
        val categories = listOf(
            Triple("Conexión", R.drawable.ic_menu_bluetooth, "Bluetooth"),
            Triple("Apariencia", R.drawable.ic_menu_palette, "Paleta"),
            Triple("Preferencias", R.drawable.ic_menu_tune, "Ajustes"),
            Triple("Cabecera", R.drawable.ic_menu_image, "Imagen"),
            Triple("Información", R.drawable.ic_menu_info, "Información")
        )
        categories.forEach { (category, iconRes, contentDescription) ->
            val item = LinearLayout(this).apply {
                orientation = LinearLayout.VERTICAL
                gravity = Gravity.START or Gravity.CENTER_VERTICAL
                setPadding(dp(8), dp(6), dp(4), dp(6))
                background = rounded(DARK, STROKE, 1)
                isClickable = true
                isFocusable = true
                this.contentDescription = category
                setOnClickListener {
                    controlFeedback(this)
                    showSettingsOverlay(category)
                }
            }
            val icon = ImageView(this).apply {
                setImageResource(iconRes)
                imageTintList = android.content.res.ColorStateList.valueOf(WHITE)
                this.contentDescription = contentDescription
            }
            item.addView(icon, LinearLayout.LayoutParams(dp(21), dp(21)))
            val label = TextView(this).apply {
                text = LtrModulo.values().firstOrNull { it.pestana == category }?.etiquetaMenu ?: category
                textSize = menuText(11f)
                setTextColor(WHITE)
                maxLines = 2
                setPadding(0, dp(3), 0, 0)
            }
            item.addView(label)

            categoryButtons[category] = item
            categoryLabels[category] = label
            categoryList.addView(item, LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT
            ).apply { bottomMargin = dp(5) })
            item.minimumHeight = dp(66)
        }
        moduleTabContainer = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            // Acepta el arrastre también en los huecos entre pestañas.
            setOnDragListener { _, event ->
                if (event.action == android.view.DragEvent.ACTION_DRAG_ENDED && draggedModuleTab != null) finishModuleTabDrag()
                true
            }
        }
        categoryList.addView(moduleTabContainer, LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT
        ))
        val categoryScroll = ScrollView(this).apply { isVerticalScrollBarEnabled = false }
        categoryScroll.addView(categoryList)
        menuPanel.addView(categoryScroll, LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f
        ))
        val version = TextView(this).apply {
            text = "LTR Works\n${BuildConfig.VERSION_NAME}"
            textSize = 9f
            setTextColor(GRIS)
            setPadding(dp(4), dp(8), dp(4), 0)
        }
        menuPanel.addView(version)
        appRoot.addView(menuPanel, FrameLayout.LayoutParams(
            dp(136), FrameLayout.LayoutParams.MATCH_PARENT, Gravity.START
        ))

        configOptions = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(9), dp(8), dp(8), dp(8))
            setBackgroundColor(DARK)
            elevation = dp(18).toFloat()
        }
        val top = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }
        val heading = TextView(this).apply {
            text = "Ajustes"
            textSize = 16f
            typeface = Typeface.DEFAULT_BOLD
            setTextColor(WHITE)
        }
        top.addView(heading, LinearLayout.LayoutParams(0, dp(38), 1f))
        top.addView(Button(this).apply {
            text = "×"
            textSize = 21f
            isAllCaps = false
            minWidth = dp(34)
            setPadding(0, 0, 0, 0)
            setTextColor(WHITE)
            background = rounded(BLACK, STROKE, 1)
            setOnClickListener { toggleMainMenu() }
        }, LinearLayout.LayoutParams(dp(36), dp(36)))
        configOptions.addView(top)

        val pageScroll = ScrollView(this).apply { isFillViewport  = true }
        settingsContent = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(0, dp(5), 0, dp(12))
        }
        pageScroll.addView(settingsContent)
        configOptions.addView(pageScroll, LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f
        ))
        val rightParams = FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT
        ).apply { leftMargin = dp(136) }
        appRoot.addView(configOptions, rightParams)
        setSettingsOverlayVisibility(menuExpanded)
    }

    private fun setSettingsOverlayVisibility(visible: Boolean) {
        val v = if (visible) View.VISIBLE else View.GONE
        if (::menuScrim.isInitialized) menuScrim.visibility = v
        if (::menuPanel.isInitialized) menuPanel.visibility = v
        if (::configOptions.isInitialized) configOptions.visibility = v
        updateBackHandling()
    }

    private fun showSettingsOverlay(page: String) {
        selectedSettingsPage = page
        if (!::settingsContent.isInitialized) return
        menuExpanded = true
        setSettingsOverlayVisibility(true)
        updateSelectedCategory()
        buildSettingsPage(page)
    }

    private fun updateSelectedCategory() {
        categoryButtons.forEach { (category, button) ->
            val selected = category == selectedSettingsPage

            button.background = rounded(
                if (selected) BLUE else DARK,
                if (selected) BLUE else STROKE,
                if (selected) 2 else 1
            )

            categoryLabels[category]?.setTextColor(if (selected) Color.WHITE else WHITE)
        }
    }

    private fun addSettingText(parent: LinearLayout, text: String, size: Float = 11f, color: Int = WHITE, bold: Boolean = false) {
        parent.addView(TextView(this).apply {
            this.text = text
            textSize = menuText(size)
            setTextColor(color)
            if (bold) typeface = Typeface.DEFAULT_BOLD
            setPadding(dp(2), dp(5), dp(2), dp(5))
        }, marginParams(2))
    }

    private fun addSettingButton(parent: LinearLayout, text: String, onClick: () -> Unit): Button {
        val button = Button(this).apply {
            this.text = text
            textSize = menuText(11f)
            isAllCaps = false
            setTextColor(WHITE)
            background = pressableBackground()
            addPressEffect(this)
            setOnClickListener { controlFeedback(this); onClick() }
        }
        parent.addView(button, marginParams(4))
        return button
    }

    // v1.7.3: fondo con respuesta al tocar: onda azul y borde azul mientras se pulsa.
    private fun pressableBackground(fill: Int = BLACK, stroke: Int = STROKE, strokeDp: Int = 1): Drawable {
        val states = StateListDrawable().apply {
            addState(intArrayOf(android.R.attr.state_pressed), rounded(fill, BLUE, 2))
            addState(intArrayOf(-android.R.attr.state_enabled), rounded(fill, BLUE, 1))
            addState(intArrayOf(), rounded(fill, stroke, strokeDp))
        }
        val ripple = (BLUE and 0x00FFFFFF) or 0x55000000
        return RippleDrawable(android.content.res.ColorStateList.valueOf(ripple), states, rounded(Color.WHITE, Color.WHITE, 0))
    }

    // v1.7.3: el botón se hunde un poco al tocarlo y vuelve al soltarlo. No consume el toque.
    @android.annotation.SuppressLint("ClickableViewAccessibility")
    private fun addPressEffect(view: View) {
        view.setOnTouchListener { v, event ->
            when (event.actionMasked) {
                MotionEvent.ACTION_DOWN -> v.animate().scaleX(0.96f).scaleY(0.96f).setDuration(70).start()
                MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> v.animate().scaleX(1f).scaleY(1f).setDuration(140).start()
            }
            false
        }
    }

    // v1.7.3: mientras dura una búsqueda o conexión el botón queda desactivado y parpadea suave.
    private fun setButtonBusy(button: Button, busy: Boolean) {
        button.isEnabled = !busy
        val running = button.tag as? ObjectAnimator
        if (busy && running == null) {
            button.tag = ObjectAnimator.ofFloat(button, View.ALPHA, 1f, 0.45f).apply {
                duration = 600
                repeatMode = ValueAnimator.REVERSE
                repeatCount = ValueAnimator.INFINITE
                start()
            }
        } else if (!busy && running != null) {
            running.cancel()
            button.tag = null
            button.alpha = 1f
        }
    }

    // Parpadeo suave de un texto; se detiene solo cuando la vista sale de la pantalla.
    private fun pulse(view: View) {
        val animator = ObjectAnimator.ofFloat(view, View.ALPHA, 1f, 0.4f).apply {
            duration = 600
            repeatMode = ValueAnimator.REVERSE
            repeatCount = ValueAnimator.INFINITE
        }
        view.addOnAttachStateChangeListener(object : View.OnAttachStateChangeListener {
            override fun onViewAttachedToWindow(v: View) { if (!animator.isStarted) animator.start() }
            override fun onViewDetachedFromWindow(v: View) { animator.cancel() }
        })
        if (view.isAttachedToWindow) animator.start()
    }

    private fun shortToast(text: String) = Toast.makeText(this, text, Toast.LENGTH_SHORT).show()

    private fun clearConnectionButtons() {
        listOfNotNull(scanButton, connectAllButton).forEach { setButtonBusy(it, false) }
        scanButton = null
        connectAllButton = null
        reconnectHandler.removeCallbacks(scanTickRunnable)
    }

    private val scanTickRunnable: Runnable = object : Runnable {
        override fun run() {
            updateConnectionButtons()
            if (scanning && scanButton != null) reconnectHandler.postDelayed(this, 1000L)
        }
    }

    private fun updateConnectionButtons() {
        scanButton?.let { button ->
            if (scanning) {
                val left = ((scanEndsAt - SystemClock.elapsedRealtime()) / 1000L).coerceAtLeast(0L)
                button.text = "Buscando módulos LTR… $left s"
                setButtonBusy(button, true)
                reconnectHandler.removeCallbacks(scanTickRunnable)
                reconnectHandler.postDelayed(scanTickRunnable, 1000L)
            } else {
                button.text = "Buscar módulos LTR"
                setButtonBusy(button, false)
                reconnectHandler.removeCallbacks(scanTickRunnable)
            }
        }
        connectAllButton?.let { button ->
            val saved = savedDeviceAddresses()
            val connecting = saved.any { address -> links[address]?.let { it.gatt != null && !it.ready && !it.waitingAuto } == true }
            if (connectAllQueued > 0 || connecting) {
                val ready = saved.count { links[it]?.ready == true }
                button.text = "Conectando… ($ready de ${saved.size})"
                setButtonBusy(button, true)
            } else {
                button.text = "Conectar todos los guardados"
                setButtonBusy(button, false)
            }
        }
    }

    private fun addSettingSwitch(parent: LinearLayout, label: String, checked: Boolean, onChange: (Boolean) -> Unit): Switch {
        val toggle = Switch(this).apply {
            text = label
            textSize = menuText(11f)
            setTextColor(WHITE)
            isChecked = checked
            setPadding(dp(2), dp(7), dp(2), dp(7))
            setOnCheckedChangeListener { _, value -> controlFeedback(this); onChange(value) }
        }
        parent.addView(toggle, marginParams(2))
        return toggle
    }

    private fun addSettingSpinner(parent: LinearLayout, label: String, values: List<String>, selected: String, onChange: (String) -> Unit) {
        addSettingText(parent, label, 10f, GRIS, true)
        val spinner = Spinner(this)
        spinner.adapter = object : ArrayAdapter<String>(this, android.R.layout.simple_spinner_item, values) {
            init { setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item) }
            override fun getView(position: Int, convertView: View?, parent: ViewGroup): View {
                return (convertView as? TextView ?: TextView(this@MainActivity)).apply {
                    text = getItem(position) ?: ""
                    textSize = menuText(12f)
                    setTextColor(WHITE)
                    setPadding(dp(7), dp(7), dp(7), dp(7))
                    setBackgroundColor(DARK)
                }
            }
            override fun getDropDownView(position: Int, convertView: View?, parent: ViewGroup): View {
                return (convertView as? TextView ?: TextView(this@MainActivity)).apply {
                    text = getItem(position) ?: ""
                    textSize = menuText(12f)
                    setTextColor(WHITE)
                    setPadding(dp(9), dp(9), dp(9), dp(9))
                    setBackgroundColor(DARK)
                }
            }
        }
        var initialSelectionHandled = false
        var lastSelectedValue = selected

        spinner.setSelection(values.indexOf(selected).coerceAtLeast(0))
        spinner.onItemSelectedListener = object : android.widget.AdapterView.OnItemSelectedListener {
            override fun onNothingSelected(parentView: android.widget.AdapterView<*>?) = Unit

            override fun onItemSelected(parentView: android.widget.AdapterView<*>?, view: View?, position: Int, id: Long) {
                val value = values.getOrNull(position) ?: return

                if (!initialSelectionHandled) {
                    initialSelectionHandled = true
                    lastSelectedValue = value
                    return
                }

                if (value != lastSelectedValue) {
                    lastSelectedValue = value
                    onChange(value)
                }
            }
        }
        parent.addView(spinner, marginParams(1))
    }

    private fun controlFeedback(view: View) {
        if (vibrationEnabled) view.performHapticFeedback(android.view.HapticFeedbackConstants.VIRTUAL_KEY)
    }

    private fun buildSettingsPage(page: String) {
        clearConnectionButtons()
        settingsContent.removeAllViews()
        addSettingText(settingsContent, page, 17f, BLUE, true)
        when (page) {
            "Conexión" -> buildConnectionSettings()
            "Apariencia" -> buildAppearanceSettings()
            "Módulo Navegación" -> buildNavigationModuleSettings()
            "Sensores y calibración" -> buildSensorSettings()
            "Iluminación" -> buildLightingSettings()
            "Energía y reposo" -> buildSleepSettings()
            "Sensor de luz" -> buildLdrSettings()
            "Módulo Control" -> buildControlModuleSettings()
            "Módulo Confort" -> buildFutureModuleSettings(LtrModulo.CONF)
            "Control Crucero" -> buildFutureModuleSettings(LtrModulo.CRUC)
            "Módulo Seguridad" -> buildFutureModuleSettings(LtrModulo.SEC)
            "Preferencias" -> buildGeneralSettings()
            "Cabecera" -> buildHeaderSettings()
            "Información" -> buildInformationSettings()
        }
    }

    private fun buildConnectionSettings() {
        addSettingText(settingsContent, "Bluetooth Low Energy · Solo módulos LTR", 10f, GRIS)
        addSettingText(settingsContent, statusView.text.toString(), 10f, if (anyLinkReady()) GREEN else GRIS, true)
        addSettingSwitch(settingsContent, "Conectar al abrir", autoConnectOnOpen) {
            autoConnectOnOpen = it
            settingsPrefs.edit().putBoolean("auto_connect_on_open", it).apply()
        }
        addSettingSwitch(settingsContent, "Reconectar si se pierde el enlace", autoReconnectEnabled) { enabled ->
            autoReconnectEnabled = enabled
            settingsPrefs.edit().putBoolean("auto_reconnect", enabled).apply()
            if (!enabled) links.values.filter { it.waitingAuto }.forEach { closeLinkGatt(it) }
            else ensureReconnects()
            updateConnectionStatus()
        }
        addSettingSpinner(settingsContent, "Tiempo máximo de búsqueda / conexión", listOf("15 s", "30 s", "60 s", "90 s", "120 s", "180 s"), "$scanTimeoutSeconds s") { value ->
            val seconds = value.removeSuffix(" s").toIntOrNull() ?: DEFAULT_SCAN_SECONDS
            scanTimeoutSeconds = seconds
            settingsPrefs.edit().putInt("scan_timeout_seconds", seconds).apply()
        }
        scanButton = addSettingButton(settingsContent, "Buscar módulos LTR") { checkPermissionsAndScan("MANUAL", null) }
        if (savedDeviceAddresses().isNotEmpty()) {
            connectAllButton = addSettingButton(settingsContent, "Conectar todos los guardados") { connectAllSaved() }
        }
        if (links.values.any { it.gatt != null }) addSettingButton(settingsContent, "Desconectar todos") {
            disconnect()
            shortToast("Módulos desconectados")
            showSettingsOverlay("Conexión")
        }
        addSettingText(settingsContent, "Mis vehículos y sus módulos", 10f, GRIS, true)
        deviceList = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        settingsContent.addView(deviceList, marginParams())
        refreshDeviceLists()
        addSettingText(settingsContent, "Cada módulo pertenece a un vehículo. Un módulo nuevo se añade una vez con «Buscar módulos LTR» → «Guardar y conectar» y se elige su vehículo; después se conecta solo. El primer módulo que aparece indica con qué vehículo estás: solo se usan los módulos de ese vehículo. Si hay dos vehículos cerca gana el último usado, y arriba aparece un aviso para cambiar. Si un módulo se apaga (por ejemplo, al quitar el contacto), su pestaña y su página desaparecen y vuelven cuando se reconecta.", 9f, GRIS)
    }

    private fun refreshDeviceLists() {
        if (!::deviceList.isInitialized) return
        deviceList.removeAllViews()
        val saved = savedDeviceAddresses()
        val vehicles = loadVehicles()
        vehicles.forEach { vehicle ->
            val active = vehicle.id == activeVehicleId
            val vehicleCard = LinearLayout(this).apply {
                orientation = LinearLayout.VERTICAL
                setPadding(dp(7), dp(6), dp(7), dp(7))
                background = rounded(DARK, if (active) BLUE else STROKE, if (active) 2 else 1)
            }
            addSettingText(vehicleCard, (if (active) "✓ " else "") + vehicle.nombre + (if (active && vehicles.size > 1) " · activo" else ""), 13f, if (active) BLUE else WHITE, true)
            if (!active) addSettingButton(vehicleCard, "Usar este vehículo") {
                setActiveVehicle(vehicle.id, auto = false)
                showSettingsOverlay("Conexión")
            }
            addSettingButton(vehicleCard, "Renombrar") {
                askVehicleName("Renombrar vehículo", vehicle.nombre) { newName -> renameVehicle(vehicle.id, newName) }
            }
            if (vehicles.size > 1) addSettingButton(vehicleCard, "Eliminar vehículo") { confirmDeleteVehicle(vehicle) }
            val addresses = saved.filter { vehicleIdOf(it) == vehicle.id }
            if (addresses.isEmpty()) addSettingText(vehicleCard, "Sin módulos todavía.", 9f, GRIS)
            addresses.forEach { address -> addSavedModuleCard(vehicleCard, address, vehicle, vehicles.size > 1) }
            deviceList.addView(vehicleCard, marginParams(6))
        }
        addSettingButton(deviceList, "+ Añadir vehículo") {
            askVehicleName("Nuevo vehículo", "") { newName ->
                createVehicle(newName)
                showSettingsOverlay("Conexión")
            }
        }
        val newItems = discoveredDevices.filterKeys { it !in saved }
        if (newItems.isNotEmpty()) {
            addSettingText(deviceList, "Módulos encontrados", 10f, BLUE, true)
            newItems.forEach { (address, item) ->
                val (device, name) = item
                val card = LinearLayout(this).apply {
                    orientation = LinearLayout.VERTICAL
                    setPadding(dp(7), dp(5), dp(7), dp(5))
                    background = rounded(BLACK, STROKE, 1)
                }
                addSettingText(card, name, 11f, WHITE, true)
                addSettingText(card, address, 8f, GRIS)
                addSettingButton(card, "Guardar y conectar") { connectToDevice(device) }
                deviceList.addView(card, marginParams(5))
            }
        } else if (scanning) {
            addSettingText(deviceList, "Escaneando anuncios del servicio LTR…", 9f, GRIS)
            pulse(deviceList.getChildAt(deviceList.childCount - 1))
        }
        updateConnectionButtons()
    }

    // v1.8.0: tarjeta de un módulo guardado, dentro de la tarjeta de su vehículo.
    private fun addSavedModuleCard(parent: LinearLayout, address: String, vehicle: Vehiculo, canMove: Boolean) {
        val name = blePrefs.getString("device_name_$address", "Módulo LTR") ?: "Módulo LTR"
        val link = links[address]
        val type = (link?.module ?: blePrefs.getString("device_module_$address", null)
            ?.let { n -> LtrModulo.values().firstOrNull { it.name == n } })?.nombreCorto
        val (stateText, stateColor) = linkStateText(link)
        val card = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(7), dp(5), dp(7), dp(5))
            background = rounded(BLACK, if (link?.ready == true) GREEN else STROKE, 1)
        }
        // v1.8.0: «Control · Hilux» y debajo el código del módulo (4 últimos dígitos de la MAC, igual que su nombre BLE).
        addSettingText(card, if (type != null) "$type · ${vehicle.nombre}" else name, 11f, WHITE, true)
        addSettingText(card, "${moduleCode(address)} · $address", 8f, GRIS)
        addSettingText(card, "● $stateText", 9f, stateColor, true)
        // v1.7.3: mientras conecta, el estado parpadea para que se vea que está trabajando.
        if (link != null && link.gatt != null && !link.ready && !link.waitingAuto) pulse(card.getChildAt(card.childCount - 1))
        if (link?.gatt != null) {
            addSettingButton(card, "Desconectar") {
                disconnectLink(link)
                shortToast("${type ?: name} desconectado")
                showSettingsOverlay("Conexión")
            }
        } else {
            addSettingButton(card, "Conectar") { connectSavedDevice(address) }
        }
        if (canMove) addSettingButton(card, "Mover a otro vehículo") { moveModuleToOtherVehicle(address) }
        addSettingButton(card, "Eliminar") {
            removeSavedDevice(address)
            shortToast("${type ?: name} eliminado de la lista")
            showSettingsOverlay("Conexión")
        }
        parent.addView(card, marginParams(5))
    }

    private fun buildAppearanceSettings() {
        addSettingText(settingsContent, "La selección se guarda y no sigue el tema del teléfono.", 10f, GRIS)

        addSettingSwitch(settingsContent, "Tema oscuro", darkTheme) { enabled ->
            if (enabled != darkTheme) {
                darkTheme = enabled
                settingsPrefs.edit().putBoolean("dark_theme", enabled).apply()
                buildInterface()
                updateModeButtons()
                updateBankButtons()
                updateBrightnessControl()
            }
        }

        addSettingSpinner(
            settingsContent,
            "Tamaño de letra",
            listOf("Pequeño", "Normal", "Grande"),
            menuTextSize
        ) { selected ->
            if (selected != menuTextSize) {
                menuTextSize = selected
                settingsPrefs.edit().putString("menu_text_size", selected).apply()

                categoryLabels.values.forEach {
                    it.textSize = menuText(11f)
                }

                settingsContent.post {
                    if (menuExpanded && selectedSettingsPage == "Apariencia") {
                        showSettingsOverlay("Apariencia")
                    }
                }
            }
        }
    }

    private fun buildNavigationModuleSettings() {
        if (!navigationModuleVisible()) {
            addSettingText(settingsContent, "Ningún módulo conectado, por favor, entre a ajustes y compruebe la conexión", 12f, GRIS)
            return
        }
        if (!navigationModuleDetected) {
            addSettingText(settingsContent, "MODO DESARROLLO · sin conexión. Las pantallas se muestran, pero los cambios no se envían al módulo.", 10f, DEV_ORANGE, true)
        }
        addSettingText(settingsContent, "MÓDULO NAVEGACIÓN", 11f, BLUE, true)
        addSettingButton(settingsContent, "Sensores y calibración") {
            showSettingsOverlay("Sensores y calibración")
        }
        addSettingButton(settingsContent, "Iluminación") {
            showSettingsOverlay("Iluminación")
        }
        addSettingButton(settingsContent, "Energía y reposo") {
            showSettingsOverlay("Energía y reposo")
        }
        addSettingButton(settingsContent, "Sensor de luz") {
            showSettingsOverlay("Sensor de luz")
        }
    }

    // Casilla común a las páginas de configuración: alterna entre modo sencillo y avanzado.
    private fun addAdvancedToggle(parent: LinearLayout) {
        val box = android.widget.CheckBox(this).apply {
            text = "Configuración avanzada"
            textSize = menuText(11f)
            setTextColor(WHITE)
            isChecked = advancedSettings
            buttonTintList = android.content.res.ColorStateList.valueOf(BLUE)
            setPadding(dp(2), dp(4), dp(2), dp(4))
            setOnCheckedChangeListener { _, checked ->
                controlFeedback(this)
                advancedSettings = checked
                settingsPrefs.edit().putBoolean("advanced_settings", checked).apply()
                buildSettingsPage(selectedSettingsPage)
            }
        }
        parent.addView(box, marginParams(2))
    }

    // Fila de botones con valores predeterminados (modo sencillo).
    private fun presetRow(values: IntArray, label: (Int) -> String, onPick: (Int) -> Unit): Pair<LinearLayout, List<Button>> {
        val row = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER_VERTICAL }
        val buttons = values.map { v ->
            Button(this).apply {
                text = label(v); textSize = menuText(10f); isAllCaps = false
                minWidth = dp(0); minimumHeight = dp(0); setPadding(dp(2), dp(4), dp(2), dp(4))
                setTextColor(WHITE)
                setOnClickListener { controlFeedback(this); onPick(v) }
            }
        }
        buttons.forEach { b ->
            row.addView(b, LinearLayout.LayoutParams(0, dp(38), 1f).apply { leftMargin = dp(2); rightMargin = dp(2) })
        }
        return row to buttons
    }

    private fun highlightPresets(buttons: List<Button>, values: IntArray, current: Int, known: Boolean) {
        buttons.forEachIndexed { i, b ->
            val selected = known && i < values.size && values[i] == current
            b.background = rounded(if (selected) BLUE else BLACK, if (selected) BLUE else STROKE, if (selected) 2 else 1)
        }
    }

    private fun lightingCard(name: String, onInfo: () -> Unit): LinearLayout {
        val card = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(10), dp(8), dp(10), dp(8))
            background = rounded(DARK, STROKE, 2)
        }
        val header = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER_VERTICAL }
        header.addView(TextView(this).apply {
            text = name; textSize = menuText(11f); setTextColor(WHITE); typeface = Typeface.DEFAULT_BOLD
            setPadding(dp(2), dp(5), dp(2), dp(5))
        }, LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f))
        val info = Button(this).apply {
            text = "ⓘ"; textSize = 20f; isAllCaps = false; minWidth = dp(32); minimumHeight = dp(32)
            setPadding(0,0,0,0); setTextColor(BLUE); background = rounded(BLACK, BLUE, 50)
            setOnClickListener { onInfo() }
        }
        header.addView(info, LinearLayout.LayoutParams(dp(40), dp(40)))
        card.addView(header)
        return card
    }

    private fun buildLightingSettings() {
        addSettingText(settingsContent, "AJUSTES DE ILUMINACIÓN", 10f, GRIS, true)
        addAdvancedToggle(settingsContent)
        addSettingText(settingsContent,
            if (advancedSettings) "Los cambios se envían al ESP32 y quedan guardados. Los botones +/- ajustan 100 ms."
            else "Elija uno de los valores. Para un tiempo exacto, active «Configuración avanzada».", 9f, GRIS)
        val names = listOf(
            "Cortesía tras desbloqueo", "Cortesía tras bloqueo", "Máximo con puerta abierta",
            "Retardo tras cierre de puerta", "Temporizador manual", "Cortesía tras retirar contacto",
            "Fade-in", "Fade-out"
        )
        lightingTimeViews.clear(); lightingTimeSeekViews.clear(); lightingPresetButtons.clear()
        names.forEachIndexed { index, name ->
            val card = lightingCard(name) { showLightingInfo(index, name) }
            val value = valueText(if (lightingConfigKnown) formatLightingTime(lightingTimeValues[index]) else "— ms", 12f, BLUE).apply { typeface = Typeface.DEFAULT_BOLD }
            card.addView(value)
            lightingTimeViews.add(value)
            if (advancedSettings) {
                val row = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER_VERTICAL }
                val minus = circularLightingButton("−") { changeLightingValue(index, -100) }
                row.addView(minus, LinearLayout.LayoutParams(dp(32), dp(32)))
                val seek = SeekBar(this).apply {
                    max = 1000
                    progress = lightingValueToProgress(index, lightingTimeValues[index])
                    progressTintList = android.content.res.ColorStateList.valueOf(BLUE)
                    thumbTintList = android.content.res.ColorStateList.valueOf(BLUE)
                    setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
                        override fun onProgressChanged(sb: SeekBar, progress: Int, fromUser: Boolean) {
                            if (fromUser) setLightingValue(index, lightingProgressToValue(index, progress), false)
                        }
                        override fun onStartTrackingTouch(sb: SeekBar) {}
                        override fun onStopTrackingTouch(sb: SeekBar) { sendCommand("${lightingCommands[index]},${lightingTimeValues[index]}") }
                    })
                }
                lightingTimeSeekViews.add(seek)
                row.addView(seek, LinearLayout.LayoutParams(0, dp(42), 1f).apply { leftMargin = dp(1); rightMargin = dp(1) })
                row.addView(circularLightingButton("+") { changeLightingValue(index, 100) }, LinearLayout.LayoutParams(dp(32), dp(32)))
                card.addView(row)
            } else {
                val (row, buttons) = presetRow(lightingPresets[index], { formatLightingTime(it) }) { v ->
                    setLightingValue(index, v, true)
                }
                lightingPresetButtons.add(buttons)
                highlightPresets(buttons, lightingPresets[index], lightingTimeValues[index], lightingConfigKnown)
                card.addView(row, marginParams(4))
            }
            settingsContent.addView(card, marginParams(5))
        }
        if (lightingConfigKnown) updateLightingViews()
    }

    private var lightingConfigKnown = false

    private fun circularLightingButton(symbol: String, action: () -> Unit): Button = Button(this).apply {
        text = symbol; textSize = 18f; isAllCaps = false; minWidth = dp(0); minimumHeight = dp(0)
        setPadding(0,0,0,0); setTextColor(WHITE)
        background = rounded(DARK, STROKE, 2).apply { cornerRadius = dp(50).toFloat() }
        setOnClickListener { controlFeedback(this); action() }
    }

    // Curva cuadrática: concentra resolución del fader en la zona de tiempos bajos.
    // La escala sigue alcanzando el máximo completo y los botones conservan pasos de 100 ms.
    private fun lightingProgressToValue(index: Int, progress: Int): Int {
        val fraction = progress.coerceIn(0, 1000) / 1000.0
        return ((lightingRanges[index] * fraction * fraction / 100.0).roundToInt() * 100)
            .coerceIn(0, lightingRanges[index])
    }

    private fun lightingValueToProgress(index: Int, value: Int): Int {
        if (lightingRanges[index] <= 0 || value <= 0) return 0
        return (sqrt(value.coerceIn(0, lightingRanges[index]).toDouble() / lightingRanges[index]) * 1000.0).roundToInt()
            .coerceIn(0, 1000)
    }

    private fun changeLightingValue(index: Int, delta: Int) = setLightingValue(index, lightingTimeValues[index] + delta, true)

    private fun setLightingValue(index: Int, value: Int, send: Boolean) {
        val bounded = value.coerceIn(0, lightingRanges[index])
        lightingTimeValues[index] = bounded
        if (index < lightingTimeViews.size) lightingTimeViews[index].text = formatLightingTime(bounded)
        if (index < lightingTimeSeekViews.size && lightingTimeSeekViews[index].progress != lightingValueToProgress(index, bounded)) lightingTimeSeekViews[index].progress = lightingValueToProgress(index, bounded)
        if (index < lightingPresetButtons.size) highlightPresets(lightingPresetButtons[index], lightingPresets[index], bounded, true)
        if (send) sendCommand("${lightingCommands[index]},$bounded")
    }

    private fun formatLightingTime(value: Int): String {
        if (value < 1000) return "$value ms"
        val minutes = value / 60000
        val remainder = value % 60000
        val seconds = remainder / 1000
        val milliseconds = remainder % 1000
        val parts = mutableListOf<String>()
        if (minutes > 0) parts.add("${minutes} min")
        if (seconds > 0) parts.add("${seconds} s")
        if (milliseconds > 0) parts.add("${milliseconds} ms")
        return parts.joinToString(" ")
    }

    private fun updateLightingViews() {
        for (i in lightingTimeValues.indices) {
            if (i < lightingTimeViews.size) lightingTimeViews[i].text = formatLightingTime(lightingTimeValues[i])
            if (i < lightingTimeSeekViews.size && lightingTimeSeekViews[i].progress != lightingValueToProgress(i, lightingTimeValues[i])) lightingTimeSeekViews[i].progress = lightingValueToProgress(i, lightingTimeValues[i])
            if (i < lightingPresetButtons.size) highlightPresets(lightingPresetButtons[i], lightingPresets[i], lightingTimeValues[i], lightingConfigKnown)
        }
    }

    private fun showLightingInfo(index: Int, title: String, bodyText: String = lightingInfo.getOrElse(index) { "" }) {
        val panel = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(20), dp(18), dp(20), dp(16))
            background = rounded(DARK, BLUE, 2)
        }
        val header = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER_VERTICAL }
        val infoMark = TextView(this).apply {
            text = "ⓘ"; textSize = 28f; setTextColor(BLUE); gravity = Gravity.CENTER
        }
        header.addView(infoMark, LinearLayout.LayoutParams(dp(42), dp(42)))
        val heading = TextView(this).apply {
            text = title; textSize = 16f; setTextColor(WHITE); typeface = Typeface.DEFAULT_BOLD
            setPadding(dp(8), 0, dp(8), 0)
        }
        header.addView(heading, LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f))
        val close = TextView(this).apply {
            text = "×"; textSize = 28f; setTextColor(GRIS); gravity = Gravity.CENTER
            setOnClickListener { (it.tag as? android.app.Dialog)?.dismiss() }
        }
        header.addView(close, LinearLayout.LayoutParams(dp(36), dp(36)))
        panel.addView(header)
        val body = TextView(this).apply {
            text = bodyText; textSize = 15f; setTextColor(WHITE)
            setPadding(dp(8), dp(16), dp(8), dp(12))
        }
        panel.addView(body)
        val understood = Button(this).apply {
            text = "Entendido"; isAllCaps = false; textSize = 14f; setTextColor(WHITE)
            background = rounded(BLUE, BLUE, 2); setPadding(dp(18), dp(6), dp(18), dp(6))
        }
        panel.addView(understood, LinearLayout.LayoutParams(LinearLayout.LayoutParams.WRAP_CONTENT, dp(42)).apply { gravity = Gravity.END })
        val dialog = AlertDialog.Builder(this).setView(panel).create()
        close.tag = dialog
        understood.setOnClickListener { dialog.dismiss() }
        dialog.show()
        dialog.window?.setBackgroundDrawableResource(android.R.color.transparent)
        dialog.window?.setDimAmount(0.72f)
    }

    // ---------- v1.5.9: Energía y reposo (Deep Sleep, firmware v0.9.5) ----------
    private fun formatMinutes(minutes: Int): String {
        val h = minutes / 60
        val m = minutes % 60
        return when {
            h == 0 -> "$m min"
            m == 0 -> "$h h"
            else -> "$h h $m min"
        }
    }

    private fun formatRemaining(seconds: Long): String {
        if (seconds < 60) return "$seconds s"
        val totalMin = seconds / 60
        return if (totalMin < 60) "$totalMin min ${seconds % 60} s" else formatMinutes(totalMin.toInt())
    }

    private fun buildSleepSettings() {
        addSettingText(settingsContent, "ENERGÍA Y REPOSO", 10f, GRIS, true)
        addAdvancedToggle(settingsContent)
        addSettingText(settingsContent,
            "Tras el bloqueo, el módulo espera el tiempo indicado y a que las luces estén apagadas, y entra en reposo profundo. Solo el desbloqueo lo despierta.",
            9f, GRIS)

        // Apagado tras bloqueo (segundos)
        val delayCard = lightingCard("Reposo tras bloqueo") {
            showLightingInfo(-1, "Reposo tras bloqueo",
                "Tiempo que espera el módulo desde la señal de bloqueo antes de entrar en reposo profundo. Si alguna luz sigue encendida, espera a que se apague. Desbloquear, abrir una puerta o dar contacto cancelan la cuenta.")
        }
        sleepDelayValueView = valueText(if (sleepConfigKnown) formatLightingTime(sleepDelaySeconds * 1000) else "—", 12f, BLUE).apply { typeface = Typeface.DEFAULT_BOLD }
        delayCard.addView(sleepDelayValueView)
        if (advancedSettings) {
            sleepDelaySeek = sleepSliderRow(delayCard, sleepDelayRange, { sleepDelaySeconds }, 5,
                { v -> setSleepDelay(v, false) }, { sendSleepDelay() })
            sleepDelayPresetButtons = emptyList()
        } else {
            sleepDelaySeek = null
            val (row, buttons) = presetRow(sleepDelayPresets, { formatLightingTime(it * 1000) }) { v -> setSleepDelay(v, true) }
            sleepDelayPresetButtons = buttons
            delayCard.addView(row, marginParams(4))
        }
        settingsContent.addView(delayCard, marginParams(5))

        // Respaldo sin bloqueo (minutos)
        val backupCard = lightingCard("Reposo sin bloqueo (respaldo)") {
            showLightingInfo(-1, "Reposo sin bloqueo",
                "Si no llega ninguna señal de bloqueo (por ejemplo, el vehículo se queda abierto), el módulo entra en reposo cuando pasa este tiempo sin actividad de puerta ni de contacto.")
        }
        sleepBackupValueView = valueText(if (sleepConfigKnown) formatMinutes(sleepBackupMinutes) else "—", 12f, BLUE).apply { typeface = Typeface.DEFAULT_BOLD }
        backupCard.addView(sleepBackupValueView)
        if (advancedSettings) {
            sleepBackupSeek = sleepSliderRow(backupCard, sleepBackupRange, { sleepBackupMinutes }, 10,
                { v -> setSleepBackup(v, false) }, { sendSleepBackup() })
            sleepBackupPresetButtons = emptyList()
        } else {
            sleepBackupSeek = null
            val (row, buttons) = presetRow(sleepBackupPresets, { formatMinutes(it) }) { v -> setSleepBackup(v, true) }
            sleepBackupPresetButtons = buttons
            backupCard.addView(row, marginParams(4))
        }
        settingsContent.addView(backupCard, marginParams(5))

        sleepStatusView = valueText("", 10f, GRIS)
        settingsContent.addView(sleepStatusView, marginParams(4))
        addSettingButton(settingsContent, "Actualizar estado") { sendCommand("SLEEP_GET") }
        updateSleepViews()
    }

    // Fila − / slider lineal / + para los tiempos de reposo (modo avanzado).
    private fun sleepSliderRow(card: LinearLayout, range: IntRange, current: () -> Int, step: Int,
                               onMove: (Int) -> Unit, onRelease: () -> Unit): SeekBar {
        val row = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER_VERTICAL }
        row.addView(circularLightingButton("−") { onMove(current() - step); onRelease() }, LinearLayout.LayoutParams(dp(32), dp(32)))
        val seek = SeekBar(this).apply {
            max = range.last - range.first
            progress = (current() - range.first).coerceIn(0, max)
            progressTintList = android.content.res.ColorStateList.valueOf(BLUE)
            thumbTintList = android.content.res.ColorStateList.valueOf(BLUE)
            setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
                override fun onProgressChanged(sb: SeekBar, progress: Int, fromUser: Boolean) {
                    if (fromUser) onMove(range.first + progress)
                }
                override fun onStartTrackingTouch(sb: SeekBar) {}
                override fun onStopTrackingTouch(sb: SeekBar) { onRelease() }
            })
        }
        row.addView(seek, LinearLayout.LayoutParams(0, dp(42), 1f).apply { leftMargin = dp(1); rightMargin = dp(1) })
        row.addView(circularLightingButton("+") { onMove(current() + step); onRelease() }, LinearLayout.LayoutParams(dp(32), dp(32)))
        card.addView(row)
        return seek
    }

    private fun setSleepDelay(value: Int, send: Boolean) {
        sleepDelaySeconds = value.coerceIn(sleepDelayRange.first, sleepDelayRange.last)
        updateSleepViews()
        if (send) sendSleepDelay()
    }

    private fun setSleepBackup(value: Int, send: Boolean) {
        sleepBackupMinutes = value.coerceIn(sleepBackupRange.first, sleepBackupRange.last)
        updateSleepViews()
        if (send) sendSleepBackup()
    }

    private fun sendSleepDelay() { sendCommand("SLEEP_DELAY_S,$sleepDelaySeconds") }
    private fun sendSleepBackup() { sendCommand("SLEEP_TIMEOUT_MIN,$sleepBackupMinutes") }

    private fun updateSleepViews() {
        sleepDelayValueView?.text = if (sleepConfigKnown) formatLightingTime(sleepDelaySeconds * 1000) else "—"
        sleepBackupValueView?.text = if (sleepConfigKnown) formatMinutes(sleepBackupMinutes) else "—"
        sleepDelaySeek?.let { val p = sleepDelaySeconds - sleepDelayRange.first; if (it.progress != p) it.progress = p }
        sleepBackupSeek?.let { val p = sleepBackupMinutes - sleepBackupRange.first; if (it.progress != p) it.progress = p }
        highlightPresets(sleepDelayPresetButtons, sleepDelayPresets, sleepDelaySeconds, sleepConfigKnown)
        highlightPresets(sleepBackupPresetButtons, sleepBackupPresets, sleepBackupMinutes, sleepConfigKnown)
        sleepStatusView?.text = when {
            !sleepConfigKnown -> "Sin datos del módulo. Requiere firmware v0.9.5 o posterior."
            sleepLockRemainingS >= 0 -> "Bloqueado: entra en reposo en ${formatRemaining(sleepLockRemainingS)} (si las luces están apagadas)."
            sleepBackupRemainingS >= 0 -> "Sin bloqueo: reposo de respaldo en ${formatRemaining(sleepBackupRemainingS)}."
            else -> "Configuración recibida del módulo."
        }
    }

    // ---------- v1.6.1: Sensor de luz (LDR, firmware v0.9.9) ----------
    private fun ldrPercent(adc: Int) = (adc * 100 + 2047) / 4095

    private fun ldrValueLabel(adc: Int) = "$adc (${ldrPercent(adc)} %)"

    // Umbral de vuelta a día, según el sentido del divisor.
    private fun ldrDayThreshold() = if (ldrInverted) ldrThreshold - ldrHysteresis else ldrThreshold + ldrHysteresis

    // Valor de preset en el sentido actual (los presets están en sentido normal).
    private fun ldrPresetValue(i: Int) = if (ldrInverted) 4095 - ldrSensitivityPresets[i] else ldrSensitivityPresets[i]

    // Ajusta umbral/histéresis para que el firmware los acepte (umbral+hist <= 4095, o hist <= umbral si invertido).
    private fun clampLdr() {
        ldrThreshold = ldrThreshold.coerceIn(ldrThresholdRange.first, ldrThresholdRange.last)
        ldrHysteresis = ldrHysteresis.coerceIn(ldrHysteresisRange.first, ldrHysteresisRange.last)
        ldrStabilitySeconds = ldrStabilitySeconds.coerceIn(ldrStabilityRange.first, ldrStabilityRange.last)
        if (!ldrInverted && ldrThreshold + ldrHysteresis > 4095) ldrHysteresis = 4095 - ldrThreshold
        if (ldrInverted && ldrHysteresis > ldrThreshold) ldrHysteresis = ldrThreshold
        ldrHysteresis = ldrHysteresis.coerceAtLeast(ldrHysteresisRange.first)
        if (!ldrInverted && ldrThreshold + ldrHysteresis > 4095) ldrThreshold = 4095 - ldrHysteresis
        if (ldrInverted && ldrHysteresis > ldrThreshold) ldrThreshold = ldrHysteresis
    }

    private fun sendLdrConfig() {
        clampLdr()
        ldrError = ""
        commandQueue.removeIf { it.startsWith("LDR_CFG,") }
        sendCommand("LDR_CFG,${if (ldrAuto) 1 else 0},$ldrThreshold,$ldrHysteresis,$ldrStabilitySeconds,${if (ldrInverted) 1 else 0}")
    }

    private fun buildLdrSettings() {
        addSettingText(settingsContent, "SENSOR DE LUZ (LDR)", 10f, GRIS, true)
        addAdvancedToggle(settingsContent)
        addSettingText(settingsContent,
            "Con el cambio automático activado, la pantalla pasa a modo noche cuando baja la luz y vuelve a día cuando sube. Calíbralo en el vehículo: mira la lectura con luz de día y al anochecer.",
            9f, GRIS)

        ldrAutoSwitch = addSettingSwitch(settingsContent, "Cambio automático día / noche", ldrAuto) { v ->
            if (v == ldrAuto) return@addSettingSwitch
            ldrAuto = v
            sendLdrConfig()
            updateLdrViews()
        }

        // Lectura en vivo
        val readingCard = lightingCard("Lectura actual") {
            showLightingInfo(-1, "Lectura actual",
                "Valor filtrado del LDR (0-4095 del ADC y su porcentaje). Se actualiza cada segundo mientras esta página está abierta. El tema indicado es el que dicta el LDR; el botón MODO puede cambiarlo temporalmente.")
        }
        ldrReadingView = valueText("—", 12f, BLUE)
        readingCard.addView(ldrReadingView)
        settingsContent.addView(readingCard, marginParams(5))

        // Sensibilidad / umbral
        val thresholdCard = lightingCard(if (advancedSettings) "Umbral de paso a noche" else "Sensibilidad") {
            showLightingInfo(-1, "Sensibilidad",
                "Indica con cuánta luz pasa a modo noche. Más sensibilidad = cambia antes, con más luz. Lo más fiable es poner el vehículo con la luz a la que quieres el cambio y pulsar \"Usar la luz actual\".")
        }
        ldrThresholdValueView = valueText("—", 12f, BLUE)
        thresholdCard.addView(ldrThresholdValueView)
        if (advancedSettings) {
            ldrThresholdSeek = sleepSliderRow(thresholdCard, ldrThresholdRange, { ldrThreshold }, 10,
                { v -> ldrThreshold = v; clampLdr(); updateLdrViews() }, { sendLdrConfig() })
            ldrPresetButtons = emptyList()
        } else {
            ldrThresholdSeek = null
            val (row, buttons) = presetRow(intArrayOf(0, 1, 2, 3), { ldrSensitivityLabels[it] }) { i ->
                ldrThreshold = ldrPresetValue(i); sendLdrConfig(); updateLdrViews()
            }
            ldrPresetButtons = buttons
            thresholdCard.addView(row, marginParams(4))
        }
        thresholdCard.addView(Button(this).apply {
            text = "Usar la luz actual como punto de cambio"
            textSize = menuText(10f); isAllCaps = false; setTextColor(WHITE)
            background = rounded(BLACK, STROKE, 1)
            setOnClickListener {
                controlFeedback(this)
                if (ldrReading < 0) { ldrError = "Sin lectura del LDR todavía"; updateLdrViews(); return@setOnClickListener }
                ldrThreshold = ldrReading; sendLdrConfig(); updateLdrViews()
            }
        }, marginParams(4))
        settingsContent.addView(thresholdCard, marginParams(5))

        if (advancedSettings) {
            val hystCard = lightingCard("Histéresis") {
                showLightingInfo(-1, "Histéresis",
                    "Margen entre el paso a noche y la vuelta a día, para que no parpadee al anochecer. Vuelve a día cuando la lectura supera el umbral más este margen (o lo baja, si el sentido está invertido).")
            }
            ldrHysteresisValueView = valueText("—", 12f, BLUE)
            hystCard.addView(ldrHysteresisValueView)
            ldrHysteresisSeek = sleepSliderRow(hystCard, ldrHysteresisRange, { ldrHysteresis }, 10,
                { v -> ldrHysteresis = v; clampLdr(); updateLdrViews() }, { sendLdrConfig() })
            settingsContent.addView(hystCard, marginParams(5))

            val stabCard = lightingCard("Tiempo de confirmación") {
                showLightingInfo(-1, "Tiempo de confirmación",
                    "Segundos que la luz debe mantenerse por encima o por debajo del umbral antes de cambiar el tema. Evita cambios al pasar bajo un puente o una farola.")
            }
            ldrStabilityValueView = valueText("—", 12f, BLUE)
            stabCard.addView(ldrStabilityValueView)
            ldrStabilitySeek = sleepSliderRow(stabCard, ldrStabilityRange, { ldrStabilitySeconds }, 1,
                { v -> ldrStabilitySeconds = v; clampLdr(); updateLdrViews() }, { sendLdrConfig() })
            settingsContent.addView(stabCard, marginParams(5))

            ldrInvertSwitch = addSettingSwitch(settingsContent, "Sentido invertido (más luz = lectura menor)", ldrInverted) { v ->
                if (v == ldrInverted) return@addSettingSwitch
                ldrInverted = v
                ldrThreshold = 4095 - ldrThreshold   // conserva el mismo nivel de luz al reflejar
                sendLdrConfig()
                updateLdrViews()
            }
        } else {
            ldrHysteresisValueView = null; ldrStabilityValueView = null
            ldrHysteresisSeek = null; ldrStabilitySeek = null; ldrInvertSwitch = null
        }

        ldrStatusView = valueText("", 10f, GRIS)
        settingsContent.addView(ldrStatusView, marginParams(4))
        updateLdrViews()
        reconnectHandler.removeCallbacks(ldrPollRunnable)
        reconnectHandler.post(ldrPollRunnable)
    }

    private fun updateLdrViews() {
        ldrAutoSwitch?.let { if (it.isChecked != ldrAuto) it.isChecked = ldrAuto; it.isEnabled = ldrConfigKnown }
        ldrInvertSwitch?.let { if (it.isChecked != ldrInverted) it.isChecked = ldrInverted; it.isEnabled = ldrConfigKnown }
        ldrReadingView?.text = when {
            !ldrConfigKnown -> "—"
            ldrReading < 0 -> "Sin lectura"
            else -> "${ldrValueLabel(ldrReading)} · ${if (ldrNight) "Noche" else "Día"}"
        }
        ldrThresholdValueView?.text = if (!ldrConfigKnown) "—" else
            "Noche ${if (ldrInverted) "por encima de" else "por debajo de"} ${ldrValueLabel(ldrThreshold)}"
        ldrHysteresisValueView?.text = if (!ldrConfigKnown) "—" else
            "$ldrHysteresis · vuelve a día en ${ldrValueLabel(ldrDayThreshold())}"
        ldrStabilityValueView?.text = if (!ldrConfigKnown) "—" else "$ldrStabilitySeconds s"
        ldrThresholdSeek?.let { val p = ldrThreshold - ldrThresholdRange.first; if (it.progress != p) it.progress = p }
        ldrHysteresisSeek?.let { val p = ldrHysteresis - ldrHysteresisRange.first; if (it.progress != p) it.progress = p }
        ldrStabilitySeek?.let { val p = ldrStabilitySeconds - ldrStabilityRange.first; if (it.progress != p) it.progress = p }
        val selectedPreset = (0..3).firstOrNull { ldrPresetValue(it) == ldrThreshold } ?: -1
        highlightPresets(ldrPresetButtons, intArrayOf(0, 1, 2, 3), selectedPreset, ldrConfigKnown)
        ldrStatusView?.text = when {
            ldrError.isNotEmpty() -> ldrError
            !ldrConfigKnown -> "Sin datos del módulo. Requiere firmware v0.9.9 o posterior."
            !ldrAuto -> "Cambio automático desactivado: el tema solo cambia con el botón MODO."
            else -> "Cambio automático activo."
        }
    }

    private fun applyLdrState(p: List<String>) {
        // CFG,LDR,<auto>,<umbral>,<hist>,<estab_s>,<inv>,<adc_filtrado|-1>,<DIA|NOCHE>
        if (p.size < 9) return
        val auto = p[2].toIntOrNull() ?: return
        val threshold = p[3].toIntOrNull() ?: return
        val hyst = p[4].toIntOrNull() ?: return
        val stab = p[5].toIntOrNull() ?: return
        val inv = p[6].toIntOrNull() ?: return
        val reading = p[7].toIntOrNull() ?: -1
        val night = p[8].trim() == "NOCHE"
        runOnUiThread {
            ldrConfigKnown = true
            // Mientras se arrastra un slider no se pisa el valor local con el del módulo.
            val dragging = listOf(ldrThresholdSeek, ldrHysteresisSeek, ldrStabilitySeek).any { it?.isPressed == true }
            if (!dragging) {
                ldrAuto = auto == 1
                ldrThreshold = threshold
                ldrHysteresis = hyst
                ldrStabilitySeconds = stab
                ldrInverted = inv == 1
            }
            ldrReading = reading
            ldrNight = night
            updateLdrViews()
        }
    }

    private fun buildSensorSettings() {
        addSettingText(settingsContent, "UNIDADES", 10f, GRIS, true)
        addSettingSpinner(settingsContent, "Temperatura", listOf("°C", "°F"), temperatureUnit) {
            temperatureUnit = it
            settingsPrefs.edit().putString("temperature_unit", it).apply()
            if (latestTelemetry.size == 5 || latestTelemetry.size == 7 || latestTelemetry.size == 9) showTelemetry(latestTelemetry.joinToString(","))
        }
        addSettingSpinner(settingsContent, "Presión", listOf("hPa", "mbar"), pressureUnit) {
            pressureUnit = it
            settingsPrefs.edit().putString("pressure_unit", it).apply()
            if (latestTelemetry.size >= 7) showTelemetry(latestTelemetry.joinToString(","))
        }
        addSettingSpinner(settingsContent, "Altitud", listOf("m", "ft"), altitudeUnit) {
            altitudeUnit = it
            settingsPrefs.edit().putString("altitude_unit", it).apply()
            if (latestTelemetry.size >= 7) showTelemetry(latestTelemetry.joinToString(","))
        }

        addSettingText(settingsContent, "ALTITUD BAROMÉTRICA", 11f, BLUE, true)
        addSettingText(settingsContent, "Introduce la altitud conocida del lugar donde está el vehículo. La referencia se guardará en el ESP32 y corregirá la altitud calculada por el BMP280.", 9f, GRIS)
        altitudeReferenceStatusView = TextView(this).apply {
            textSize = menuText(9f)
            setTextColor(GRIS)
            text = if (altitudeReferenceMeters.isFinite()) String.format(java.util.Locale.US, "Referencia guardada: %.1f m", altitudeReferenceMeters) else "Referencia: no comunicada por el ESP32"
            setPadding(dp(2), dp(4), dp(2), dp(4))
        }
        settingsContent.addView(altitudeReferenceStatusView, marginParams(1))
        val altitudeInput = EditText(this).apply {
            hint = if (altitudeUnit == "ft") "Altitud conocida (ft)" else "Altitud conocida (m)"
            inputType = android.text.InputType.TYPE_CLASS_NUMBER or android.text.InputType.TYPE_NUMBER_FLAG_SIGNED or android.text.InputType.TYPE_NUMBER_FLAG_DECIMAL
            setSingleLine(true)
            setTextColor(WHITE)
            setHintTextColor(GRIS)
            setPadding(dp(9), dp(7), dp(9), dp(7))
            background = rounded(BLACK, STROKE, 1)
        }
        settingsContent.addView(altitudeInput, marginParams(2))
        addSettingButton(settingsContent, "Guardar altitud de referencia") {
            val entered = altitudeInput.text.toString().trim().replace(',', '.').toFloatOrNull()
            if (entered == null || !entered.isFinite()) {
                setStatus("● Introduce una altitud válida")
            } else {
                val meters = if (altitudeUnit == "ft") entered / 3.28084f else entered
                if (sendCommand("ALT_REF,${String.format(java.util.Locale.US, "%.2f", meters)}")) {
                    setStatus("● Orden enviada; esperando confirmación del ESP32")
                }
            }
        }
        addSettingButton(settingsContent, "Restablecer calibración de altitud") {
            if (sendCommand("ALT_RESET")) setStatus("● Esperando confirmación del ESP32")
        }

        addSettingText(settingsContent, "CALIBRACIÓN", 11f, BLUE, true)
        addSettingText(settingsContent, "Inclinómetros · puesta a cero independiente", 9f, GRIS)
        addSettingButton(settingsContent, "Poner a cero inclinación longitudinal") {
            sendCommand("ZERO,LONG")
        }
        addSettingButton(settingsContent, "Poner a cero inclinación lateral") {
            sendCommand("ZERO,LAT")
        }

        addSettingText(settingsContent, "Brújula · calibración magnética 2D", 10f, GRIS, true)
        addSettingText(settingsContent, "ADVERTENCIA: realiza esta calibración en un sitio controlado y lejos del tráfico. El módulo debe permanecer instalado en su posición definitiva. Conduce lentamente describiendo círculos amplios; no manipules el móvil mientras conduces.", 9f, WHITE)
        magCalibrationStatusView = TextView(this).apply {
            textSize = menuText(10f)
            setTextColor(GREEN)
            setPadding(dp(2), dp(6), dp(2), dp(6))
            text = "Calibración sin iniciar"
        }
        settingsContent.addView(magCalibrationStatusView, marginParams(2))
        addSettingButton(settingsContent, "Iniciar calibración de brújula") {
            if (connectedGatt == null) setStatus("● Conecta la consola antes de calibrar")
            else {
                if (sendCommand("MAGCAL_START")) {
                    magCalibrationState = "STARTING"
                    updateMagCalibrationStatus("Solicitando inicio…")
                }
            }
        }
        addSettingButton(settingsContent, "Pausar / reanudar calibración") {
            when (magCalibrationState) {
                "CAPTURING" -> sendCommand("MAGCAL_PAUSE")
                "PAUSED" -> sendCommand("MAGCAL_RESUME")
                else -> setStatus("● No hay una calibración activa")
            }
        }
        addSettingButton(settingsContent, "Cancelar calibración") {
            sendCommand("MAGCAL_CANCEL")
            magCalibrationState = "IDLE"
            updateMagCalibrationStatus("Calibración cancelada")
        }

        // Calibración manual del rumbo: offset independiente del ajuste de elipse.
        addSettingText(settingsContent, "Brújula · ajuste manual de offset", 10f, GRIS, true)
        addSettingText(settingsContent, "Con el vehículo detenido y en la orientación que quieras usar como referencia, introduce el rumbo que indica el teléfono o selecciona el punto cardinal. La app calcula la diferencia con el rumbo actual de la consola.", 9f, WHITE)
        magOffsetStatusView = TextView(this).apply {
            textSize = menuText(9f)
            setTextColor(GREEN)
            setPadding(dp(2), dp(5), dp(2), dp(5))
            text = magOffsetStatusText
        }
        settingsContent.addView(magOffsetStatusView, marginParams(2))
        val magOffsetDegreesInput = EditText(this).apply {
            hint = "Rumbo de referencia (0–359,9°)"
            inputType = android.text.InputType.TYPE_CLASS_NUMBER or android.text.InputType.TYPE_NUMBER_FLAG_DECIMAL
            setSingleLine(true)
            setTextColor(WHITE)
            setHintTextColor(GRIS)
            setPadding(dp(9), dp(7), dp(9), dp(7))
            background = rounded(BLACK, STROKE, 1)
        }
        settingsContent.addView(magOffsetDegreesInput, marginParams(2))
        addSettingButton(settingsContent, "Ajustar offset usando grados") {
            val reference = magOffsetDegreesInput.text.toString().trim().replace(',', '.').toFloatOrNull()
            val current = latestTelemetry.getOrNull(4)?.toFloatOrNull()
            if (connectedGatt == null) magOffsetStatusView.text = "Conecta la consola antes de ajustar el rumbo"
            else if (reference == null || !reference.isFinite() || reference !in 0f..360f) magOffsetStatusView.text = "Introduce un rumbo válido entre 0 y 360°"
            else if (current == null || !current.isFinite()) magOffsetStatusView.text = "Aún no hay un rumbo válido de la consola"
            else {
                val target = if (reference >= 360f) 0f else reference
                val delta = ((target - current + 540f) % 360f) - 180f
                if (sendCommand("MAG_OFFSET,${String.format(java.util.Locale.US, "%.2f", delta)}"))
                    magOffsetStatusView.text = "Offset calculado (${String.format(java.util.Locale.US, "%+.2f", delta)}°); esperando confirmación"
            }
        }
        var selectedMagCardinalDegrees = 0f
        addSettingSpinner(settingsContent, "Referencia cardinal", listOf("N · 0°", "NE · 45°", "E · 90°", "SE · 135°", "S · 180°", "SO · 225°", "O · 270°", "NO · 315°"), "N · 0°") { selected ->
            selectedMagCardinalDegrees = when (selected) {
                "NE · 45°" -> 45f; "E · 90°" -> 90f; "SE · 135°" -> 135f;
                "S · 180°" -> 180f; "SO · 225°" -> 225f; "O · 270°" -> 270f;
                "NO · 315°" -> 315f; else -> 0f
            }
        }
        addSettingButton(settingsContent, "Aplicar referencia cardinal seleccionada") {
            val current = latestTelemetry.getOrNull(4)?.toFloatOrNull()
            if (connectedGatt == null) magOffsetStatusView.text = "Conecta la consola antes de ajustar el rumbo"
            else if (current == null || !current.isFinite()) magOffsetStatusView.text = "Aún no hay un rumbo válido de la consola"
            else {
                val delta = ((selectedMagCardinalDegrees - current + 540f) % 360f) - 180f
                if (sendCommand("MAG_OFFSET,${String.format(java.util.Locale.US, "%.2f", delta)}"))
                    magOffsetStatusView.text = "Offset calculado (${String.format(java.util.Locale.US, "%+.2f", delta)}°); esperando confirmación"
            }
        }
        addSettingButton(settingsContent, "Eliminar offset manual (0°)") {
            if (sendCommand("MAG_OFFSET_RESET")) magOffsetStatusView.text = "Offset cero enviado; esperando confirmación del ESP32"
        }

        addSettingText(settingsContent, "CORRECCIÓN DE TEMPERATURA", 11f, BLUE, true)
        addTemperatureOffsetControl("Exterior · SHT40", true)
        addTemperatureOffsetControl("Interior · AHT20", false)

        addSettingText(settingsContent, "ALARMAS DE INCLINACIÓN", 11f, BLUE, true)
        addTiltAlarmControl("Longitudinal", true)
        addTiltAlarmControl("Lateral", false)

        addSettingText(settingsContent, "DIAGNÓSTICO", 10f, GRIS, true)
        val connected = connectedGatt != null
        addSettingText(settingsContent, "BLE: ${if (connected) "conectado" else "sin conexión"}", 10f, if (connected) GREEN else GRIS)
        val age = if (lastTelemetryAt == 0L) "sin lecturas" else "hace ${((System.currentTimeMillis() - lastTelemetryAt) / 1000L).coerceAtLeast(0)} s"
        addSettingText(settingsContent, "Temperatura/humedad exterior: SHT40 · $age", 9f)
        addSettingText(settingsContent, "Temperatura/humedad interior: AHT20 · ESP32", 9f)
        addSettingText(settingsContent, "Rumbo e inclinación: LSM303 · ESP32", 9f)
        addSettingText(settingsContent, "Presión y altitud: BMP280 · ESP32", 9f)
        addSettingText(settingsContent, "Coordenadas GPS: móvil", 9f)
    }

    private fun addTemperatureOffsetControl(label: String, exterior: Boolean) {
        val current = if (exterior) exteriorTemperatureOffset else interiorTemperatureOffset
        val valueLabel = TextView(this).apply {
            text = String.format(java.util.Locale.US, "%s: %+.1f °C", label, current)
            textSize = menuText(10f)
            setTextColor(WHITE)
            setPadding(dp(2), dp(5), dp(2), dp(3))
        }
        settingsContent.addView(valueLabel, marginParams(2))
        val seek = SeekBar(this).apply {
            max = 100
            progress = ((current + 5f) * 10f).toInt().coerceIn(0, 100)
            setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
                override fun onProgressChanged(bar: SeekBar?, progress: Int, fromUser: Boolean) {
                    if (!fromUser) return
                    val offset = (progress - 50) / 10f
                    valueLabel.text = String.format(java.util.Locale.US, "%s: %+.1f °C", label, offset)
                }
                override fun onStartTrackingTouch(bar: SeekBar?) = Unit
                override fun onStopTrackingTouch(bar: SeekBar?) {
                    val offset = ((bar?.progress ?: 50) - 50) / 10f
                    val key = if (exterior) "OUT" else "IN"
                    if (sendCommand("TEMP_OFFSET,$key,${String.format(java.util.Locale.US, "%.1f", offset)}")) {
                        if (exterior) exteriorTemperatureOffset = offset else interiorTemperatureOffset = offset
                        setStatus("● Orden enviada; esperando confirmación del ESP32")
                    }
                }
            })
        }
        settingsContent.addView(seek, marginParams(0))
        addSettingButton(settingsContent, "Reset ${if (exterior) "exterior" else "interior"} · 0,0 °C") {
            if (sendCommand("TEMP_OFFSET,${if (exterior) "OUT" else "IN"},0.0")) {
                if (exterior) exteriorTemperatureOffset = 0f else interiorTemperatureOffset = 0f
                showSettingsOverlay("Sensores y calibración")
                setStatus("● Orden enviada; esperando confirmación del ESP32")
            }
        }
    }

    private fun addTiltAlarmControl(label: String, longitudinal: Boolean) {
        val threshold = if (longitudinal) longitudinalAlarmThreshold else lateralAlarmThreshold
        val enabled = if (longitudinal) longitudinalAlarmEnabled else lateralAlarmEnabled
        val input = EditText(this).apply {
            hint = "Umbral $label (grados)"
            inputType = android.text.InputType.TYPE_CLASS_NUMBER or android.text.InputType.TYPE_NUMBER_FLAG_DECIMAL
            setSingleLine(true)
            setTextColor(WHITE)
            setHintTextColor(GRIS)
            setPadding(dp(9), dp(7), dp(9), dp(7))
            background = rounded(BLACK, STROKE, 1)
            if (threshold.isFinite()) setText(String.format(java.util.Locale.US, "%.1f", threshold))
        }
        settingsContent.addView(input, marginParams(2))
        lateinit var alarmSwitch: Switch
        var suppressAlarmCallback = false
        alarmSwitch = addSettingSwitch(settingsContent, "Alarma ${label.lowercase(java.util.Locale.ROOT)}", enabled) { value ->
            if (suppressAlarmCallback) return@addSettingSwitch
            val degrees = input.text.toString().trim().replace(',', '.').toFloatOrNull()
            if (value && (degrees == null || !degrees.isFinite() || degrees <= 0f || degrees > 90f)) {
                setStatus("● Introduce un umbral entre 0 y 90°")
                suppressAlarmCallback = true
                alarmSwitch.isChecked = false
                suppressAlarmCallback = false
            } else {
                val angle = degrees ?: threshold.takeIf { it.isFinite() } ?: 0f
                if (sendCommand("TILT_ALARM,${if (longitudinal) "LONG" else "LAT"},${if (value) 1 else 0},${String.format(java.util.Locale.US, "%.1f", angle)}")) {
                    if (longitudinal) longitudinalAlarmEnabled = value else lateralAlarmEnabled = value
                    if (longitudinal) longitudinalAlarmThreshold = angle else lateralAlarmThreshold = angle
                    setStatus("● Orden enviada; esperando confirmación del ESP32")
                } else {
                    suppressAlarmCallback = true
                    alarmSwitch.isChecked = !value
                    suppressAlarmCallback = false
                }
            }
        }
        addSettingButton(settingsContent, "Guardar umbral ${label.lowercase(java.util.Locale.ROOT)}") {
            val degrees = input.text.toString().trim().replace(',', '.').toFloatOrNull()
            if (degrees == null || !degrees.isFinite() || degrees <= 0f || degrees > 90f) {
                setStatus("● Introduce un umbral entre 0 y 90°")
            } else {
                val enabledNow = if (longitudinal) longitudinalAlarmEnabled else lateralAlarmEnabled
                if (sendCommand("TILT_ALARM,${if (longitudinal) "LONG" else "LAT"},${if (enabledNow) 1 else 0},${String.format(java.util.Locale.US, "%.1f", degrees)}")) {
                    if (longitudinal) longitudinalAlarmThreshold = degrees else lateralAlarmThreshold = degrees
                    setStatus("● Orden enviada; esperando confirmación del ESP32")
                }
            }
        }
    }

    private fun updateMagCalibrationStatus(message: String? = null) {
        if (!::magCalibrationStatusView.isInitialized) return
        magCalibrationStatusView.text = message ?: when (magCalibrationState) {
            "CAPTURING" -> "Capturando muestras · $magCalibrationProgress%"
            "PAUSED" -> "Calibración pausada · $magCalibrationProgress%"
            "DONE" -> "Calibración completada y guardada en ESP32"
            "ERROR" -> when (magCalibrationError) {
                "COVERAGE" -> "Calibración rechazada: cobertura insuficiente o datos irregulares. Se conserva la anterior."
                "NVS" -> "No se pudo guardar. Se conserva la calibración anterior."
                "SENSOR" -> "Sensor magnético no disponible."
                "BUSY" -> "Hay otro diagnóstico activo."
                else -> "Calibración no válida; se conserva la anterior"
            }
            else -> "Calibración sin iniciar"
        }
    }

    private fun applyCalibrationState(raw: String) {
        val p = raw.split(',')
        if (p.size < 2 || p[0] != "MAGCAL") return
        magCalibrationState = p[1]
        magCalibrationError = if (p.size >= 3 && p[1] == "ERROR") p[2] else ""
        if (p.size >= 3 && p[1] != "ERROR") magCalibrationProgress = p[2].toIntOrNull()?.coerceIn(0, 100) ?: magCalibrationProgress
        runOnUiThread { updateMagCalibrationStatus() }
    }

    private fun applyConfigurationState(raw: String) {
        val p = raw.split(',')
        if (p.size < 3 || p[0] != "CFG") return
        val value = p[2].toFloatOrNull()
        when (p[1]) {
            // v1.6.0: valor real del LED ambiente (firmware v0.9.8). setProgress no envía AMBIENT_PWM (fromUser = false).
            // v1.6.1: sensor de luz (firmware v0.9.9)
            "LDR" -> applyLdrState(p)
            "AMBIENT_PWM" -> {
                val v = p[2].toIntOrNull()?.coerceIn(0, 100) ?: return
                if (::ambientSeekControl.isInitialized) runOnUiThread { ambientSeekControl.progress = v }
            }
            "MAG_OFFSET" -> {
                magOffsetStatusText = if (value == null) "Offset manual no confirmado" else String.format(java.util.Locale.US, "Offset magnético guardado: %+.2f°", value)
                if (::magOffsetStatusView.isInitialized) runOnUiThread {
                    magOffsetStatusView.text = magOffsetStatusText
                }
            }
            "ALT_REF" -> {
                altitudeReferenceMeters = value ?: Float.NaN
                if (::altitudeReferenceStatusView.isInitialized) runOnUiThread {
                    altitudeReferenceStatusView.text = if (value == null) "Referencia: sin calibrar" else String.format(java.util.Locale.US, "Referencia guardada: %.1f m", value)
                }
            }
            "TEMP_OUT" -> {
                val numeric = value ?: return
                exteriorTemperatureOffset = numeric.coerceIn(-5f, 5f)
            }
            "TEMP_IN" -> {
                val numeric = value ?: return
                interiorTemperatureOffset = numeric.coerceIn(-5f, 5f)
            }
            "TILT_LONG_THRESHOLD" -> {
                longitudinalAlarmThreshold = value ?: return
            }
            "TILT_LAT_THRESHOLD" -> {
                lateralAlarmThreshold = value ?: return
            }
            "TILT_LONG_ENABLED" -> {
                longitudinalAlarmEnabled = (value ?: return) >= 0.5f
            }
            "TILT_LAT_ENABLED" -> {
                lateralAlarmEnabled = (value ?: return) >= 0.5f
            }
            // v1.5.9: reposo (firmware v0.9.5)
            "SLEEP_DELAY_S" -> {
                val v = p[2].toIntOrNull() ?: return
                runOnUiThread { sleepConfigKnown = true; sleepDelaySeconds = v.coerceIn(sleepDelayRange.first, sleepDelayRange.last); updateSleepViews() }
            }
            "SLEEP_TIMEOUT_MIN" -> {
                val v = p[2].toIntOrNull() ?: return
                runOnUiThread { sleepConfigKnown = true; sleepBackupMinutes = v.coerceIn(sleepBackupRange.first, sleepBackupRange.last); updateSleepViews() }
            }
            "SLEEP" -> {
                // CFG,SLEEP,<retardo_s>,<respaldo_min>,<s_restantes_bloqueo|-1>,<s_restantes_respaldo>
                if (p.size < 6) return
                val delay = p[2].toIntOrNull() ?: return
                val backup = p[3].toIntOrNull() ?: return
                val lockRemaining = p[4].toLongOrNull() ?: -1L
                val backupRemaining = p[5].toLongOrNull() ?: -1L
                runOnUiThread {
                    sleepConfigKnown = true
                    sleepDelaySeconds = delay.coerceIn(sleepDelayRange.first, sleepDelayRange.last)
                    sleepBackupMinutes = backup.coerceIn(sleepBackupRange.first, sleepBackupRange.last)
                    sleepLockRemainingS = lockRemaining
                    sleepBackupRemainingS = backupRemaining
                    updateSleepViews()
                }
            }
        }
    }

    private fun buildGeneralSettings() {
        if (BuildConfig.DEV_BUILD) {
            addSettingSwitch(settingsContent, "Vista desarrollador (todas las pestañas, también sin conexión)", devViewEnabled) { enabled ->
                setDevView(enabled)
            }
            addSettingText(settingsContent, "Desactívalo para ver la app como la verá un usuario. También se cambia tocando el aviso naranja/gris de la cabecera.", 9f, GRIS)
        }
        addSettingSwitch(settingsContent, "Mostrar posición GPS del móvil", showGpsEnabled) { enabled ->
            showGpsEnabled = enabled
            settingsPrefs.edit().putBoolean("show_gps", enabled).apply()
            if (::gpsCard.isInitialized) gpsCard.visibility = if (enabled) View.VISIBLE else View.GONE
            if (enabled) startGpsIfPermitted()
            else try { locationListener?.let { locationManager?.removeUpdates(it) } } catch (_: Exception) {}
        }
        addSettingSwitch(settingsContent, "Vibración al pulsar", vibrationEnabled) {
            vibrationEnabled = it
            settingsPrefs.edit().putBoolean("vibration", it).apply()
        }
        addSettingSwitch(settingsContent, "Mantener pantalla encendida", keepScreenOnEnabled) {
            keepScreenOnEnabled = it
            settingsPrefs.edit().putBoolean("keep_screen_on", it).apply()
            applyKeepScreenOn()
        }

        addSettingButton(settingsContent, "Restaurar valores predeterminados") {
            android.app.AlertDialog.Builder(this)
                .setTitle("Restaurar preferencias")
                .setMessage("Se restablecerán los ajustes de la aplicación. Los módulos Bluetooth guardados no se eliminarán.")
                .setNegativeButton("Cancelar", null)
                .setPositiveButton("Restaurar") { _, _ ->
                    settingsPrefs.edit().clear().apply()
                    loadAppPreferences()
                    applyKeepScreenOn()
                    buildInterface()
                    updateModeButtons(); updateBankButtons(); updateBrightnessControl()
                    if (showGpsEnabled) startGpsIfPermitted()
                    showSettingsOverlay("Preferencias")
                }.show()
        }
    }

    private fun buildHeaderSettings() {
        if (loadVehicles().size > 1) {
            addSettingText(settingsContent, "Cabecera de «${activeVehicle()?.nombre ?: ""}». Cada vehículo tiene la suya.", 10f, BLUE, true)
        }
        addSettingText(settingsContent, "Texto de cabecera · máximo 18 caracteres", 10f, GRIS)
        val edit = EditText(this).apply {
            setText(headerText)
            setSelection(text.length)
            filters = arrayOf(InputFilter.LengthFilter(18))
            textSize = 14f
            setTextColor(WHITE)
            setHintTextColor(GRIS)
            background = rounded(BLACK, STROKE, 1)
            setPadding(dp(7), dp(5), dp(7), dp(5))
        }
        settingsContent.addView(edit, marginParams(4))
        addSettingButton(settingsContent, "Guardar texto") {
            headerText = edit.text.toString().trim().take(18).ifBlank { DEFAULT_HEADER_TEXT }
            saveActiveVehicleHeader()
            updateHeaderDisplay()
            showSettingsOverlay("Cabecera")
        }

        addSettingText(settingsContent, "Diseño de cabecera", 10f, GRIS, true)
        addSettingButton(settingsContent,
            if (headerStyle == DEFAULT_HEADER_STYLE) "✓ Sin ilustración · LTR Connect" else "Sin ilustración · LTR Connect") {
            headerStyle = DEFAULT_HEADER_STYLE
            saveActiveVehicleHeader()
            updateHeaderDisplay()
            showSettingsOverlay("Cabecera")
        }

        // Las opciones se crean recorriendo el catálogo: no existe un límite fijo.
        for (illustration in headerIllustrations) {
            val selected = headerStyle == illustration.id
            val option = LinearLayout(this).apply {
                orientation = LinearLayout.HORIZONTAL
                gravity = Gravity.CENTER_VERTICAL
                setPadding(dp(8), dp(7), dp(8), dp(7))
                background = rounded(
                    if (selected) (if (darkTheme) 0xFF172B49.toInt() else 0xFFD7E7FA.toInt()) else DARK,
                    if (selected) BLUE else STROKE,
                    if (selected) 2 else 1
                )
                isClickable = true
                isFocusable = true
                contentDescription = "Seleccionar ${illustration.title}"
                setOnClickListener {
                    headerStyle = illustration.id
                    saveActiveVehicleHeader()
                    updateHeaderDisplay()
                    showSettingsOverlay("Cabecera")
                }
            }
            val thumbnail = ImageView(this).apply {
                setImageResource(illustration.drawableRes)
                scaleType = ImageView.ScaleType.FIT_CENTER
                contentDescription = "Vista previa: ${illustration.title}"
            }
            option.addView(thumbnail, LinearLayout.LayoutParams(dp(88), dp(48)))
            val labels = LinearLayout(this).apply {
                orientation = LinearLayout.VERTICAL
                setPadding(dp(12), 0, 0, 0)
            }
            val title = TextView(this).apply {
                text = (if (selected) "✓ " else "") + illustration.title
                textSize = 13f
                setTextColor(WHITE)
                setTypeface(null, Typeface.BOLD)
            }
            val description = TextView(this).apply {
                text = illustration.description
                textSize = 10f
                setTextColor(GRIS)
            }
            labels.addView(title)
            labels.addView(description)
            option.addView(labels, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
            settingsContent.addView(option, marginParams(7))
        }

        addSettingButton(settingsContent, "Restaurar cabecera original") {
            headerText = DEFAULT_HEADER_TEXT
            headerStyle = DEFAULT_HEADER_STYLE
            saveActiveVehicleHeader()
            updateHeaderDisplay()
            showSettingsOverlay("Cabecera")
        }
    }

    // ===================== v1.8.0: VEHÍCULOS =====================
    // Cada módulo guardado pertenece a un vehículo (blePrefs "device_vehicle_<MAC>").
    // Vehículos en blePrefs "vehicles" (JSON: id, name, header_text, header_style); activo en "active_vehicle".
    // El primer módulo que aparece define el vehículo activo; los módulos de otro vehículo quedan en pausa.
    private class Vehiculo(val id: String, var nombre: String, var headerText: String, var headerStyle: String)

    private fun loadVehicles(): MutableList<Vehiculo> {
        val array = try { JSONArray(blePrefs.getString("vehicles", "[]") ?: "[]") } catch (_: Exception) { JSONArray() }
        val list = mutableListOf<Vehiculo>()
        for (i in 0 until array.length()) {
            val o = array.optJSONObject(i) ?: continue
            val id = o.optString("id")
            if (id.isBlank()) continue
            list.add(Vehiculo(id, o.optString("name", "Mi vehículo"),
                o.optString("header_text", DEFAULT_HEADER_TEXT), o.optString("header_style", DEFAULT_HEADER_STYLE)))
        }
        return list
    }

    private fun saveVehicles(list: List<Vehiculo>) {
        val array = JSONArray()
        list.forEach {
            array.put(JSONObject().put("id", it.id).put("name", it.nombre)
                .put("header_text", it.headerText).put("header_style", it.headerStyle))
        }
        blePrefs.edit().putString("vehicles", array.toString()).apply()
    }

    private fun activeVehicle(): Vehiculo? = loadVehicles().firstOrNull { it.id == activeVehicleId }
    private fun vehicleIdOf(address: String): String? = blePrefs.getString("device_vehicle_$address", null)
    private fun vehicleAddresses(vehicleId: String): List<String> = savedDeviceAddresses().filter { vehicleIdOf(it) == vehicleId }
    private fun isActiveLink(link: BleLink): Boolean = vehicleIdOf(link.address).let { it == null || it == activeVehicleId }
    private fun activeVehicleHasReadyLink(): Boolean = links.values.any { it.ready && it.module != null && isActiveLink(it) }
    private fun moduleCode(address: String): String = address.replace(":", "").takeLast(4).uppercase()
    private fun moduleTypeFromName(name: String): LtrModulo? = LtrModulo.values().firstOrNull { name.startsWith(it.pestana) }
    private fun savedModuleType(address: String): LtrModulo? = links[address]?.module
        ?: blePrefs.getString("device_module_$address", null)?.let { n -> LtrModulo.values().firstOrNull { it.name == n } }

    // Primera vez con v1.8.0: lo ya guardado pasa a «Mi vehículo», con la cabecera actual.
    private fun ensureVehicles() {
        var list = loadVehicles()
        if (list.isEmpty()) {
            list = mutableListOf(Vehiculo(newVehicleId(), "Mi vehículo", headerText, headerStyle))
            saveVehicles(list)
        }
        val ids = list.map { it.id }.toSet()
        val editor = blePrefs.edit()
        savedDeviceAddresses().forEach { if (vehicleIdOf(it) !in ids) editor.putString("device_vehicle_$it", list[0].id) }
        activeVehicleId = blePrefs.getString("active_vehicle", null)?.takeIf { it in ids } ?: list[0].id
        editor.putString("active_vehicle", activeVehicleId).apply()
        applyVehicleHeader()
    }

    private fun newVehicleId(): String = "v" + System.currentTimeMillis()

    private fun applyVehicleHeader() {
        val vehicle = loadVehicles().firstOrNull { it.id == (activeVehicleId ?: blePrefs.getString("active_vehicle", null)) } ?: return
        headerText = vehicle.headerText.take(18).ifBlank { DEFAULT_HEADER_TEXT }
        headerStyle = if (vehicle.headerStyle == DEFAULT_HEADER_STYLE || headerIllustrations.any { it.id == vehicle.headerStyle })
            vehicle.headerStyle else DEFAULT_HEADER_STYLE
    }

    private fun saveActiveVehicleHeader() {
        val list = loadVehicles()
        val vehicle = list.firstOrNull { it.id == activeVehicleId } ?: return
        vehicle.headerText = headerText
        vehicle.headerStyle = headerStyle
        saveVehicles(list)
    }

    private fun createVehicle(name: String): Vehiculo {
        val list = loadVehicles()
        val vehicle = Vehiculo(newVehicleId(), name, name.take(18), DEFAULT_HEADER_STYLE)
        list.add(vehicle)
        saveVehicles(list)
        return vehicle
    }

    private fun renameVehicle(vehicleId: String, newName: String) {
        val list = loadVehicles()
        val vehicle = list.firstOrNull { it.id == vehicleId } ?: return
        // Si la cabecera mostraba el nombre del vehículo, se actualiza con él.
        if (vehicle.headerText == vehicle.nombre.take(18)) vehicle.headerText = newName.take(18)
        vehicle.nombre = newName
        saveVehicles(list)
        if (vehicleId == activeVehicleId) { applyVehicleHeader(); updateHeaderDisplay() }
        updateConnectionStatus()
        showSettingsOverlay("Conexión")
    }

    private fun confirmDeleteVehicle(vehicle: Vehiculo) {
        val addresses = vehicleAddresses(vehicle.id)
        val detail = if (addresses.isEmpty()) "" else " y sus ${addresses.size} módulo(s) guardado(s)"
        AlertDialog.Builder(this)
            .setTitle("Eliminar vehículo")
            .setMessage("Se eliminará «${vehicle.nombre}»$detail. Los módulos se pueden volver a añadir con «Buscar módulos LTR».")
            .setNegativeButton("Cancelar", null)
            .setPositiveButton("Eliminar") { _, _ ->
                addresses.forEach { removeSavedDevice(it) }
                val list = loadVehicles().filter { it.id != vehicle.id }
                saveVehicles(list)
                if (vehicle.id == activeVehicleId) list.firstOrNull()?.let { setActiveVehicle(it.id, auto = false, force = true) }
                shortToast("${vehicle.nombre} eliminado")
                showSettingsOverlay("Conexión")
            }.show()
    }

    // Cambia el vehículo activo: sus módulos pasan a la pantalla y los del anterior quedan en pausa.
    private fun setActiveVehicle(vehicleId: String, auto: Boolean, force: Boolean = false) {
        if (vehicleId == activeVehicleId && !force) return
        val vehicle = loadVehicles().firstOrNull { it.id == vehicleId } ?: return
        val before = connectedModules()
        before.forEach { resetModuleData(it) }
        activeVehicleId = vehicleId
        blePrefs.edit().putString("active_vehicle", vehicleId).apply()
        applyVehicleHeader()
        updateHeaderDisplay()
        val after = connectedModules()
        before.filter { it !in after }.forEach { onModuleLost(it) }
        after.forEach { module ->
            linkFor(module)?.let { link ->
                sendToLink(link, "GET")
                sendToLink(link, "GET_CONFIG")
                sendToLink(link, "LIGHTCFG_GET")
            }
            onModuleDetected(module)
        }
        if (loadVehicles().size > 1 && ::pageNameFlash.isInitialized) showFlashLabel(vehicle.nombre, null, 1600L, 17f)
        if (!auto) logError("VEHÍCULO", "Vehículo activo cambiado a mano", vehicle.nombre)
        updateConnectionStatus()
    }

    private fun resetModuleData(module: LtrModulo) {
        when (module) {
            LtrModulo.NAV -> { resetTelemetryDisplay(); resetCourtesyLightsDisplay() }
            LtrModulo.CTRL -> resetControlData()
            else -> Unit
        }
    }

    // Sin módulos del vehículo activo: si otro vehículo está cerca, pasa a ser el activo.
    private fun checkVehicleAfterLoss() {
        if (activeVehicleHasReadyLink()) return
        if (SystemClock.elapsedRealtime() < vehicleSwitchGraceUntil) return
        val other = links.values.firstOrNull { it.ready && it.module != null && !isActiveLink(it) } ?: return
        vehicleIdOf(other.address)?.let { setActiveVehicle(it, auto = true) }
    }

    private val vehicleGraceRunnable = Runnable {
        vehicleSwitchGraceUntil = 0L
        checkVehicleAfterLoss()
        updateConnectionStatus()
    }

    private fun parkedVehicles(): List<Vehiculo> {
        val ids = links.values.filter { it.ready && it.module != null && !isActiveLink(it) }
            .mapNotNull { vehicleIdOf(it.address) }.distinct()
        return loadVehicles().filter { it.id in ids }
    }

    private fun updateVehicleNotice() {
        if (!::vehicleNoticeView.isInitialized) return
        val other = parkedVehicles().firstOrNull()
        if (other == null || !activeVehicleHasReadyLink()) {
            vehicleNoticeView.visibility = View.GONE
            return
        }
        vehicleNoticeView.text = "También cerca: ${other.nombre}\nCambiar ›"
        vehicleNoticeView.tag = other.id
        vehicleNoticeView.visibility = View.VISIBLE
    }

    private fun askVehicleName(title: String, initial: String, onOk: (String) -> Unit) {
        val edit = EditText(this).apply {
            setText(initial)
            setSelection(text.length)
            hint = "Ej.: Hilux, Patrol, coche de casa"
            filters = arrayOf(InputFilter.LengthFilter(18))
            isSingleLine = true
        }
        val box = FrameLayout(this).apply { setPadding(dp(20), dp(8), dp(20), 0); addView(edit) }
        AlertDialog.Builder(this)
            .setTitle(title)
            .setView(box)
            .setNegativeButton("Cancelar", null)
            .setPositiveButton("Guardar") { _, _ ->
                val name = edit.text.toString().trim().take(18)
                if (name.isBlank()) shortToast("Escribe un nombre para el vehículo") else onOk(name)
            }.show()
    }

    // Lista de vehículos para elegir (y «+ Nuevo vehículo»). excludeId deja fuera el vehículo actual al mover.
    private fun showVehicleChooser(title: String, type: LtrModulo?, excludeId: String?, onPick: (String) -> Unit) {
        val vehicles = loadVehicles().filter { it.id != excludeId }
        val labels = vehicles.map { v ->
            val has = type != null && vehicleAddresses(v.id).any { savedModuleType(it) == type }
            v.nombre + if (has) "  (ya tiene ${type?.nombreCorto})" else ""
        } + "+ Nuevo vehículo"
        AlertDialog.Builder(this)
            .setTitle(title)
            .setItems(labels.toTypedArray()) { _, which ->
                if (which < vehicles.size) onPick(vehicles[which].id)
                else askVehicleName("Nuevo vehículo", "") { name -> onPick(createVehicle(name).id) }
            }
            .setNegativeButton("Cancelar", null)
            .show()
    }

    // Un módulo de cada tipo por vehículo: si ya hay uno, se pregunta si se reemplaza.
    private fun confirmOnePerType(vehicleId: String, address: String, type: LtrModulo?, onOk: () -> Unit) {
        val clash = if (type == null) null else vehicleAddresses(vehicleId).firstOrNull { it != address && savedModuleType(it) == type }
        if (clash == null || type == null) { onOk(); return }
        val vehicleName = loadVehicles().firstOrNull { it.id == vehicleId }?.nombre ?: "Este vehículo"
        AlertDialog.Builder(this)
            .setTitle("Ya hay un ${type.pestana}")
            .setMessage("$vehicleName ya tiene un ${type.pestana} (${moduleCode(clash)}). ¿Reemplazarlo por el ${moduleCode(address)}?")
            .setNegativeButton("Cancelar", null)
            .setPositiveButton("Reemplazar") { _, _ ->
                removeSavedDevice(clash)
                onOk()
            }.show()
    }

    private fun saveIntoVehicle(device: BluetoothDevice, vehicleId: String, type: LtrModulo?) {
        confirmOnePerType(vehicleId, device.address, type) { saveAndConnect(device, vehicleId) }
    }

    private fun moveModuleToOtherVehicle(address: String) {
        val type = savedModuleType(address)
        showVehicleChooser("¿A qué vehículo pasa el ${type?.pestana ?: "módulo"} ${moduleCode(address)}?", type, vehicleIdOf(address)) { vehicleId ->
            confirmOnePerType(vehicleId, address, type) {
                blePrefs.edit().putString("device_vehicle_$address", vehicleId).apply()
                // Se reconecta para que entre con las reglas de su nuevo vehículo.
                links[address]?.let { link ->
                    if (link.gatt != null) {
                        try { link.gatt?.disconnect() } catch (_: Exception) {}
                        dropLink(link)
                        connectAddress(address)
                    }
                }
                updateConnectionStatus()
                showSettingsOverlay("Conexión")
            }
        }
    }

    // ===================== v1.7.0: MÓDULO CONTROL =====================
    // Protocolo (firmware CTRL v0.1.0):
    //   DATA   CTRL,T1,<°C|--->,<0 normal|1 alarma|2 sensor averiado>   (cada segundo)
    //   STATE  CFG,CTRL_FW,<versión> · CFG,CTRL_ALARM,T1,<0|1>,<umbral> · CFG,CTRL_SENSOR,T1,<DS18B20|NONE>
    //          ALARM,T1,<1 activa|0 desactivada>,<°C|---> · ERROR,CTRL_ALARM
    //   Orden  CTRL_ALARM,T1,<0|1>,<umbral °C>

    private fun formatControlTemperature(celsius: Float?): String {
        if (celsius == null) return "—.-${temperatureUnit}"
        val shown = if (temperatureUnit == "°F") celsius * 9f / 5f + 32f else celsius
        return String.format(java.util.Locale.US, "%.1f%s", shown, temperatureUnit)
    }

    private fun controlStateText(): Pair<String, Int> = when (ctrlT1State) {
        0 -> "Normal" to GREEN
        1 -> "⚠ ALARMA DE TEMPERATURA" to Color.RED
        2 -> "Sensor desconectado" to DEV_ORANGE
        else -> "Sin datos" to GRIS
    }

    private fun buildControlDashboardCard() {
        controlDashboardCard = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER
            setPadding(dp(14), dp(12), dp(14), dp(14))
            background = rounded(BLACK, STROKE, 2)
        }
        controlDashboardCard.addView(TextView(this).apply {
            text = "MÓDULO CONTROL · TEMPERATURA T1"
            textSize = 12f
            typeface = Typeface.DEFAULT_BOLD
            setTextColor(GRIS)
            gravity = Gravity.CENTER
        })
        controlDashboardValue = valueText("—.-°", 46f, WHITE)
        controlDashboardCard.addView(controlDashboardValue, marginParams(top = 6))
        controlDashboardState = valueText("Sin datos", 15f, GRIS)
        controlDashboardCard.addView(controlDashboardState, marginParams(top = 4))
        controlDashboardCard.setOnClickListener { showSettingsOverlay(LtrModulo.CTRL.pestana) }
    }

    private fun applyControlTelemetry(raw: String) {
        val parts = raw.trim().split(',')
        if (parts.size != 4 || parts[1] != "T1") {
            logError("BLE", "Telemetría del Módulo Control con formato inesperado", raw.take(100))
            return
        }
        val state = parts[3].toIntOrNull()
        if (state == null || state !in 0..2) {
            logError("BLE", "Estado de T1 no válido", raw.take(100))
            return
        }
        ctrlT1 = if (parts[2] == "---") null else parts[2].toFloatOrNull()
        ctrlT1State = state
        runOnUiThread { updateControlViews() }
    }

    private fun applyControlConfig(raw: String) {
        val parts = raw.trim().split(',')
        when {
            parts.size == 3 && parts[1] == "CTRL_FW" -> ctrlFirmware = parts[2]
            parts.size == 4 && parts[1] == "CTRL_SENSOR" && parts[2] == "T1" -> ctrlSensorName = parts[3]
            parts.size == 5 && parts[1] == "CTRL_ALARM" && parts[2] == "T1" -> {
                val enabled = parts[3] == "1"
                val threshold = parts[4].toFloatOrNull() ?: return
                // Si el usuario está cambiando el umbral, no pisar su valor con una confirmación anterior.
                reconnectHandler.removeCallbacks(ctrlSendAlarmRunnable)
                ctrlAlarmEnabled = enabled
                ctrlAlarmThreshold = threshold
                ctrlAlarmKnown = true
            }
            else -> return
        }
        runOnUiThread { updateControlViews() }
    }

    private fun applyControlAlarm(raw: String) {
        val parts = raw.trim().split(',')
        if (parts.size != 4 || parts[1] != "T1") return
        val active = parts[2] == "1"
        val value = if (parts[3] == "---") null else parts[3].toFloatOrNull()
        if (value != null) ctrlT1 = value
        if (active) ctrlT1State = 1 else if (ctrlT1State == 1) ctrlT1State = 0
        runOnUiThread {
            updateControlViews()
            if (active) {
                ctrlLastAlarmAt = System.currentTimeMillis()
                logError("CTRL", "Alarma de temperatura T1", formatControlTemperature(value))
                Toast.makeText(this, "⚠ Alarma de temperatura T1: ${formatControlTemperature(value)}", Toast.LENGTH_LONG).show()
                if (vibrationEnabled) window.decorView.performHapticFeedback(android.view.HapticFeedbackConstants.LONG_PRESS)
            } else {
                Toast.makeText(this, "Alarma de T1 desactivada", Toast.LENGTH_SHORT).show()
            }
        }
    }

    private fun resetControlData() {
        ctrlT1 = null
        ctrlT1State = -1
        ctrlAlarmKnown = false
        ctrlFirmware = null
        ctrlSensorName = null
        if (::controlDashboardCard.isInitialized) reconnectHandler.removeCallbacks(ctrlSendAlarmRunnable)
        runOnUiThread { updateControlViews() }
    }

    private fun updateControlViews() {
        val (stateText, stateColor) = controlStateText()
        val valueText = if (ctrlT1State == 2) "---" else formatControlTemperature(ctrlT1)
        if (::controlDashboardCard.isInitialized) {
            controlDashboardValue.text = valueText
            controlDashboardValue.setTextColor(if (ctrlT1State == 1) Color.RED else WHITE)
            controlDashboardState.text = stateText
            controlDashboardState.setTextColor(stateColor)
            controlDashboardCard.background = rounded(BLACK, if (ctrlT1State == 1) Color.RED else STROKE, if (ctrlT1State == 1) 3 else 2)
        }
        ctrlPageValueView?.apply {
            text = valueText
            setTextColor(if (ctrlT1State == 1) Color.RED else WHITE)
        }
        ctrlPageStateView?.apply { text = stateText; setTextColor(stateColor) }
        ctrlThresholdView?.text = String.format(java.util.Locale.US, "%.1f °C", ctrlAlarmThreshold)
        ctrlAlarmSwitch?.let { toggle ->
            ctrlUpdatingUi = true
            toggle.isChecked = ctrlAlarmEnabled
            ctrlUpdatingUi = false
        }
        if (::pageIndicator.isInitialized) restartIndicatorBlinkIfNeeded()
        ctrlConfigView?.text = buildString {
            append(if (ctrlAlarmKnown) "Configuración leída del módulo" else "Configuración aún no recibida del módulo")
            ctrlSensorName?.let { append(" · Sensor: ").append(if (it == "NONE") "no encontrado" else it) }
            ctrlFirmware?.let { append(" · Firmware v").append(it) }
        }
    }

    private fun sendControlAlarmConfig() {
        val command = String.format(
            java.util.Locale.US, "CTRL_ALARM,T1,%d,%.1f",
            if (ctrlAlarmEnabled) 1 else 0, ctrlAlarmThreshold
        )
        if (!sendCommand(command, LtrModulo.CTRL)) {
            Toast.makeText(this, "Sin conexión: el cambio no se ha enviado al módulo", Toast.LENGTH_SHORT).show()
        }
    }

    // Los cambios de umbral se envían 700 ms después del último toque (el módulo lo guarda en NVS).
    private fun scheduleControlAlarmSend() {
        reconnectHandler.removeCallbacks(ctrlSendAlarmRunnable)
        reconnectHandler.postDelayed(ctrlSendAlarmRunnable, 700L)
    }

    private fun changeControlThreshold(delta: Float) {
        val next = ((ctrlAlarmThreshold + delta) * 10f).roundToIntCompat() / 10f
        ctrlAlarmThreshold = next.coerceIn(ctrlThresholdRange.start, ctrlThresholdRange.endInclusive)
        ctrlThresholdView?.text = String.format(java.util.Locale.US, "%.1f °C", ctrlAlarmThreshold)
        scheduleControlAlarmSend()
    }

    private fun Float.roundToIntCompat(): Int = kotlin.math.round(this).toInt()

    private fun buildControlModuleSettings() {
        ctrlPageValueView = null
        ctrlPageStateView = null
        ctrlThresholdView = null
        ctrlAlarmSwitch = null
        ctrlConfigView = null
        if (!moduleVisible(LtrModulo.CTRL)) {
            addSettingText(settingsContent, "Ningún módulo conectado, por favor, entre a ajustes y compruebe la conexión", 12f, GRIS)
            return
        }
        if (!moduleConnected(LtrModulo.CTRL)) {
            addSettingText(settingsContent, "MODO DESARROLLO · sin conexión con el Módulo Control. Las pantallas se muestran, pero los cambios no se envían al módulo.", 10f, DEV_ORANGE, true)
        }

        // Lectura actual
        addSettingText(settingsContent, "TEMPERATURA T1", 10f, GRIS, true)
        val card = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER
            setPadding(dp(10), dp(10), dp(10), dp(10))
            background = rounded(DARK, STROKE, 2)
        }
        val value = valueText("—.-°", 36f, WHITE)
        card.addView(value)
        val state = valueText("Sin datos", 13f, GRIS)
        card.addView(state, marginParams(top = 2))
        settingsContent.addView(card, marginParams(4))
        ctrlPageValueView = value
        ctrlPageStateView = state

        // Alarma
        addSettingText(settingsContent, "ALARMA DE TEMPERATURA ALTA", 10f, GRIS, true)
        ctrlAlarmSwitch = addSettingSwitch(settingsContent, "Alarma habilitada", ctrlAlarmEnabled) { enabled ->
            if (ctrlUpdatingUi) return@addSettingSwitch
            ctrlAlarmEnabled = enabled
            reconnectHandler.removeCallbacks(ctrlSendAlarmRunnable)
            sendControlAlarmConfig()
        }
        addSettingText(settingsContent, "Umbral de alarma", 10f, WHITE, true)
        val row = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER_VERTICAL }
        fun stepButton(label: String, delta: Float) = Button(this).apply {
            text = label; textSize = menuText(11f); isAllCaps = false
            minWidth = dp(0); minimumHeight = dp(0); setPadding(dp(2), dp(4), dp(2), dp(4))
            setTextColor(WHITE); background = rounded(BLACK, STROKE, 1)
            setOnClickListener { controlFeedback(this); changeControlThreshold(delta) }
        }
        row.addView(stepButton("−5", -5f), LinearLayout.LayoutParams(0, dp(40), 1f).apply { rightMargin = dp(2) })
        row.addView(stepButton("−0,5", -0.5f), LinearLayout.LayoutParams(0, dp(40), 1f).apply { rightMargin = dp(2) })
        val threshold = valueText(String.format(java.util.Locale.US, "%.1f °C", ctrlAlarmThreshold), menuText(15f), BLUE)
        row.addView(threshold, LinearLayout.LayoutParams(0, dp(40), 1.6f))
        row.addView(stepButton("+0,5", 0.5f), LinearLayout.LayoutParams(0, dp(40), 1f).apply { leftMargin = dp(2) })
        row.addView(stepButton("+5", 5f), LinearLayout.LayoutParams(0, dp(40), 1f).apply { leftMargin = dp(2) })
        settingsContent.addView(row, marginParams(2))
        ctrlThresholdView = threshold
        addSettingText(settingsContent, "La alarma se activa al llegar al umbral y se desactiva al bajar 2,0 °C por debajo. Rango −40 a 125 °C. El umbral se guarda en el módulo.", 9f, GRIS)

        val info = TextView(this).apply {
            textSize = menuText(9f)
            setTextColor(GRIS)
            setPadding(dp(2), dp(8), dp(2), dp(4))
        }
        settingsContent.addView(info, marginParams(2))
        ctrlConfigView = info
        addSettingButton(settingsContent, "Volver a leer configuración") { sendCommand("GET_CONFIG", LtrModulo.CTRL) }
        updateControlViews()
    }

    // Pestañas preparadas para los módulos que todavía no existen.
    private fun buildFutureModuleSettings(module: LtrModulo) {
        if (!moduleVisible(module)) {
            addSettingText(settingsContent, "Ningún módulo conectado, por favor, entre a ajustes y compruebe la conexión", 12f, GRIS)
            return
        }
        if (moduleConnected(module)) {
            addSettingText(settingsContent, "Módulo conectado. Esta versión de la app todavía no tiene funciones para él.", 11f, GREEN, true)
        } else {
            addSettingText(settingsContent, "MODO DESARROLLO · módulo en desarrollo. Esta pestaña se activará cuando el módulo esté disponible.", 10f, DEV_ORANGE, true)
        }
        addSettingText(settingsContent, "FUNCIONES PREVISTAS", 10f, GRIS, true)
        val planned = when (module) {
            LtrModulo.CONF -> listOf(
                "Luces de acompañamiento al llegar y al salir (coming / leaving home)",
                "Encendido automático de luces",
                "Intermitentes de 3 destellos",
                "Antiniebla de giro (cornering)",
                "Subida de ventanillas al bloquear",
                "Funciona también sin contacto"
            )
            LtrModulo.CRUC -> listOf(
                "Estado del crucero: apagado, listo, activo, suspendido o fallo",
                "Velocidad medida y velocidad objetivo",
                "Posición y diagnóstico del actuador",
                "Motivo de la última desactivación (freno, embrague, mando…)",
                "Solo información y configuración con el crucero apagado: la app nunca lo activa ni acelera"
            )
            LtrModulo.SEC -> listOf(
                "Alarma avanzada del vehículo",
                "Vigilancia con el vehículo bloqueado",
                "Avisos en la app"
            )
            else -> emptyList()
        }
        planned.forEach { addSettingText(settingsContent, "•  $it", 10f, WHITE) }
    }
    // =================== fin v1.7.0: MÓDULO CONTROL ===================

    // ===================== v1.7.1: ORDEN DE MÓDULOS, PÁGINAS E INDICADOR =====================

    // Orden elegido por el usuario (pestañas del menú y páginas). Se guarda solo con los módulos que
    // ya se han detectado alguna vez; uno nuevo se añade al final.
    private fun storedModuleOrder(): List<LtrModulo> =
        (settingsPrefs.getString("module_order", "") ?: "").split(',')
            .mapNotNull { name -> LtrModulo.values().firstOrNull { it.name == name } }.distinct()

    private fun moduleOrder(): List<LtrModulo> {
        val stored = storedModuleOrder()
        return stored + LtrModulo.values().filter { it !in stored }
    }

    private fun rememberModuleInOrder(module: LtrModulo) {
        val stored = storedModuleOrder()
        if (module in stored) return
        settingsPrefs.edit().putString("module_order", (stored + module).joinToString(",") { it.name }).apply()
    }

    // Guarda el nuevo orden de los módulos visibles, sin mover de su sitio los que no se ven ahora.
    private fun saveVisibleModuleOrder(visibleOrder: List<LtrModulo>) {
        val full = moduleOrder().toMutableList()
        val slots = full.indices.filter { full[it] in visibleOrder }
        slots.forEachIndexed { i, slot -> full[slot] = visibleOrder[i] }
        val stored = storedModuleOrder().toSet() + visibleOrder
        settingsPrefs.edit().putString("module_order", full.filter { it in stored }.joinToString(",") { it.name }).apply()
    }

    private fun visiblePageModules(): List<LtrModulo> = moduleOrder().filter { moduleVisible(it) }

    // Aviso que hace parpadear en rojo el punto de una página (por ahora, la alarma de T1 del Control).
    private fun moduleHasAlert(module: LtrModulo): Boolean = when (module) {
        LtrModulo.CTRL -> moduleConnected(LtrModulo.CTRL) && ctrlT1State == 1
        else -> false
    }

    private lateinit var modulePager: androidx.viewpager2.widget.ViewPager2
    private lateinit var pagerAdapter: ModulePagesAdapter
    private lateinit var offlineHolder: ScrollView
    private lateinit var pageIndicator: LinearLayout
    private lateinit var pageNameFlash: TextView
    private var pageModules: List<LtrModulo> = emptyList()
    private val pageViews = mutableMapOf<LtrModulo, View>()
    private val indicatorItems = mutableListOf<Pair<LtrModulo, ImageView>>()
    private var indicatorBlinkOn = true
    private var lastShownPage: LtrModulo? = null
    private var backCallback: Any? = null
    private val EXIT_CONFIRM_MS = 2000L

    private val indicatorBlinkRunnable = object : Runnable {
        override fun run() {
            indicatorBlinkOn = !indicatorBlinkOn
            updatePageIndicator()
            if (indicatorItems.any { (m, _) -> moduleHasAlert(m) && m != currentPageModule() }) {
                reconnectHandler.postDelayed(this, 450L)
            } else {
                indicatorBlinkOn = true
                updatePageIndicator()
            }
        }
    }

    private fun currentPageModule(): LtrModulo? =
        if (::modulePager.isInitialized) pageModules.getOrNull(modulePager.currentItem) else null

    // Cada página es una vista fija que se coloca dentro del contenedor que le da el ViewPager2.
    private inner class ModulePagesAdapter : androidx.recyclerview.widget.RecyclerView.Adapter<androidx.recyclerview.widget.RecyclerView.ViewHolder>() {
        init { setHasStableIds(true) }
        override fun getItemCount(): Int = pageModules.size
        override fun getItemId(position: Int): Long = pageModules[position].ordinal.toLong()
        override fun getItemViewType(position: Int): Int = pageModules[position].ordinal
        override fun onCreateViewHolder(parent: ViewGroup, viewType: Int): androidx.recyclerview.widget.RecyclerView.ViewHolder {
            val holderView = FrameLayout(parent.context).apply {
                layoutParams = ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT)
            }
            return object : androidx.recyclerview.widget.RecyclerView.ViewHolder(holderView) {}
        }
        override fun onBindViewHolder(holder: androidx.recyclerview.widget.RecyclerView.ViewHolder, position: Int) {
            val container = holder.itemView as FrameLayout
            val page = pageViewFor(pageModules[position])
            if (page.parent === container) return
            (page.parent as? ViewGroup)?.removeView(page)
            container.removeAllViews()
            container.addView(page, FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT
            ))
        }
    }

    private fun pageScroll(content: View): ScrollView = ScrollView(this).apply {
        isFillViewport = true
        isVerticalScrollBarEnabled = false
        clipToPadding = false
        // Hueco abajo para que el indicador no tape el final de la página.
        setPadding(0, 0, 0, dp(46))
        addView(content)
    }

    private fun pageViewFor(module: LtrModulo): View = pageViews.getOrPut(module) {
        when (module) {
            LtrModulo.NAV -> pageScroll(dashboardFunctionalContainer)
            LtrModulo.CTRL -> {
                val column = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
                (controlDashboardCard.parent as? ViewGroup)?.removeView(controlDashboardCard)
                column.addView(controlDashboardCard, marginParams(top = 7))
                column.addView(valueText("Ajustes de la alarma: menú ☰ → Módulo Control", 11f, GRIS).apply {
                    setPadding(dp(8), dp(10), dp(8), dp(4))
                }, marginParams())
                pageScroll(column)
            }
            else -> {
                val card = LinearLayout(this).apply {
                    orientation = LinearLayout.VERTICAL
                    gravity = Gravity.CENTER
                    setPadding(dp(14), dp(24), dp(14), dp(24))
                    background = rounded(BLACK, STROKE, 2)
                }
                card.addView(valueText(module.pestana.uppercase(), 17f, BLUE))
                card.addView(valueText("Módulo en desarrollo.\nSu página se completará cuando el módulo esté disponible.", 12f, GRIS).apply {
                    setPadding(0, dp(8), 0, 0)
                }, marginParams())
                val column = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
                column.addView(card, marginParams(top = 7))
                pageScroll(column)
            }
        }
    }

    // Los deslizadores no deben hacer cambiar de página al moverlos en horizontal.
    @android.annotation.SuppressLint("ClickableViewAccessibility")
    private fun keepHorizontalDrag(view: View) {
        view.setOnTouchListener { v, event ->
            if (event.actionMasked == android.view.MotionEvent.ACTION_DOWN) v.parent?.requestDisallowInterceptTouchEvent(true)
            false
        }
    }

    private fun buildModulePager(content: FrameLayout) {
        modulePager = androidx.viewpager2.widget.ViewPager2(this).apply {
            offscreenPageLimit = LtrModulo.values().size
        }
        pagerAdapter = ModulePagesAdapter()
        modulePager.adapter = pagerAdapter
        modulePager.registerOnPageChangeCallback(object : androidx.viewpager2.widget.ViewPager2.OnPageChangeCallback() {
            override fun onPageSelected(position: Int) {
                val module = pageModules.getOrNull(position) ?: return
                updatePageIndicator()
                updateBackHandling()
                if (lastShownPage != null && lastShownPage != module) flashPageName(module)
                lastShownPage = module
                restartIndicatorBlinkIfNeeded()
            }
        })
        content.addView(modulePager, FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT
        ))
    }

    private fun buildPageIndicator() {
        pageNameFlash = TextView(this).apply {
            textSize = 12f
            typeface = Typeface.DEFAULT_BOLD
            setTextColor(BLUE)
            gravity = Gravity.CENTER
            setPadding(dp(12), dp(4), dp(12), dp(4))
            background = rounded(BLACK, BLUE, 1)
            alpha = 0f
            visibility = View.GONE
        }
        appRoot.addView(pageNameFlash, FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
            Gravity.BOTTOM or Gravity.CENTER_HORIZONTAL
        ).apply { bottomMargin = dp(50) })

        pageIndicator = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER
            setPadding(dp(8), dp(2), dp(8), dp(2))
            background = GradientDrawable().apply {
                setColor((BLACK and 0x00FFFFFF) or 0xD9000000.toInt())
                cornerRadius = dp(16).toFloat()
            }
            visibility = View.GONE
        }
        appRoot.addView(pageIndicator, FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.WRAP_CONTENT, dp(32),
            Gravity.BOTTOM or Gravity.CENTER_HORIZONTAL
        ).apply { bottomMargin = dp(12) })
    }

    // Recalcula qué páginas hay (módulos detectados, en el orden elegido) y la página de inicio.
    private fun refreshPages() {
        if (!::modulePager.isInitialized) return
        val newModules = visiblePageModules()
        if (newModules != pageModules) {
            val current = currentPageModule()
            pageModules = newModules
            pagerAdapter.notifyDataSetChanged()
            val index = if (current != null) newModules.indexOf(current) else -1
            // Si la página en la que estaba desaparece, se vuelve a la de inicio.
            modulePager.setCurrentItem(if (index >= 0) index else 0, false)
            lastShownPage = currentPageModule()
            rebuildPageIndicator()
        }
        val anyPage = pageModules.isNotEmpty()
        modulePager.visibility = if (anyPage) View.VISIBLE else View.GONE
        offlineHolder.visibility = if (anyPage) View.GONE else View.VISIBLE
        updatePageIndicator()
        updateBackHandling()
    }

    private fun rebuildPageIndicator() {
        pageIndicator.removeAllViews()
        indicatorItems.clear()
        pageModules.forEachIndexed { index, module ->
            val slot = FrameLayout(this).apply {
                isClickable = true
                contentDescription = if (index == 0) "Inicio: ${module.pestana}" else module.pestana
                setOnClickListener { controlFeedback(this); modulePager.setCurrentItem(index, true) }
            }
            val mark = ImageView(this).apply { scaleType = ImageView.ScaleType.FIT_CENTER }
            slot.addView(mark, FrameLayout.LayoutParams(dp(10), dp(10), Gravity.CENTER))
            pageIndicator.addView(slot, LinearLayout.LayoutParams(dp(28), dp(28)))
            indicatorItems.add(module to mark)
        }
        updatePageIndicator()
    }

    private fun updatePageIndicator() {
        if (!::pageIndicator.isInitialized) return
        pageIndicator.visibility = if (pageModules.size > 1) View.VISIBLE else View.GONE
        val current = currentPageModule()
        indicatorItems.forEachIndexed { index, (module, mark) ->
            val selected = module == current
            val alert = moduleHasAlert(module) && !selected
            val color = when {
                alert -> if (indicatorBlinkOn) Color.RED else (Color.RED and 0x00FFFFFF) or 0x40000000
                selected -> BLUE
                else -> GRIS
            }
            val size = if (index == 0) dp(if (selected) 22 else 17) else dp(if (selected) 11 else 7)
            if (index == 0) {
                mark.setImageResource(R.drawable.ic_page_home)
                mark.imageTintList = android.content.res.ColorStateList.valueOf(color)
                mark.background = null
            } else {
                mark.setImageDrawable(null)
                mark.background = GradientDrawable().apply { shape = GradientDrawable.OVAL; setColor(color) }
            }
            val params = mark.layoutParams as FrameLayout.LayoutParams
            if (params.width != size) {
                params.width = size; params.height = size
                mark.layoutParams = params
            }
        }
    }

    private fun restartIndicatorBlinkIfNeeded() {
        reconnectHandler.removeCallbacks(indicatorBlinkRunnable)
        if (indicatorItems.any { (m, _) -> moduleHasAlert(m) && m != currentPageModule() }) {
            reconnectHandler.postDelayed(indicatorBlinkRunnable, 450L)
        } else {
            indicatorBlinkOn = true
            updatePageIndicator()
        }
    }

    private val hidePageNameRunnable = Runnable {
        if (::pageNameFlash.isInitialized) pageNameFlash.animate().alpha(0f).setDuration(250L)
            .withEndAction { pageNameFlash.visibility = View.GONE }.start()
    }

    private fun flashPageName(module: LtrModulo) {
        showFlashLabel(module.pestana.uppercase(), moduleTabIcon(module), 1100L, 16f)
    }

    // v1.7.2: cartel inferior con icono opcional a la izquierda (nombre de página o aviso de salida).
    private fun showFlashLabel(text: String, iconRes: Int?, durationMs: Long, sizeSp: Float) {
        reconnectHandler.removeCallbacks(hidePageNameRunnable)
        // v1.7.2: 16 sp como "INCLINACIÓN" para el nombre de página; 17 sp como "MODO DE PANTALLA" para el aviso de salida.
        pageNameFlash.textSize = sizeSp
        val padH = if (iconRes == null) dp(18) else dp(14)
        val padV = if (iconRes == null) dp(10) else dp(6)
        pageNameFlash.setPadding(padH, padV, padH, padV)
        val icon = iconRes?.let { res ->
            androidx.core.content.ContextCompat.getDrawable(this, res)?.mutate()?.apply {
                setTint(BLUE)
                setBounds(0, 0, dp(20), dp(20))
            }
        }
        pageNameFlash.setCompoundDrawablesRelative(icon, null, null, null)
        pageNameFlash.compoundDrawablePadding = if (icon != null) dp(6) else 0
        pageNameFlash.text = text
        pageNameFlash.visibility = View.VISIBLE
        pageNameFlash.animate().cancel()
        pageNameFlash.animate().alpha(1f).setDuration(150L).start()
        reconnectHandler.postDelayed(hidePageNameRunnable, durationMs)
    }

    // Botón Atrás: cierra el menú o vuelve a la página de inicio.
    // v1.7.2: en la de inicio, la primera pulsación avisa y la segunda (antes de 2 s) sale de la app.
    private var exitArmedAt = 0L

    private fun handleBack(): Boolean {
        if (menuExpanded) { toggleMainMenu(); return true }
        if (::modulePager.isInitialized && modulePager.visibility == View.VISIBLE && modulePager.currentItem != 0) {
            modulePager.setCurrentItem(0, true)
            return true
        }
        val now = SystemClock.uptimeMillis()
        if (exitArmedAt != 0L && now - exitArmedAt < EXIT_CONFIRM_MS) {
            exitArmedAt = 0L
            reconnectHandler.removeCallbacks(hidePageNameRunnable)
            if (::pageNameFlash.isInitialized) { pageNameFlash.alpha = 0f; pageNameFlash.visibility = View.GONE }
            // Igual que hace Android 12+ por defecto: la app pasa a segundo plano sin destruirse.
            if (Build.VERSION.SDK_INT >= 31) moveTaskToBack(true) else finish()
            return true
        }
        exitArmedAt = now
        if (::pageNameFlash.isInitialized) showFlashLabel("Pulsa atrás otra vez para salir", null, EXIT_CONFIRM_MS, 17f)
        return true
    }

    private fun updateBackHandling() {
        // v1.7.2: siempre interceptamos Atrás (también en la página de inicio, por el aviso de salida).
        val needed = true
        if (Build.VERSION.SDK_INT >= 33) {
            val dispatcher = onBackInvokedDispatcher
            if (needed && backCallback == null) {
                val callback = android.window.OnBackInvokedCallback { handleBack() }
                dispatcher.registerOnBackInvokedCallback(android.window.OnBackInvokedDispatcher.PRIORITY_DEFAULT, callback)
                backCallback = callback
            } else if (!needed && backCallback != null) {
                dispatcher.unregisterOnBackInvokedCallback(backCallback as android.window.OnBackInvokedCallback)
                backCallback = null
            }
        }
    }

    @Deprecated("Solo para Android 12 o anterior; en 13+ se usa OnBackInvokedCallback")
    override fun onBackPressed() {
        if (!handleBack()) {
            @Suppress("DEPRECATION")
            super.onBackPressed()
        }
    }

    // ----- Pestañas de módulos en el menú: orden elegido, casita en la primera, arrastre para reordenar -----

    private lateinit var moduleTabContainer: LinearLayout
    private var draggedModuleTab: LinearLayout? = null

    private fun buildModuleTabItem(module: LtrModulo, iconRes: Int): LinearLayout {
        val item = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.START or Gravity.CENTER_VERTICAL
            setPadding(dp(8), dp(6), dp(4), dp(6))
            background = rounded(DARK, STROKE, 1)
            isClickable = true
            isFocusable = true
            tag = module
            contentDescription = module.pestana
            minimumHeight = dp(66)
            setOnClickListener {
                controlFeedback(this)
                showSettingsOverlay(module.pestana)
            }
            setOnLongClickListener { view ->
                if (moduleTabContainer.childCount < 2) return@setOnLongClickListener false
                controlFeedback(view)
                draggedModuleTab = view as LinearLayout
                view.startDragAndDrop(null, View.DragShadowBuilder(view), view, 0)
                view.visibility = View.INVISIBLE
                true
            }
            setOnDragListener { target, event -> onModuleTabDrag(target as LinearLayout, event) }
        }
        val top = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER_VERTICAL }
        top.addView(ImageView(this).apply {
            setImageResource(iconRes)
            imageTintList = android.content.res.ColorStateList.valueOf(WHITE)
            contentDescription = module.pestana
        }, LinearLayout.LayoutParams(dp(21), dp(21)))
        top.addView(View(this), LinearLayout.LayoutParams(0, 1, 1f))
        top.addView(ImageView(this).apply {
            setImageResource(R.drawable.ic_page_home)
            imageTintList = android.content.res.ColorStateList.valueOf(BLUE)
            contentDescription = "Página de inicio"
            tag = "home"
            visibility = View.GONE
        }, LinearLayout.LayoutParams(dp(16), dp(16)))
        item.addView(top, LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT))
        val label = TextView(this).apply {
            text = module.etiquetaMenu
            textSize = menuText(11f)
            setTextColor(WHITE)
            maxLines = 2
            setPadding(0, dp(3), 0, 0)
        }
        item.addView(label)
        categoryButtons[module.pestana] = item
        categoryLabels[module.pestana] = label
        return item
    }

    private fun moduleTabIcon(module: LtrModulo): Int = when (module) {
        LtrModulo.NAV -> R.drawable.ic_menu_compass
        LtrModulo.CTRL -> R.drawable.ic_menu_engine
        LtrModulo.CONF -> R.drawable.ic_menu_comfort
        LtrModulo.CRUC -> R.drawable.ic_menu_cruise
        LtrModulo.SEC -> R.drawable.ic_menu_security
    }

    // Coloca las pestañas de los módulos visibles en el orden elegido; la primera lleva la casita.
    private fun refreshModuleTabs() {
        if (::moduleTabContainer.isInitialized && draggedModuleTab == null) {
            moduleTabContainer.removeAllViews()
            visiblePageModules().forEach { module ->
                val item = categoryButtons[module.pestana] as? LinearLayout ?: buildModuleTabItem(module, moduleTabIcon(module))
                (item.parent as? ViewGroup)?.removeView(item)
                moduleTabContainer.addView(item, LinearLayout.LayoutParams(
                    LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT
                ).apply { bottomMargin = dp(5) })
            }
            updateModuleTabHomeMarks()
            updateSelectedCategory()
        }
        refreshPages()
    }

    private fun updateModuleTabHomeMarks() {
        for (i in 0 until moduleTabContainer.childCount) {
            moduleTabContainer.getChildAt(i).findViewWithTag<View>("home")?.visibility = if (i == 0) View.VISIBLE else View.GONE
        }
    }

    private fun onModuleTabDrag(target: LinearLayout, event: android.view.DragEvent): Boolean {
        val dragged = draggedModuleTab ?: return false
        when (event.action) {
            android.view.DragEvent.ACTION_DRAG_STARTED -> return true
            android.view.DragEvent.ACTION_DRAG_ENTERED -> {
                if (target !== dragged) {
                    val to = moduleTabContainer.indexOfChild(target)
                    if (to >= 0) {
                        val params = dragged.layoutParams
                        moduleTabContainer.removeView(dragged)
                        moduleTabContainer.addView(dragged, to, params)
                        updateModuleTabHomeMarks()
                        controlFeedback(target)
                    }
                }
                return true
            }
            android.view.DragEvent.ACTION_DROP -> return true
            android.view.DragEvent.ACTION_DRAG_ENDED -> {
                if (draggedModuleTab != null) finishModuleTabDrag()
                return true
            }
        }
        return true
    }

    private fun finishModuleTabDrag() {
        val dragged = draggedModuleTab ?: return
        draggedModuleTab = null
        dragged.visibility = View.VISIBLE
        val order = (0 until moduleTabContainer.childCount).mapNotNull { moduleTabContainer.getChildAt(it).tag as? LtrModulo }
        saveVisibleModuleOrder(order)
        updateModuleTabHomeMarks()
        refreshPages()
        // La página de inicio es siempre la primera: al cambiar el orden se vuelve a ella.
        if (::modulePager.isInitialized) modulePager.setCurrentItem(0, false)
        updateConnectionStatus()
    }

    private fun buildInformationSettings() {
        addSettingText(settingsContent, "LTR Connect", 14f, WHITE, true)
        addSettingText(settingsContent, "Marca: LTR Works", 10f)
        addSettingText(settingsContent, "Versión de la aplicación: ${BuildConfig.VERSION_NAME}", 10f)
        if (devAccessActive) addSettingText(settingsContent, "Acceso técnico: versión de desarrollo. Todas las pestañas visibles aunque no haya módulo conectado.", 9f, DEV_ORANGE)
        val connectedNow = connectedModules()
        if (connectedNow.isEmpty()) addSettingText(settingsContent, "Firmware: ningún módulo conectado", 9f, GRIS)
        connectedNow.forEach { m ->
            val fw = if (m == LtrModulo.CTRL && ctrlFirmware != null) "firmware v$ctrlFirmware" else "el módulo no comunica su versión"
            addSettingText(settingsContent, "Conectado: ${m.pestana} · $fw", 9f, GRIS)
        }
        addSettingText(settingsContent, "Estado BLE: ${statusView.text}", 10f)
        addSettingText(settingsContent, "Servicio: $SERVICE_UUID", 8f, GRIS)
        addSettingText(settingsContent, "Sensores y origen de datos", 10f, BLUE, true)
        addSettingText(settingsContent, "SHT40 y AHT20: temperaturas/humedades. LSM303: rumbo e inclinación. BMP280: presión y altitud. GPS: móvil.", 9f)
        addSettingText(settingsContent, "Registro local de incidencias · últimas 100", 10f, BLUE, true)
        val errors = errorEntries()
        if (errors.length() == 0) addSettingText(settingsContent, "No hay incidencias registradas.", 9f, GRIS)
        else {
            for (i in errors.length() - 1 downTo 0) {
                val entry = errors.optJSONObject(i) ?: continue
                val date = java.text.SimpleDateFormat("dd/MM HH:mm:ss", java.util.Locale.getDefault())
                    .format(java.util.Date(entry.optLong("time")))
                addSettingText(settingsContent, "$date · ${entry.optString("category")}\n${entry.optString("message")}\n${entry.optString("code")}", 9f, GRIS)
            }
        }
    }

    private inner class ImageButtonWithLabel(context: Context, private val index: Int) : Button(context) {

        private val sunPaint = Paint(Paint.ANTI_ALIAS_FLAG)
        private val labelPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
            typeface = Typeface.DEFAULT_BOLD
            textSize = dp(18).toFloat()
            textAlign = Paint.Align.CENTER
        }

        // Ajustable para desplazar únicamente el sol.
        private var sunOffsetX = dp(25)

        init {
            text = ""
            isAllCaps = false
            setPadding(dp(3), 0, dp(3), 0)
            minHeight = 0
            minimumHeight = 0
            gravity = Gravity.CENTER
            background = rounded(BLACK, STROKE, 2)
        }

        override fun onDraw(canvas: Canvas) {
            super.onDraw(canvas)

            labelPaint.color = currentTextColor

            // La B se dibuja centrada independientemente del icono.
            canvas.drawText(
                "B${index + 1}",
                width / 2f,
                height / 2f - (labelPaint.descent() + labelPaint.ascent()) / 2f,
                labelPaint
            )

            // Sol: posición independiente y ajustable.
            val icon = resources.getDrawable(R.drawable.sun_bank2, theme)
            icon.setBounds(
                sunOffsetX,
                (height - dp(23)) / 2,
                sunOffsetX + dp(23),
                (height + dp(23)) / 2
            )
            icon.setTint(currentTextColor)
            icon.draw(canvas)
        }
    }

    private fun toggleMainMenu() {
        menuExpanded = !menuExpanded
        setSettingsOverlayVisibility(menuExpanded)
        if (menuExpanded) showSettingsOverlay(selectedSettingsPage)
        else {
            if (scanPurpose == "MANUAL") stopScanIfNeeded()
        }
    }

    private inner class VehicleTiltView(context: Context, private val sideView: Boolean) : ImageView(context) {
        private var tiltDegrees = 0f
        init {
            setImageResource(if (sideView) R.drawable.vehicle_side else R.drawable.vehicle_front)
            scaleType = ScaleType.FIT_CENTER
            adjustViewBounds = true
            if (sideView) scaleX = 1f
        }
        fun setTilt(value: Float) {
            tiltDegrees = value.coerceIn(-90f, 90f)
            rotation = if (sideView) tiltDegrees else tiltDegrees
        }
    }

    private inner class LocationPinView(context: Context) : View(context) {
        private val paint = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = BLUE; style = Paint.Style.FILL }
        override fun onDraw(canvas: Canvas) {
            super.onDraw(canvas)
            val cx = width / 2f
            val cy = height / 2f
            val size = minOf(width, height) * 0.82f
            val path = Path().apply {
                moveTo(cx, cy + size * 0.48f)
                cubicTo(cx - size * 0.18f, cy + size * 0.18f, cx - size * 0.48f, cy - size * 0.12f, cx - size * 0.48f, cy - size * 0.34f)
                cubicTo(cx - size * 0.48f, cy - size * 0.95f, cx + size * 0.48f, cy - size * 0.95f, cx + size * 0.48f, cy - size * 0.34f)
                cubicTo(cx + size * 0.48f, cy - size * 0.12f, cx + size * 0.18f, cy + size * 0.18f, cx, cy + size * 0.48f)
                close()
            }
            canvas.drawPath(path, paint)
            paint.color = BLACK
            canvas.drawCircle(cx, cy - size * 0.38f, size * 0.17f, paint)
        }
    }

    private inner class PressureGaugeView(context: Context, initialPressureHpa: Float) : View(context) {
        private var pressureHpa = initialPressureHpa
        fun setPressure(value: Float) { pressureHpa = value; invalidate() }
        private val paint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
            color = BLUE; style = Paint.Style.STROKE; strokeWidth = dp(2).toFloat(); strokeCap = Paint.Cap.ROUND
        }
        override fun onDraw(canvas: Canvas) {
            super.onDraw(canvas)
            val cx = width / 2f
            val cy = height * 0.58f
            val radius = minOf(width * 0.43f, height * 0.46f)
            val oval = RectF(cx - radius, cy - radius, cx + radius, cy + radius)
            canvas.drawArc(oval, 150f, 240f, false, paint)
            // Marcas cortas repartidas por la escala, como en el manómetro de referencia.
            for (i in 0..8) {
                val a = Math.toRadians((150f + i * 30f).toDouble())
                val inner = radius * 0.82f
                val outer = radius * 0.98f
                canvas.drawLine(cx + inner * kotlin.math.cos(a).toFloat(), cy + inner * kotlin.math.sin(a).toFloat(),
                    cx + outer * kotlin.math.cos(a).toFloat(), cy + outer * kotlin.math.sin(a).toFloat(), paint)
            }
            val fraction = ((pressureHpa - 950f) / 100f).coerceIn(0f, 1f)
            val angle = Math.toRadians((150f + fraction * 240f).toDouble())
            val tipX = cx + radius * 0.70f * kotlin.math.cos(angle).toFloat()
            val tipY = cy + radius * 0.70f * kotlin.math.sin(angle).toFloat()
            paint.strokeWidth = dp(2).toFloat()
            canvas.drawLine(cx, cy, tipX, tipY, paint)
            paint.style = Paint.Style.FILL
            canvas.drawCircle(cx, cy, (2.2f * resources.displayMetrics.density), paint)
            paint.style = Paint.Style.STROKE
        }
    }

    private fun verticalColumn() = LinearLayout(this).apply {
        orientation = LinearLayout.VERTICAL
        gravity = Gravity.CENTER
        setPadding(dp(4), 0, dp(4), 0)
    }

    private fun horizontalCard() = LinearLayout(this).apply {
        orientation = LinearLayout.HORIZONTAL
        gravity = Gravity.CENTER
        setPadding(dp(4), dp(5), dp(4), dp(5))
        background = rounded(BLACK, STROKE, 2)
    }

    private fun verticalCard(title: String) = LinearLayout(this).apply {
        orientation = LinearLayout.VERTICAL
        gravity = Gravity.CENTER
        setPadding(dp(10), dp(7), dp(10), dp(8))
        background = rounded(BLACK, STROKE, 2)
        addView(sectionTitle(title))
    }

    private fun sectionTitle(text: String) = TextView(this).apply {
        this.text = text
        textSize = 16f
        setTextColor(BLUE)
        typeface = Typeface.DEFAULT_BOLD
        gravity = Gravity.CENTER
    }

    private fun valueText(text: String, size: Float, color: Int) = TextView(this).apply {
        this.text = text
        textSize = size
        setTextColor(color)
        typeface = Typeface.DEFAULT_BOLD
        gravity = Gravity.CENTER
        maxLines = 2
    }

    private fun textButton(text: String, size: Float) = Button(this).apply {
        this.text = text
        textSize = size
        isAllCaps = false
        setTextColor(BLUE)
        typeface = Typeface.DEFAULT_BOLD
        background = rounded(BLACK, STROKE, 2)
        minHeight = 0
        minimumHeight = 0
        setPadding(dp(3), 0, dp(3), 0)
    }

    private fun sectionSeparator(text: String) = TextView(this).apply {
        this.text = "────────  $text  ────────"
        textSize = 17f
        setTextColor(BLUE)
        typeface = Typeface.DEFAULT_BOLD
        gravity = Gravity.CENTER
    }

    private fun addDivider(parent: LinearLayout, width: Int, height: Int = 65) {
        parent.addView(View(this).apply { setBackgroundColor(BLUE) }, LinearLayout.LayoutParams(dp(width), dp(height)))
    }

    private fun rounded(fill: Int, stroke: Int, strokeDp: Int): GradientDrawable = GradientDrawable().apply {
        setColor(fill)
        setStroke(dp(strokeDp), stroke)
        cornerRadius = dp(13).toFloat()
    }

    private fun marginParams(top: Int = 0) = LinearLayout.LayoutParams(
        LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT
    ).apply { topMargin = dp(top) }

    private fun dp(value: Int): Int = (value * resources.displayMetrics.density).toInt()

    private fun updateModeButtons() {
        if (!::modeButtons.isInitialized) return
        modeButtons.forEachIndexed { index, button ->
            val selected = index == currentProfile
            button.setTextColor(if (selected) BLACK else BLUE)
            button.background = rounded(if (selected) BLUE else BLACK, STROKE, 2)
        }
    }

    private fun updateBankButtons() {
        if (!::bankButtons.isInitialized) return

        bankButtons.forEachIndexed { index, button ->
            val selected = index == currentBank
            button.setTextColor(if (selected) BLACK else BLUE)
            button.background = rounded(if (selected) BLUE else BLACK, STROKE, 2)
            button.invalidate()
        }
    }

    private fun brightnessLimits(): Pair<Int, Int> {
        val minimum = when (currentBank) {
            0 -> 1
            1 -> bankValues[0] + 1
            else -> bankValues[1] + 1
        }
        val maximum = when (currentBank) {
            0 -> bankValues[1] - 1
            1 -> bankValues[2] - 1
            else -> 100
        }
        return minimum.coerceIn(1, 100) to maximum.coerceIn(minimum.coerceIn(1, 100), 100)
    }

    private fun updateBrightnessControl() {
        if (!::brightnessSeek.isInitialized) return
        val (minimum, maximum) = brightnessLimits()
        val value = bankValues[currentBank].coerceIn(minimum, maximum)
        suppressSeekCallback = true
        brightnessSeek.min = minimum
        brightnessSeek.max = maximum
        brightnessSeek.progress = value
        brightnessValue.text = "$value %"
        suppressSeekCallback = false
    }

    private fun updateBrightnessControlRangeOnly() {
        val (minimum, maximum) = brightnessLimits()
        suppressSeekCallback = true
        brightnessSeek.min = minimum
        brightnessSeek.max = maximum
        brightnessSeek.progress = bankValues[currentBank].coerceIn(minimum, maximum)
        suppressSeekCallback = false
    }

    private fun applyState(line: String) {
        val parts = line.trim().split(',')
        if (parts.size != 6 || parts[0] != "STATE") return
        val profile = parts[1].toIntOrNull() ?: return
        val bank = parts[2].toIntOrNull() ?: return
        val values = parts.drop(3).map { it.toIntOrNull() ?: return }
        if (profile !in 0..3 || bank !in 0..2 || values.any { it !in 1..100 }) return
        currentProfile = profile
        currentBank = bank
        for (i in 0..2) bankValues[i] = values[i]
        runOnUiThread {
            updateModeButtons()
            updateBankButtons()
            updateBrightnessControl()
        }
    }

    private fun sendBrightnessRealtime(value: Int, force: Boolean = false) {
        val link = navLink ?: return
        link.pendingBrightness = "BRIGHT_PREVIEW,$value"
        // Durante el arrastre solo se conserva el último valor pendiente.
        if (force || !link.writeInProgress) writeNextCommand(link)
    }

    // v1.7.1: cada orden va al módulo al que pertenece (por defecto, el Módulo Navegación).
    private fun sendCommand(command: String, target: LtrModulo = LtrModulo.NAV): Boolean {
        val link = linkFor(target)
        if (link == null || link.control == null) {
            setStatus("● Sin conexión con ${target.pestana}")
            return false
        }
        return sendToLink(link, command)
    }

    private fun sendToLink(link: BleLink, command: String): Boolean {
        if (link.gatt == null || link.control == null) return false
        link.queue.addLast(command)
        writeNextCommand(link)
        return true
    }

    private fun writeNextCommand() {
        navLink?.let { writeNextCommand(it) }
    }

    @Suppress("MissingPermission")
    private fun writeNextCommand(link: BleLink) {
        if (link.writeInProgress) return
        val gatt = link.gatt ?: return
        val characteristic = link.control ?: return
        val queuedCommand = link.queue.firstOrNull()
        val command = queuedCommand ?: link.pendingBrightness ?: return
        val payload = command.toByteArray(Charsets.UTF_8)
        val result = try {
            if (Build.VERSION.SDK_INT >= 33) {
                gatt.writeCharacteristic(characteristic, payload, BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT)
            } else {
                @Suppress("DEPRECATION")
                characteristic.writeType = BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT
                @Suppress("DEPRECATION")
                characteristic.value = payload
                @Suppress("DEPRECATION")
                if (gatt.writeCharacteristic(characteristic)) BluetoothGatt.GATT_SUCCESS else BluetoothGatt.GATT_FAILURE
            }
        } catch (_: SecurityException) { BluetoothGatt.GATT_FAILURE }
        if (result == BluetoothGatt.GATT_SUCCESS) {
            if (queuedCommand != null) link.queue.removeFirst()
            else if (link.pendingBrightness == command) link.pendingBrightness = null
            reconnectHandler.removeCallbacks(link.writeRetry)
            link.writeInProgress = true
        } else if (result == 201) {
            // Android indica que el stack GATT aún está ocupado: conservar la orden y reintentar.
            reconnectHandler.removeCallbacks(link.writeRetry)
            reconnectHandler.postDelayed(link.writeRetry, 120L)
        } else {
            setStatus("● Error enviando $command ($result)")
            logError("BLE", "No se pudo iniciar la escritura BLE (${link.name})", "WRITE_START_$result")
        }
    }

    private fun requiredPermissions(): Array<String> = if (Build.VERSION.SDK_INT >= 31) {
        arrayOf(Manifest.permission.BLUETOOTH_SCAN, Manifest.permission.BLUETOOTH_CONNECT)
    } else arrayOf(Manifest.permission.ACCESS_FINE_LOCATION)

    private fun checkPermissionsAndScan(purpose: String = "MANUAL", targetAddress: String? = null) {
        pendingScanPurpose = purpose
        pendingScanTarget = targetAddress
        val missing = requiredPermissions().filter { checkSelfPermission(it) != PackageManager.PERMISSION_GRANTED }
        if (missing.isNotEmpty()) requestPermissions(missing.toTypedArray(), REQUEST_BLE_PERMISSIONS)
        else startScan(purpose, targetAddress)
    }

    override fun onRequestPermissionsResult(requestCode: Int, permissions: Array<out String>, grantResults: IntArray) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults)
        if (requestCode == REQUEST_BLE_PERMISSIONS && grantResults.isNotEmpty() && grantResults.all { it == PackageManager.PERMISSION_GRANTED }) {
            val pendingAddress = pendingSavedConnectAddress
            if (pendingAddress == "*") {
                pendingSavedConnectAddress = null
                connectAllSaved()
            } else if (pendingAddress != null) {
                pendingSavedConnectAddress = null
                connectSavedDevice(pendingAddress)
            } else {
                startScan(pendingScanPurpose, pendingScanTarget)
            }
        } else if (requestCode == REQUEST_BLE_PERMISSIONS) {
            pendingSavedConnectAddress = null
            setStatus("● Permisos Bluetooth denegados")
            logError("PERMISOS", "Permisos Bluetooth denegados", "REQUEST_BLE_PERMISSIONS")
        }
        if (requestCode == REQUEST_GPS_PERMISSIONS) {
            if (grantResults.any { it == PackageManager.PERMISSION_GRANTED }) startGpsIfPermitted()
            else gpsView.text = "Permiso GPS denegado"
        }
    }

    @Suppress("MissingPermission")
    private fun startScan(purpose: String = "MANUAL", targetAddress: String? = null) {
        val adapter = bluetoothAdapter
        if (adapter == null || !adapter.isEnabled) {
            setStatus("● Bluetooth apagado")
            logError("BLE", "Bluetooth apagado o no disponible", "ADAPTER_DISABLED")
            if (purpose == "MANUAL") shortToast("Bluetooth apagado: actívalo para buscar módulos")
            return
        }
        val scanner = adapter.bluetoothLeScanner ?: run {
            setStatus("● Escáner no disponible")
            logError("BLE", "No se pudo obtener el escáner BLE", "SCANNER_NULL")
            return
        }
        stopScanIfNeeded()
        scanPurpose = purpose
        discoveredDevices.clear()
        if (::deviceList.isInitialized) refreshDeviceLists()
        scanning = true
        scanEndsAt = SystemClock.elapsedRealtime() + scanTimeoutSeconds * 1000L
        setStatus("● Buscando módulos LTR...", anyLinkReady())
        val filter = ScanFilter.Builder().setServiceUuid(android.os.ParcelUuid(serviceUuid)).build()
        try {
            scanner.startScan(
                listOf(filter),
                ScanSettings.Builder().setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY).build(),
                scanCallback
            )
        } catch (e: SecurityException) {
            scanning = false
            setStatus("● Sin permiso para escanear")
            logError("BLE", "Excepción al iniciar escaneo", e.message ?: "SECURITY_EXCEPTION")
            return
        } catch (e: Exception) {
            scanning = false
            setStatus("● Error iniciando búsqueda")
            logError("BLE", "No se pudo iniciar el escaneo", e.message ?: "SCAN_START_ERROR")
            return
        }
        reconnectHandler.removeCallbacks(scanTimeoutRunnable)
        reconnectHandler.postDelayed(scanTimeoutRunnable, scanTimeoutSeconds * 1000L)
        updateConnectionButtons()
    }

    private val scanTimeoutRunnable = Runnable {
        val wasScanning = scanning
        if (scanning) stopScanIfNeeded()
        updateConnectionStatus()
        if (::deviceList.isInitialized) refreshDeviceLists()
        if (wasScanning && scanPurpose == "MANUAL") {
            val found = discoveredDevices.keys.count { it !in savedDeviceAddresses() }
            shortToast(if (found == 0) "Búsqueda terminada: no se encontraron módulos nuevos"
                else "Búsqueda terminada: $found módulo(s) nuevo(s)")
        }
    }

    // v1.7.1: la búsqueda solo lista módulos. Los guardados se conectan solos (conexión en espera).
    private val scanCallback = object : ScanCallback() {
        override fun onScanResult(callbackType: Int, result: ScanResult) {
            val device = result.device
            val address = device.address ?: return
            val serviceAdvertised = result.scanRecord?.serviceUuids?.any { it.uuid == serviceUuid } ?: true
            if (!serviceAdvertised) return
            val name = try {
                device.name ?: result.scanRecord?.deviceName ?: "Módulo LTR"
            } catch (_: SecurityException) {
                result.scanRecord?.deviceName ?: "Módulo LTR"
            }
            runOnUiThread {
                val isNew = !discoveredDevices.containsKey(address)
                discoveredDevices[address] = device to name
                if (isNew && ::deviceList.isInitialized) refreshDeviceLists()
                if (scanPurpose == "INITIAL" && !anyLinkReady() && address !in savedDeviceAddresses()) {
                    setStatus("● Módulo LTR encontrado · abre Conexión")
                }
            }
        }

        override fun onScanFailed(errorCode: Int) {
            runOnUiThread {
                scanning = false
                reconnectHandler.removeCallbacks(scanTimeoutRunnable)
                setStatus("● Error de búsqueda $errorCode")
                logError("BLE", "Falló el escaneo BLE", "SCAN_$errorCode")
                if (::deviceList.isInitialized) refreshDeviceLists()
            }
        }
    }

    // v1.8.0: antes de guardar un módulo nuevo se elige su vehículo.
    @Suppress("MissingPermission")
    private fun connectToDevice(device: BluetoothDevice) {
        val name = try { device.name ?: discoveredDevices[device.address]?.second ?: "Módulo LTR" }
            catch (_: SecurityException) { discoveredDevices[device.address]?.second ?: "Módulo LTR" }
        val type = moduleTypeFromName(name)
        val vehicles = loadVehicles()
        val only = vehicles.singleOrNull()
        if (only != null && (type == null || vehicleAddresses(only.id).none { savedModuleType(it) == type })) {
            saveIntoVehicle(device, only.id, type)
            return
        }
        showVehicleChooser("¿De qué vehículo es el ${type?.pestana ?: name} ${moduleCode(device.address)}?", type, null) { vehicleId ->
            saveIntoVehicle(device, vehicleId, type)
        }
    }

    // Guarda un módulo encontrado en la búsqueda y lo conecta (sin desconectar los demás).
    @Suppress("MissingPermission")
    private fun saveAndConnect(device: BluetoothDevice, vehicleId: String) {
        val name = try { device.name ?: discoveredDevices[device.address]?.second ?: "Módulo LTR" }
            catch (_: SecurityException) { discoveredDevices[device.address]?.second ?: "Módulo LTR" }
        blePrefs.edit().putString("device_vehicle_${device.address}", vehicleId).apply()
        saveKnownDevice(device.address, name, setPrimary = false)
        stopScanIfNeeded()
        links[device.address]?.manualDisconnect = false
        connectAddress(device.address, device)
        if (::deviceList.isInitialized) refreshDeviceLists()
    }

    private fun hasConnectPermission(): Boolean =
        Build.VERSION.SDK_INT < 31 || checkSelfPermission(Manifest.permission.BLUETOOTH_CONNECT) == PackageManager.PERMISSION_GRANTED

    // Conexión directa (rápida, con tiempo máximo) o en espera (auto = true: Android la completa
    // sola cuando el módulo vuelve a anunciarse, sin límite de tiempo y sin escanear).
    @Suppress("MissingPermission")
    private fun connectAddress(address: String, knownDevice: BluetoothDevice? = null, auto: Boolean = false) {
        if (!hasConnectPermission()) {
            pendingSavedConnectAddress = address
            requestPermissions(arrayOf(Manifest.permission.BLUETOOTH_CONNECT), REQUEST_BLE_PERMISSIONS)
            return
        }
        val adapter = bluetoothAdapter
        if (adapter == null || !adapter.isEnabled) {
            setStatus("● Bluetooth apagado")
            return
        }
        val link = links.getOrPut(address) { BleLink(address) }
        if (link.connected) return
        if (link.gatt != null && !link.waitingAuto) return // ya hay una conexión directa en curso
        if (link.gatt != null) closeLinkGatt(link)          // pasar de espera a conexión directa
        val device = knownDevice ?: try { adapter.getRemoteDevice(address) } catch (_: Exception) { null }
        if (device == null) {
            logError("BLE", "No se pudo recuperar el módulo guardado", address)
            return
        }
        link.manualDisconnect = false
        link.waitingAuto = auto
        link.module = null
        link.gatt = try {
            if (Build.VERSION.SDK_INT >= 23) device.connectGatt(this, auto, gattCallback, BluetoothDevice.TRANSPORT_LE)
            else device.connectGatt(this, auto, gattCallback)
        } catch (e: SecurityException) {
            logError("BLE", "Sin permiso para conectar", e.message ?: address)
            null
        }
        reconnectHandler.removeCallbacks(link.connectTimeout)
        if (!auto && link.gatt != null) reconnectHandler.postDelayed(link.connectTimeout, scanTimeoutSeconds * 1000L)
        updateConnectionStatus()
    }

    @Suppress("MissingPermission")
    private fun closeLinkGatt(link: BleLink) {
        reconnectHandler.removeCallbacks(link.connectTimeout)
        reconnectHandler.removeCallbacks(link.writeRetry)
        try { link.gatt?.close() } catch (_: Exception) {}
        link.gatt = null
        link.data = null
        link.control = null
        link.state = null
        link.connected = false
        link.ready = false
        link.waitingAuto = false
        link.queue.clear()
        link.writeInProgress = false
        link.pendingBrightness = null
        link.pendingNotifications.clear()
    }

    // Cierra el enlace y, si ya estaba identificado, retira su pestaña y su página.
    private fun dropLink(link: BleLink) {
        val wasActive = isActiveLink(link)
        val lost = link.module.takeIf { link.ready && wasActive }
        closeLinkGatt(link)
        link.module = null
        if (lost != null) onModuleLost(lost)
        checkVehicleAfterLoss()
    }

    private fun onConnectTimeout(link: BleLink) {
        if (link.ready || link.waitingAuto) return
        logError("BLE", "La conexión con ${link.name} no terminó a tiempo", "CONNECT_TIMEOUT")
        dropLink(link)
        startWaitingReconnect(link)
        updateConnectionStatus()
    }

    // Deja el módulo «en espera» para que vuelva solo (por ejemplo, el Control al dar el contacto).
    private fun startWaitingReconnect(link: BleLink) {
        if (!autoReconnectEnabled || link.manualDisconnect || isFinishing || isDestroyed) return
        if (link.address !in savedDeviceAddresses() || link.gatt != null) return
        connectAddress(link.address, auto = true)
    }

    private fun ensureReconnects() {
        if (!autoReconnectEnabled || !hasConnectPermission()) return
        links.values.filter { it.gatt == null && !it.manualDisconnect }.forEach { startWaitingReconnect(it) }
    }

    private fun connectAllSaved() {
        if (!hasConnectPermission()) {
            pendingSavedConnectAddress = "*"
            requestPermissions(arrayOf(Manifest.permission.BLUETOOTH_CONNECT), REQUEST_BLE_PERMISSIONS)
            return
        }
        if (bluetoothAdapter?.isEnabled != true) { shortToast("Bluetooth apagado: actívalo para conectar"); return }
        val saved = savedDeviceAddresses()
        if (saved.isNotEmpty() && saved.all { links[it]?.ready == true }) {
            shortToast("Todos los módulos guardados ya están conectados")
            return
        }
        // Escalonado: varias conexiones a la vez saturan algunos teléfonos.
        saved.filter { links[it]?.ready != true }.forEachIndexed { index, address ->
            links.getOrPut(address) { BleLink(address) }.manualDisconnect = false
            connectAllQueued++
            reconnectHandler.postDelayed({
                connectAllQueued = (connectAllQueued - 1).coerceAtLeast(0)
                connectAddress(address)
                updateConnectionButtons()
            }, index * 700L)
        }
        updateConnectionButtons()
    }

    @Suppress("MissingPermission")
    private fun disconnectLink(link: BleLink) {
        link.manualDisconnect = true
        try { link.gatt?.disconnect() } catch (_: Exception) {}
        dropLink(link)
        updateConnectionStatus()
    }

    private fun disconnect() {
        links.values.toList().forEach { disconnectLink(it) }
    }

    @Suppress("MissingPermission")
    private fun stopScanIfNeeded() {
        if (!scanning) return
        try { bluetoothAdapter?.bluetoothLeScanner?.stopScan(scanCallback) } catch (_: Exception) {}
        scanning = false
        reconnectHandler.removeCallbacks(scanTimeoutRunnable)
    }

    private fun linkStateText(link: BleLink?): Pair<String, Int> = when {
        link == null || (link.gatt == null && link.manualDisconnect) -> "Desconectado" to GRIS
        link.ready && !isActiveLink(link) -> "Cerca · en pausa (otro vehículo activo)" to DEV_ORANGE
        link.ready -> "Conectado" to GREEN
        link.connected -> "Conectando…" to BLUE
        link.waitingAuto -> "En espera · se conectará al encenderse" to DEV_ORANGE
        link.gatt != null -> "Conectando…" to BLUE
        else -> "Desconectado" to GRIS
    }

    private fun updateConnectionStatus() {
        val modules = connectedModules()
        val connecting = links.values.any { it.gatt != null && !it.ready && !it.waitingAuto }
        val waiting = links.values.any { it.waitingAuto }
        val vehicleName = activeVehicle()?.nombre?.takeIf { loadVehicles().size > 1 }
        val text = when {
            modules.isNotEmpty() && vehicleName != null -> "● $vehicleName\n" + moduleOrder().filter { it in modules }.joinToString(" · ") { it.nombreCorto }
            modules.isNotEmpty() -> "● " + moduleOrder().filter { it in modules }.joinToString(" · ") { it.nombreCorto }
            connecting -> "● Conectando..."
            waiting -> "● Esperando módulos"
            else -> "● Sin conexión"
        }
        if (::statusView.isInitialized) setStatus(text, modules.isNotEmpty())
        updateVehicleNotice()
        if (::deviceList.isInitialized && menuExpanded && selectedSettingsPage == "Conexión") refreshDeviceLists()
    }

    private fun startGpsIfPermitted() {
        if (!showGpsEnabled) {
            if (::gpsCard.isInitialized) gpsCard.visibility = View.GONE
            try { locationListener?.let { locationManager?.removeUpdates(it) } } catch (_: Exception) {}
            return
        }
        if (::gpsCard.isInitialized) gpsCard.visibility = View.VISIBLE
        val fine = checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION) == PackageManager.PERMISSION_GRANTED
        val coarse = checkSelfPermission(Manifest.permission.ACCESS_COARSE_LOCATION) == PackageManager.PERMISSION_GRANTED
        if (!fine && !coarse) {
            latitudeValueView.text = "—"
            longitudeValueView.text = "—"
            requestPermissions(
                arrayOf(Manifest.permission.ACCESS_FINE_LOCATION, Manifest.permission.ACCESS_COARSE_LOCATION),
                REQUEST_GPS_PERMISSIONS
            )
            gpsView.text = "Permiso de ubicación pendiente"
            return
        }

        try {
            latitudeValueView.text = "—"
            longitudeValueView.text = "—"
            locationManager = getSystemService(Context.LOCATION_SERVICE) as LocationManager
            val manager = locationManager ?: return

            // Con permiso aproximado no se solicita GPS_PROVIDER: Android exige ubicación precisa.
            val providers = mutableListOf<String>()
            if (fine) providers.add(LocationManager.GPS_PROVIDER)
            if (fine || coarse) providers.add(LocationManager.NETWORK_PROVIDER)

            // Evita registrar dos listeners si se vuelve a entrar en la actividad.
            locationListener?.let { manager.removeUpdates(it) }

            val listener = object : LocationListener {
                override fun onLocationChanged(location: Location) = showGpsLocation(location)
            }
            locationListener = listener

            var providerAvailable = false
            for (provider in providers) {
                if (manager.isProviderEnabled(provider)) {
                    providerAvailable = true
                    manager.getLastKnownLocation(provider)?.let { showGpsLocation(it) }
                    manager.requestLocationUpdates(provider, 2000L, 1f, listener, Looper.getMainLooper())
                }
            }

            if (!providerAvailable) {
                gpsView.text = "Activa ubicación en el móvil"
            } else {
                gpsView.text = "Buscando posición..."
            }
        } catch (_: SecurityException) {
            gpsView.text = "Permiso de ubicación insuficiente"
        } catch (_: Exception) {
            gpsView.text = "Servicio de ubicación no disponible"
        }
    }

    override fun onResume() {
        super.onResume()
        appInForeground = true
        applyKeepScreenOn()
        ensureReconnects()
        if (latestTelemetry.size < 9) {
            inclineLongitudinalView.text = "—"
            inclineLateralView.text = "—"
        }
        if (showGpsEnabled) startGpsIfPermitted()
    }

    override fun onPause() {
        appInForeground = false
        try { locationListener?.let { locationManager?.removeUpdates(it) } } catch (_: Exception) {}
        super.onPause()
    }

    private fun showGpsLocation(location: Location) {
        lastLocation = location
        runOnUiThread {
            latitudeValueView.text = String.format(java.util.Locale.US, "%.6f°", location.latitude)
            longitudeValueView.text = String.format(java.util.Locale.US, "%.6f°", location.longitude)
            gpsView.text = String.format(java.util.Locale.US, "Precisión: %.0f m", location.accuracy)
        }
    }

    // v1.7.1: un único callback para todos los módulos; cada evento se asigna a su enlace por el objeto gatt.
    // Todo el estado de los enlaces se toca en el hilo principal.
    private val gattCallback = object : BluetoothGattCallback() {
        @Suppress("MissingPermission")
        override fun onConnectionStateChange(gatt: BluetoothGatt, statusCode: Int, newState: Int) {
            runOnUiThread {
                val link = linkForGatt(gatt)
                if (link == null) {
                    try { gatt.close() } catch (_: Exception) {}
                    return@runOnUiThread
                }
                if (statusCode == BluetoothGatt.GATT_SUCCESS && newState == BluetoothProfile.STATE_CONNECTED) {
                    link.connected = true
                    link.waitingAuto = false
                    // El tiempo máximo sigue corriendo hasta que el enlace esté listo.
                    reconnectHandler.removeCallbacks(link.connectTimeout)
                    reconnectHandler.postDelayed(link.connectTimeout, 15000L)
                    updateConnectionStatus()
                    try { gatt.discoverServices() } catch (_: SecurityException) {}
                    return@runOnUiThread
                }
                if (newState == BluetoothProfile.STATE_CONNECTED) return@runOnUiThread
                // Error o desconexión.
                if (statusCode != BluetoothGatt.GATT_SUCCESS) {
                    if (!link.waitingAuto) logError("BLE", "Error de conexión GATT con ${link.name}", "GATT_$statusCode")
                } else if (!link.manualDisconnect) {
                    logError("BLE", "Se perdió la conexión con ${link.name}", "GATT_DISCONNECTED")
                }
                val wasWaiting = link.waitingAuto
                dropLink(link)
                if (!link.manualDisconnect) {
                    reconnectHandler.postDelayed({ startWaitingReconnect(link) }, if (wasWaiting) 5000L else 600L)
                }
                updateConnectionStatus()
            }
        }

        override fun onServicesDiscovered(gatt: BluetoothGatt, statusCode: Int) {
            runOnUiThread {
                val link = linkForGatt(gatt) ?: return@runOnUiThread
                if (statusCode != BluetoothGatt.GATT_SUCCESS) {
                    logError("BLE", "No se pudieron descubrir los servicios GATT (${link.name})", "DISCOVERY_$statusCode")
                    disconnectAndRetry(link)
                    return@runOnUiThread
                }
                val service = gatt.getService(serviceUuid)
                link.data = service?.getCharacteristic(dataUuid)
                link.control = service?.getCharacteristic(controlUuid)
                link.state = service?.getCharacteristic(stateUuid)
                if (service == null || link.data == null || link.control == null || link.state == null) {
                    logError("BLE", "Faltan características requeridas del servicio LTR (${link.name})", "GATT_CHARACTERISTICS_MISSING")
                    disconnectAndRetry(link)
                    return@runOnUiThread
                }
                link.pendingNotifications.clear()
                link.pendingNotifications.add(link.data!!)
                link.pendingNotifications.add(link.state!!)
                // Las tramas MAGRAW superan los 20 bytes del MTU BLE por defecto.
                // Solicitar 100 bytes antes de habilitar las notificaciones.
                val mtuRequested = try { gatt.requestMtu(100) } catch (_: SecurityException) { false }
                if (mtuRequested) return@runOnUiThread
                link.mtu = 23
                enableNextNotification(link)
            }
        }

        override fun onMtuChanged(gatt: BluetoothGatt, mtu: Int, statusCode: Int) {
            runOnUiThread {
                val link = linkForGatt(gatt) ?: return@runOnUiThread
                link.mtu = if (statusCode == BluetoothGatt.GATT_SUCCESS) mtu else 23
                enableNextNotification(link)
            }
        }

        override fun onDescriptorWrite(gatt: BluetoothGatt, descriptor: BluetoothGattDescriptor, statusCode: Int) {
            runOnUiThread {
                val link = linkForGatt(gatt) ?: return@runOnUiThread
                if (descriptor.uuid == CCCD_UUID && statusCode == BluetoothGatt.GATT_SUCCESS) enableNextNotification(link)
                else {
                    logError("BLE", "Error configurando notificaciones (${link.name})", "CCCD_$statusCode")
                    disconnectAndRetry(link)
                }
            }
        }

        override fun onCharacteristicWrite(gatt: BluetoothGatt, characteristic: BluetoothGattCharacteristic, status: Int) {
            if (characteristic.uuid != controlUuid) return
            runOnUiThread {
                val link = linkForGatt(gatt) ?: return@runOnUiThread
                link.writeInProgress = false
                if (status != BluetoothGatt.GATT_SUCCESS) {
                    setStatus("● Error confirmando orden BLE")
                    logError("BLE", "La escritura BLE no fue confirmada (${link.name})", "WRITE_$status")
                }
                writeNextCommand(link)
            }
        }

        override fun onCharacteristicChanged(gatt: BluetoothGatt, characteristic: BluetoothGattCharacteristic) {
            @Suppress("DEPRECATION")
            processCharacteristic(gatt, characteristic.uuid, characteristic.value ?: return)
        }
        override fun onCharacteristicChanged(gatt: BluetoothGatt, characteristic: BluetoothGattCharacteristic, value: ByteArray) {
            processCharacteristic(gatt, characteristic.uuid, value)
        }
        override fun onCharacteristicRead(gatt: BluetoothGatt, characteristic: BluetoothGattCharacteristic, statusCode: Int) {
            @Suppress("DEPRECATION")
            if (statusCode == BluetoothGatt.GATT_SUCCESS) processCharacteristic(gatt, characteristic.uuid, characteristic.value ?: return)
        }
        override fun onCharacteristicRead(gatt: BluetoothGatt, characteristic: BluetoothGattCharacteristic, value: ByteArray, statusCode: Int) {
            if (statusCode == BluetoothGatt.GATT_SUCCESS) processCharacteristic(gatt, characteristic.uuid, value)
        }
    }

    @Suppress("MissingPermission")
    private fun disconnectAndRetry(link: BleLink) {
        try { link.gatt?.disconnect() } catch (_: Exception) {}
        dropLink(link)
        reconnectHandler.postDelayed({ startWaitingReconnect(link) }, 2000L)
        updateConnectionStatus()
    }

    @Suppress("MissingPermission")
    private fun enableNextNotification(link: BleLink) {
        val gatt = link.gatt ?: return
        if (link.pendingNotifications.isEmpty()) {
            link.ready = true
            hasConnectedThisSession = true
            reconnectHandler.removeCallbacks(link.connectTimeout)
            // El módulo responde a GET con MODULE,... y así se sabe qué módulo es.
            sendToLink(link, "GET")
            sendToLink(link, "GET_CONFIG")
            sendToLink(link, "LIGHTCFG_GET")
            updateConnectionStatus()
            return
        }
        val characteristic = link.pendingNotifications.removeAt(0)
        try {
            if (!gatt.setCharacteristicNotification(characteristic, true)) {
                logError("BLE", "No se pudo activar notificación (${link.name})", characteristic.uuid.toString())
                disconnectAndRetry(link)
                return
            }
            val descriptor = characteristic.getDescriptor(CCCD_UUID)
            if (descriptor == null) {
                logError("BLE", "Falta descriptor de notificación (${link.name})", characteristic.uuid.toString())
                disconnectAndRetry(link)
                return
            }
            val result = if (Build.VERSION.SDK_INT >= 33) {
                gatt.writeDescriptor(descriptor, BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE)
            } else {
                @Suppress("DEPRECATION")
                descriptor.value = BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE
                @Suppress("DEPRECATION")
                if (gatt.writeDescriptor(descriptor)) BluetoothGatt.GATT_SUCCESS else BluetoothGatt.GATT_FAILURE
            }
            if (result != BluetoothGatt.GATT_SUCCESS) {
                logError("BLE", "Falló la configuración de notificaciones (${link.name})", "CCCD_$result")
                disconnectAndRetry(link)
            }
        } catch (_: SecurityException) {
            disconnectAndRetry(link)
        }
    }

    private fun processCharacteristic(gatt: BluetoothGatt, uuid: UUID, bytes: ByteArray) {
        val raw = bytes.toString(Charsets.UTF_8).trim('\u0000', '\r', '\n', ' ')
        // La identificación se procesa en cualquier característica por tolerancia
        // a la ruta BLE utilizada por el firmware para devolver MODULE.
        if (raw.startsWith("MODULE,")) {
            runOnUiThread { linkForGatt(gatt)?.let { applyModuleIdentification(it, raw) } }
            return
        }
        // v1.8.0: un módulo de otro vehículo queda en pausa; sus datos no se mezclan con los del activo.
        val source = linkForGatt(gatt)
        if (source != null && !isActiveLink(source)) return
        when (uuid) {
            stateUuid -> {
                when {
                    raw.startsWith("MAGRAW,") -> applyMagDiagnosticState(raw)
                    raw.startsWith("MAGCAL,") -> applyCalibrationState(raw)
                    raw.startsWith("CFG,CTRL_") -> applyControlConfig(raw)
                    raw.startsWith("ALARM,") -> applyControlAlarm(raw)
                    raw.startsWith("ERROR,CTRL") -> runOnUiThread {
                        Toast.makeText(this, "El Módulo Control rechazó la configuración", Toast.LENGTH_SHORT).show()
                        updateControlViews()
                    }
                    raw.startsWith("CFG,") -> applyConfigurationState(raw)
                    raw.startsWith("ERROR,LDR") -> runOnUiThread { ldrError = "El módulo rechazó la configuración del LDR"; updateLdrViews() }
                    raw.startsWith("LIGHTSTATE,") -> {
                        Log.d("LTR_LIGHTS_RX", raw)
                        applyCourtesyLightsState(raw)
                    }
                    raw.startsWith("LIGHTREMAIN,") -> {
                        Log.d("LTR_LIGHTS_RX", raw)
                        applyCourtesyLightsRemaining(raw)
                    }
                    raw.startsWith("LIGHTCFG,") -> {
                        Log.d("LTR_LIGHTS_RX", raw)
                        applyCourtesyLightsConfig(raw)
                    }
                    else -> applyState(raw)
                }
            }
            dataUuid -> showTelemetry(raw)
        }
    }

    // Se llama en el hilo principal.
    private fun applyModuleIdentification(link: BleLink, raw: String) {
        val id = raw.trim().removeSuffix("\u0000")
        val module = LtrModulo.values().firstOrNull { it.idBle == id }
        if (module == null) {
            logError("BLE", "Módulo LTR no reconocido por esta versión de la app", id.take(60))
            return
        }
        if (link.module == module) return
        val alreadyConnected = moduleConnected(module)
        link.module = module
        blePrefs.edit().putString("device_module_${link.address}", module.name).apply()
        // v1.8.0: el primer módulo que aparece define con qué vehículo se está.
        val vehicleId = vehicleIdOf(link.address)
        if (vehicleId != null && vehicleId != activeVehicleId) {
            val inGrace = SystemClock.elapsedRealtime() < vehicleSwitchGraceUntil
            if (!activeVehicleHasReadyLink() && !inGrace) setActiveVehicle(vehicleId, auto = true)
            else updateConnectionStatus()
            return
        }
        if (module == LtrModulo.NAV) {
            magDiagnosticMtu = link.mtu
            magDiagnosticMtuOk = link.mtu >= 80
            updateMagDiagnosticStatus()
        }
        if (!alreadyConnected) onModuleDetected(module)
        updateConnectionStatus()
    }

    private fun onModuleDetected(module: LtrModulo) {
        rememberModuleInOrder(module)
        if (module == LtrModulo.CTRL) updateControlViews()
        refreshModuleTabs()
        applyNavigationModuleDisplay()
        if (menuExpanded) showSettingsOverlay(selectedSettingsPage)
    }

    private fun onModuleLost(module: LtrModulo) {
        if (moduleConnected(module)) return // otro enlace sigue dando ese módulo
        when (module) {
            LtrModulo.NAV -> {
                resetTelemetryDisplay()
                resetCourtesyLightsDisplay()
                magDiagnosticActive = false
                updateMagDiagnosticStatus("Conexión perdida · captura detenida")
            }
            LtrModulo.CTRL -> resetControlData()
            else -> Unit
        }
        refreshModuleTabs()
        applyNavigationModuleDisplay()
        if (menuExpanded && !pageVisible(selectedSettingsPage)) showSettingsOverlay("Conexión")
    }

    // v1.6.2: cambia entre vista desarrollador y vista usuario (solo versión de desarrollo).
    private fun setDevView(enabled: Boolean) {
        if (!BuildConfig.DEV_BUILD || enabled == devViewEnabled) return
        devViewEnabled = enabled
        settingsPrefs.edit().putBoolean("dev_view", enabled).apply()
        updateDevModeBadge()
        refreshModuleTabs()
        applyNavigationModuleDisplay()
        if (!pageVisible(selectedSettingsPage)) {
            selectedSettingsPage = "Conexión"
            menuExpanded = false
            setSettingsOverlayVisibility(false)
        }
        if (menuExpanded) showSettingsOverlay(selectedSettingsPage)
    }

    private fun updateDevModeBadge() {
        devModeBadge?.apply {
            text = if (devViewEnabled) "MODO DESARROLLO ⇄" else "VISTA USUARIO ⇄"
            setTextColor(if (devViewEnabled) DEV_ORANGE else GRIS)
            background = rounded(BLACK, if (devViewEnabled) DEV_ORANGE else STROKE, 1)
        }
    }

    private fun applyNavigationModuleDisplay() {
        // v1.7.1: cada módulo detectado tiene su página; sin ninguno, panel "Ningún módulo conectado".
        val visible = navigationModuleVisible()
        if (::navigationModulePlaceholder.isInitialized) navigationModulePlaceholder.visibility = View.GONE
        if (::navigationModuleDataContainer.isInitialized) {
            navigationModuleDataContainer.visibility = if (visible) View.VISIBLE else View.GONE
        }
        if (::offlinePanel.isInitialized) offlinePanel.visibility = View.VISIBLE
        if (::dashboardFunctionalContainer.isInitialized) dashboardFunctionalContainer.visibility = View.VISIBLE
        refreshPages()
        val anyPage = pageModules.isNotEmpty()
        if (::dashboardRoot.isInitialized) dashboardRoot.setBackgroundResource(if (anyPage) android.R.color.black else R.drawable.offline_decor)
    }

    private fun resetTelemetryDisplay() {
        latestTelemetry = emptyList()
        telemetryOutside.text = "—.-°"
        humidityOutside.text = "💧 —%"
        telemetryInside.text = "—.-°"
        humidityInside.text = "💧 —%"
        headingView.text = "—"
        headingLeftView.text = "—"
        headingRightView.text = "—"
        altitudeView.text = "— m"
        inclineLongitudinalView.text = "—"
        inclineLateralView.text = "—"
        latitudeValueView.text = "—"
        longitudeValueView.text = "—"
        gpsView.text = "Sin datos GPS"
        pressureValueView.text = "— hPa"
    }

    private fun resetCourtesyLightsDisplay() {
        courtesyStateKnown = false
        courtesyRemainingKnown = false
        courtesyConfigKnown = false
        for (i in 0..3) {
            courtesyOnValues[i] = false
            courtesyRemainingMs[i] = 0L
            courtesyPercentValues[i] = 0
            if (i < courtesyStateViews.size) {
                courtesyStateViews[i].text = "--"
                courtesyStateViews[i].setTextColor(GRIS)
            }
            if (i < courtesyBulbViews.size) {
                courtesyBulbViews[i].setColorFilter(0xFF808080.toInt())
                courtesyBulbViews[i].contentDescription = "Estado desconocido"
            }
            if (i < courtesyPercentViews.size) courtesyPercentViews[i].text = "—%"
        }
    }

    private fun applyCourtesyLightsState(raw: String) {
        val parts = raw.split(',')
        if (parts.size != 9 || parts[0] != "LIGHTSTATE") return
        val states = BooleanArray(4)
        for (i in 0..3) {
            val stateValue = parts[1 + i * 2].toIntOrNull() ?: return
            if (stateValue !in 0..1) return
            states[i] = stateValue == 1
            // Los campos de porcentaje de LIGHTSTATE representan PWM de salida/fade,
            // no el brillo configurado que debe mostrar la tarjeta.
            if (parts[2 + i * 2].toIntOrNull()?.let { it in 0..100 } != true) return
        }
        runOnUiThread {
            courtesyStateKnown = true
            for (i in 0..3) {
                courtesyOnValues[i] = states[i]
                if (i < courtesyStateViews.size) {
                    courtesyStateViews[i].text = if (states[i] && courtesyRemainingKnown && courtesyRemainingMs[i] > 0L) formatCourtesyRemaining(courtesyRemainingMs[i]) else "--"
                    courtesyStateViews[i].setTextColor(if (states[i]) BLUE else GRIS)
                }
                if (i < courtesyBulbViews.size) {
                    courtesyBulbViews[i].setColorFilter(if (states[i]) Color.YELLOW else GRIS)
                    courtesyBulbViews[i].contentDescription = if (states[i]) "Luz encendida" else "Luz apagada"
                }
            }
        }
    }

    private fun applyCourtesyLightsRemaining(raw: String) {
        val parts = raw.split(',')
        if (parts.size != 5 || parts[0] != "LIGHTREMAIN") return
        val values = (1..4).map { parts[it].toLongOrNull()?.coerceAtLeast(0L) ?: return }

        runOnUiThread {
            courtesyRemainingKnown = true
            for (i in 0..3) {
                courtesyRemainingMs[i] = values[i]
                if (i < courtesyStateViews.size) {
                    courtesyStateViews[i].text = if (courtesyOnValues[i] && values[i] > 0L) formatCourtesyRemaining(values[i]) else "--"
                    courtesyStateViews[i].setTextColor(if (courtesyOnValues[i]) BLUE else GRIS)
                }
            }
        }
    }

    private fun formatCourtesyRemaining(ms: Long): String {
        if (ms <= 0L) return "--"
        val totalSeconds = (ms + 999L) / 1000L
        val minutes = totalSeconds / 60L
        val seconds = totalSeconds % 60L
        return if (minutes > 0L) "${minutes} min ${seconds} s" else "${seconds} s"
    }

    private fun applyCourtesyLightsConfig(raw: String) {
        val parts = raw.split(',')
        if (parts.size < 5 || parts[0] != "LIGHTCFG") return
        val values = (1..4).map { parts[it].toIntOrNull()?.coerceIn(1, 100) ?: return }
        if (parts.size >= 13) {
            val timing = (5..12).map { parts[it].toLongOrNull()?.coerceIn(0L, 600000L)?.toInt() ?: return }
            runOnUiThread {
                lightingConfigKnown = true
                val mapped = listOf(timing[0], timing[1], timing[2], timing[3], timing[5], timing[4], timing[6], timing[7])
                mapped.forEachIndexed { idx, v -> lightingTimeValues[idx] = v.coerceIn(0, lightingRanges[idx]) }
                updateLightingViews()
            }
        }
        runOnUiThread {
            courtesyConfigKnown = true
            for (i in 0..3) {
                courtesyPercentValues[i] = values[i]
                if (i < courtesyPercentViews.size) courtesyPercentViews[i].text = "${values[i]}%"
            }
            if (courtesyPopupIndex != null) {
                val idx = courtesyPopupIndex!!
                if (idx in 0..3) {
                    val v = values[idx]
                    courtesyPopupSeek?.let { seek ->
                        if (seek.progress != v - 1) seek.progress = v - 1
                    }
                    courtesyPopupValue?.text = "$v %"
                    courtesyPopupCurrent?.text = "$v %"
                }
            }
        }
    }

    private fun showCourtesyLightSlider(index: Int, label: String) {
        val panel = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(16), dp(14), dp(16), dp(12))
            background = rounded(DARK, STROKE, 2)
        }
        val header = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER_VERTICAL }
        val titleText = valueText(label, 14f, BLUE)
        val valueLabel = TextView(this).apply {
            text = "${courtesyPercentValues[index].takeIf { it in 1..100 } ?: 50} %"; textSize = 16f; gravity = Gravity.CENTER
            setTextColor(BLUE); setTypeface(null, Typeface.BOLD)
            background = rounded(BLACK, STROKE, 1); setPadding(dp(12), dp(5), dp(12), dp(5))
        }
        header.addView(titleText, LinearLayout.LayoutParams(0, dp(36), 1f))
        header.addView(valueLabel)
        val seek = SeekBar(this).apply {
            max = 99; progress = (courtesyPercentValues[index].takeIf { it in 1..100 } ?: 50) - 1
            progressTintList = android.content.res.ColorStateList.valueOf(BLUE)
            thumbTintList = android.content.res.ColorStateList.valueOf(BLUE)
            background = null
        }
        panel.addView(header)
        panel.addView(seek, LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, dp(44)))
        val currentValueLabel = valueText("${courtesyPercentValues[index].takeIf { it in 1..100 } ?: 50} %", 12f, BLUE).apply { gravity = Gravity.START }
        courtesyPopupIndex = index
        courtesyPopupSeek = seek
        courtesyPopupValue = valueLabel
        courtesyPopupCurrent = currentValueLabel
        panel.addView(currentValueLabel, LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, dp(18)))
        var lastSendAt = 0L
        seek.setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
            override fun onProgressChanged(bar: SeekBar?, progress: Int, fromUser: Boolean) {
                if (!fromUser) return
                val value = progress + 1
                valueLabel.text = "$value %"
                currentValueLabel.text = "$value %"
                if (index < courtesyPercentViews.size) courtesyPercentViews[index].text = "$value%"
                courtesyPercentValues[index] = value
                val now = SystemClock.elapsedRealtime()
                if (now - lastSendAt >= 140L) {
                    lastSendAt = now
                    // Elimina valores pendientes antiguos de este mismo canal para evitar acumulación BLE.
                    commandQueue.removeIf { it.startsWith("LIGHT_PWM${index + 1},") }
                    sendCommand("LIGHT_PWM${index + 1},$value")
                }
            }
            override fun onStartTrackingTouch(bar: SeekBar?) = Unit
            override fun onStopTrackingTouch(bar: SeekBar?) {
                val value = ((bar?.progress ?: (courtesyPercentValues[index] - 1)) + 1).coerceIn(1, 100)
                valueLabel.text = "$value %"
                currentValueLabel.text = "$value %"
                if (index < courtesyPercentViews.size) courtesyPercentViews[index].text = "$value%"
                courtesyPercentValues[index] = value
                commandQueue.removeIf { it.startsWith("LIGHT_PWM${index + 1},") }
                sendCommand("LIGHT_PWM${index + 1},$value")
            }
        })
        val dialog = AlertDialog.Builder(this).setView(panel).create()
        dialog.show()
        dialog.window?.setBackgroundDrawableResource(android.R.color.transparent)
        dialog.setOnDismissListener {
            if (courtesyPopupIndex == index) {
                courtesyPopupIndex = null
                courtesyPopupSeek = null
                courtesyPopupValue = null
                courtesyPopupCurrent = null
            }
        }
    }

    private fun applyMagDiagnosticState(raw: String) {
        when (raw.trim()) {
            "MAGRAW,ON" -> magDiagnosticActive = true
            "MAGRAW,OFF" -> magDiagnosticActive = false
            else -> return
        }
        runOnUiThread { updateMagDiagnosticStatus() }
    }

    private fun startMagDiagnosticCapture() {
        if (connectedGatt == null) {
            setStatus("● Conecta la consola antes de iniciar la captura")
            return
        }
        if (!magDiagnosticMtuOk) {
            setStatus("● BLE MTU insuficiente ($magDiagnosticMtu). Vuelve a conectar la consola.")
            return
        }
        synchronized(magDiagnosticSamples) { magDiagnosticSamples.clear() }
        magDiagnosticActive = false
        updateMagDiagnosticStatus("Solicitando inicio de captura…")
        sendCommand("MAGRAW_START")
    }

    private fun stopMagDiagnosticCapture() {
        if (connectedGatt == null) {
            magDiagnosticActive = false
            updateMagDiagnosticStatus("Sin conexión; captura detenida")
            return
        }
        sendCommand("MAGRAW_STOP")
        updateMagDiagnosticStatus("Solicitando detener captura…")
    }

    private fun updateMagDiagnosticStatus(message: String? = null) {
        if (!::magDiagnosticStatusView.isInitialized) return
        val count = synchronized(magDiagnosticSamples) { magDiagnosticSamples.size }
        magDiagnosticStatusView.text = message ?: "${if (magDiagnosticActive) "CAPTURANDO" else "En espera"} · $count muestras · MTU $magDiagnosticMtu"
    }

    private fun recordMagDiagnosticSample(raw: String) {
        val values = raw.split(',')
        if (values.size != 8 || values[0] != "MAGRAW") return
        if (values.drop(1).any { it.toLongOrNull() == null && it.toFloatOrNull() == null }) return
        val row = "${SystemClock.elapsedRealtime()},${values.drop(1).joinToString(",")}"
        synchronized(magDiagnosticSamples) { magDiagnosticSamples.add(row) }
        magDiagnosticActive = true
        runOnUiThread { updateMagDiagnosticStatus() }
    }

    private fun exportMagDiagnosticCsv() {
        val count = synchronized(magDiagnosticSamples) { magDiagnosticSamples.size }
        if (count == 0) {
            setStatus("● Todavía no hay muestras para guardar")
            return
        }
        val intent = Intent(Intent.ACTION_CREATE_DOCUMENT).apply {
            addCategory(Intent.CATEGORY_OPENABLE)
            type = "text/csv"
            putExtra(Intent.EXTRA_TITLE, "LSM303_diagnostico_magnetico.csv")
        }
        startActivityForResult(intent, REQUEST_SAVE_MAG_CSV)
    }

    private fun showTelemetry(raw: String) {
        // v1.7.0: telemetría del Módulo Control (no es la trama de 9 campos de NAV).
        if (raw.startsWith("CTRL,")) {
            applyControlTelemetry(raw)
            return
        }
        if (raw.startsWith("MAGRAW,")) {
            recordMagDiagnosticSample(raw)
            return
        }
        val values = raw.split(',')
        if (values.size != 5 && values.size != 7 && values.size != 9) {
            logError("BLE", "Telemetría con formato inesperado", raw.take(100))
            return
        }
        latestTelemetry = values
        lastTelemetryAt = System.currentTimeMillis()
        runOnUiThread {
            fun formatTemperature(value: String): String {
                val number = value.toFloatOrNull() ?: return "—"
                val displayed = if (temperatureUnit == "°F") number * 9f / 5f + 32f else number
                return String.format(java.util.Locale.US, "%.1f%s", displayed, temperatureUnit)
            }
            telemetryOutside.text = formatTemperature(values[0])
            telemetryInside.text = formatTemperature(values[1])
            humidityOutside.text = if (values[2] == "---") "💧 —%" else "💧 ${values[2]}%"
            humidityInside.text = if (values[3] == "---") "💧 —%" else "💧 ${values[3]}%"
            updateHeadingDisplay(values[4])

            if (values.size >= 7) {
                val altitudeRaw = values[5].toFloatOrNull()
                val altitude = if (altitudeRaw == null) null else if (altitudeUnit == "ft") altitudeRaw * 3.28084f else altitudeRaw
                altitudeView.text = if (altitude == null) "— ${altitudeUnit}" else String.format(java.util.Locale.US, "%.0f %s", altitude, altitudeUnit)
                val pressureRaw = values[6].toFloatOrNull()
                val pressure = if (pressureRaw == null) null else if (pressureUnit == "mbar") pressureRaw else pressureRaw
                pressureValueView.text = if (pressure == null) "— $pressureUnit" else String.format(java.util.Locale.US, "%.1f %s", pressure, pressureUnit)
                if (pressure != null) pressureGaugeView.setPressure(pressure)
            } else {
                altitudeView.text = "— ${altitudeUnit}"
                pressureValueView.text = "— $pressureUnit"
            }

            if (values.size >= 9) {
                val longitudinal = values[7].toFloatOrNull()
                val lateral = values[8].toFloatOrNull()
                inclineLongitudinalView.text = longitudinal?.let { String.format(java.util.Locale.US, "%+.1f°", it) } ?: "—"
                inclineLateralView.text = lateral?.let { String.format(java.util.Locale.US, "%+.1f°", it) } ?: "—"
                longitudinal?.let { longitudinalCarView.setTilt(it) }
                lateral?.let { lateralCarView.setTilt(it) }
            } else {
                inclineLongitudinalView.text = "—"
                inclineLateralView.text = "—"
            }
        }
    }

    private fun updateHeadingDisplay(rawHeading: String) {
        val degrees = rawHeading.toFloatOrNull()

        if (degrees == null || !degrees.isFinite()) {
            headingLeftView.text = "—"
            headingView.text = "—"
            headingRightView.text = "—"
            return
        }

        val directions = listOf("N", "NE", "E", "SE", "S", "SO", "O", "NO")
        val normalized = ((degrees % 360f) + 360f) % 360f
        val index = ((normalized + 22.5f) / 45f).toInt() % 8

        headingLeftView.text = directions[(index + 7) % 8]
        headingView.text = directions[index]
        headingRightView.text = directions[(index + 1) % 8]
    }


    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (requestCode != REQUEST_SAVE_MAG_CSV || resultCode != RESULT_OK) return
        val uri = data?.data ?: return
        try {
            val csv = buildString {
                append("phone_elapsed_ms,esp32_millis,accel_x_raw,accel_y_raw,accel_z_raw,mag_x_raw,mag_y_raw,mag_z_raw\n")
                synchronized(magDiagnosticSamples) {
                    magDiagnosticSamples.forEach { append(it).append('\n') }
                }
            }
            val output = contentResolver.openOutputStream(uri)
                ?: throw IllegalStateException("No se pudo abrir el archivo de destino")
            output.bufferedWriter(Charsets.UTF_8).use { it.write(csv) }
            val savedCount = synchronized(magDiagnosticSamples) { magDiagnosticSamples.size }
            setStatus("● CSV guardado · $savedCount muestras")
        } catch (error: Exception) {
            setStatus("● Error guardando CSV: ${error.message ?: "desconocido"}")
            logError("MAGRAW", "No se pudo guardar el CSV", error.toString())
        }
    }

    override fun onDestroy() {
        reconnectHandler.removeCallbacksAndMessages(null)
        stopScanIfNeeded()
        try { locationListener?.let { locationManager?.removeUpdates(it) } } catch (_: Exception) {}
        links.values.forEach { link ->
            link.manualDisconnect = true
            @Suppress("MissingPermission")
            try { link.gatt?.disconnect(); link.gatt?.close() } catch (_: Exception) {}
            link.gatt = null
        }
        links.clear()
        super.onDestroy()
    }
}
