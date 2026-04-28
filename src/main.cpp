#include <iostream>
#include <csignal>
#include <unistd.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <sys/time.h>
#include <cstring>
#include <cstdlib>
#include <thread>
#include <atomic>
#include "config.h"
#include "spi_wrapper.h"
#include "signals/signal_reader.h"
#include "signals/signal_converter.h"
#include "display/lcd_renderer.h"
#include "sensors/sensors.h"
#include "signals/pulse_generator.h"

// ============================================================
// millisecond timer (POSIX monotonic clock)
// ============================================================
static struct timeval g_bootTime;

void initMillis() {
    gettimeofday(&g_bootTime, nullptr);
}

unsigned long millis() {
    struct timeval now;
    gettimeofday(&now, nullptr);
    return (now.tv_sec - g_bootTime.tv_sec) * 1000UL +
            (now.tv_usec - g_bootTime.tv_usec) / 1000UL;
}

// Global pointers for signal handler
static SignalReader* g_vssReader = nullptr;
static SignalReader* g_rpmReader = nullptr;
static PulseGenerator* g_vssGen = nullptr;
static PulseGenerator* g_rpmGen = nullptr;
static std::atomic<bool> g_shutdown{false};

// Graceful shutdown on SIGINT (Ctrl-C)
void signalHandler(int sig) {
    (void)sig;
    g_shutdown.store(true);
    std::cout << "\nShutting down..." << std::endl;
    if (g_vssReader) g_vssReader->reset();
    if (g_rpmReader) g_rpmReader->reset();
}

// ============================================================
// Convert target speed/RPM to pulse frequencies
// ============================================================
static float speedToVssHz(float speedKmh, float pulsesPerKm) {
    return (speedKmh * pulsesPerKm) / 3600.0f; // pulses/sec
}

static float rpmToTachHz(float rpm, float pulsesPerRev) {
    return (rpm * pulsesPerRev) / 60.0f; // pulses/sec
}

// ============================================================
// Test mode helpers
// ============================================================

static void printUsage(const char* prog) {
    std::cout << "Speedometer for Raspberry Pi 5\n"
                 "\n"
                 "Usage: " << prog << " [options]\n"
                 "\n"
                 "Options:\n"
                 "  --test [scenario]   Run with synthetic pulse data\n"
                 "                        Scenarios: idle, accelerate,\n"
                 "                          low-fuel, overheat, battery-drop,\n"
                 "                          redline (default: accelerate)\n"
                 "  --manual            Interactive manual pulse control\n"
                 "  --help              Show this help\n"
                 "\n"
                 "Test mode pulse wiring:\n"
                 "  Pulse gen GPIO18 -> VSS reader GPIO17 (jump wire)\n"
                 "  Pulse gen GPIO19 -> RPM reader GPIO27 (jump wire)\n";
}

static void interactiveTestMode(PulseGenerator& vssGen, PulseGenerator& rpmGen,
                                 LCDRenderer& renderer, SignalConverter& converter,
                                 GaugeState& state) {
    std::cout << "\n=== Manual Test Mode ===" << std::endl;
    std::cout << "Commands:\n"
                 "  s <km/h>     Set speed\n"
                 "  r <rpm>      Set RPM\n"
                 "  f <0-1>      Set fuel level\n"
                 "  t <celsius>  Set coolant temp\n"
                 "  b <volts>    Set battery voltage\n"
                 "  S <hz>       Set VSS pulse freq directly\n"
                 "  R <hz>       Set RPM pulse freq directly\n"
                 "  x            Stop all pulses\n"
                 "  X            Show current state\n"
                 "  help         Show this help\n"
                 "  q            Quit\n"
                 "\n";

    float speed = 0.0f, rpm = 0.0f;
    float fuel = 0.8f, temp = 90.0f, batt = 12.6f;
    char cmd[64];

    while (!g_shutdown.load()) {
        std::cout << "> ";
        if (!std::cin.getline(cmd, sizeof(cmd))) break;

        // Trim whitespace
        char* p = cmd;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\0') continue;

        char command = p[0];
        float val = (p[1] == ' ') ? strtof(p + 2, nullptr) : 0.0f;

        switch (command) {
            case 's':
                speed = val;
                vssGen.setFrequency(speedToVssHz(speed, VSS_PULSES_PER_KM));
                if (!vssGen.isRunning()) vssGen.start();
                std::cout << "Speed: " << speed << " km/h -> "
                           << vssGen.getFrequency() << " Hz\n";
                break;
            case 'r':
                rpm = val;
                rpmGen.setFrequency(rpmToTachHz(rpm, TACH_PULSES_PER_REV));
                if (!rpmGen.isRunning()) rpmGen.start();
                std::cout << "RPM: " << rpm << " -> "
                           << rpmGen.getFrequency() << " Hz\n";
                break;
            case 'f':
                fuel = val;
                std::cout << "Fuel level: " << fuel << "\n";
                break;
            case 't':
                temp = val;
                std::cout << "Coolant temp: " << temp << " C\n";
                break;
            case 'b':
                batt = val;
                std::cout << "Battery: " << batt << " V\n";
                break;
            case 'S':
                vssGen.setFrequency(val);
                if (!vssGen.isRunning()) vssGen.start();
                std::cout << "VSS frequency: " << val << " Hz\n";
                break;
            case 'R':
                rpmGen.setFrequency(val);
                if (!rpmGen.isRunning()) rpmGen.start();
                std::cout << "RPM frequency: " << val << " Hz\n";
                break;
            case 'x': // stop
                vssGen.setFrequency(0); vssGen.stop();
                rpmGen.setFrequency(0); rpmGen.stop();
                std::cout << "All pulses stopped.\n";
                break;
            case 'X': // status
                std::cout << "VSS: " << vssGen.getFrequency() << " Hz | "
                           << "RPM: " << rpmGen.getFrequency() << " Hz\n";
                break;
            case 'h':
                std::cout << "Commands:\n"
                             "  s <km/h>     Set speed\n"
                             "  r <rpm>      Set RPM\n"
                             "  f <0-1>      Set fuel level\n"
                             "  t <celsius>  Set coolant temp\n"
                             "  b <volts>    Set battery voltage\n"
                             "  S <hz>       Set VSS pulse freq\n"
                             "  R <hz>       Set RPM pulse freq\n"
                             "  stop         Stop all pulses\n"
                             "  status       Show current state\n"
                             "  q            Quit\n";
                break;
            case 'q':
                return;
            default:
                std::cout << "Unknown command: " << command
                           << " (type 'help' for commands)\n";
        }
    }
}

// ============================================================
// Main
// ============================================================

int main(int argc, char* argv[]) {
    initMillis();
    std::signal(SIGINT, signalHandler);

    // Parse command line
    bool testMode = false;
    bool manualMode = false;
    const char* scenarioName = "accelerate";

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--test") == 0) {
            testMode = true;
            if (i + 1 < argc && argv[i+1][0] != '-') {
                scenarioName = argv[++i];
            }
        } else if (strcmp(argv[i], "--manual") == 0) {
            manualMode = true;
        } else if (strcmp(argv[i], "--help") == 0) {
            printUsage(argv[0]);
            return 0;
        }
    }

    std::cout << "=== Speedometer Firmware Boot ===" << std::endl;
    if (testMode) {
        std::cout << "Running in TEST MODE with scenario: " << scenarioName << std::endl;
    } else if (manualMode) {
        std::cout << "Running in MANUAL TEST MODE" << std::endl;
    }

    // ============================================================
    // Initialize SPI for TFT LCD
    // ============================================================
    int spiFd = open("/dev/spidev0.0", O_RDWR);
    if (spiFd < 0) {
        std::cerr << "ERROR: Cannot open /dev/spidev0.0" << std::endl;
        std::cerr << "  Enable SPI: sudo raspi-config -> Interface Options -> SPI" << std::endl;
        return 1;
    }

    // Configure SPI: mode 0, 10MHz, 8 bits
    int mode = 0;
    int bits = 8;
    uint32_t speed = 10000000;

    ioctl(spiFd, SPI_IOC_WR_MODE, &mode);
    ioctl(spiFd, SPI_IOC_WR_BITS_PER_WORD, &bits);
    ioctl(spiFd, SPI_IOC_WR_MAX_SPEED_HZ, &speed);

    std::cout << "SPI opened: fd=" << spiFd << std::endl;

    // ============================================================
    // Initialize hardware modules
    // ============================================================

    // Signal readers with GPIO interrupts
    SignalReader vssReader;
    SignalReader rpmReader;
    TimestampRing vssRing;
    TimestampRing rpmRing;

    vssReader.begin(PIN_VSS, &vssRing);
    rpmReader.begin(PIN_RPM, &rpmRing);
    g_vssReader = &vssReader;
    g_rpmReader = &rpmReader;

    std::cout << "Signal readers: VSS=GPIO" << PIN_VSS
                  << ", RPM=GPIO" << PIN_RPM << std::endl;

    // Display
    LCDRenderer renderer;
    if (!renderer.begin(spiFd, PIN_TFT_DC)) {
        std::cerr << "ERROR: Display initialization failed" << std::endl;
        close(spiFd);
        return 1;
    }
    renderer.clearDisplay();
    std::cout << "Display initialized" << std::endl;

    // Signal converter
    SignalConverter converter;
    converter.setVssPulsesPerKm(VSS_PULSES_PER_KM);
    converter.setTachPulsesPerRev(TACH_PULSES_PER_REV);
    std::cout << "Converter: VSS=" << VSS_PULSES_PER_KM
                  << " pulses/km, TACH=" << TACH_PULSES_PER_REV
                  << " pulses/rev" << std::endl;

    // ADC sensors (only in real mode)
    Sensors sensors;
    sensors.begin(CH_FUEL_ADC, CH_TEMP_ADC, CH_BATT_ADC);

    GaugeState state;
    state.fuelLevel = 0.8f;
    state.coolantC = 90.0f;
    state.batteryV = 12.6f;

    // ============================================================
    // Test mode setup
    // ============================================================
    PulseGenerator vssGen, rpmGen;
    g_vssGen = &vssGen;
    g_rpmGen = &rpmGen;

    if (testMode || manualMode) {
         // Pulse generator pins (connected to reader pins via jump wires)
        int vssGenPin = 18;  // GPIO 18 -> jump to GPIO 17 (VSS)
        int rpmGenPin = 19;  // GPIO 19 -> jump to GPIO 27 (RPM)

        if (!vssGen.begin(vssGenPin)) {
            std::cerr << "ERROR: Failed to initialize VSS pulse generator on GPIO "
                       << vssGenPin << std::endl;
            std::cerr << "  Try running with sudo\n";
        }
        if (!rpmGen.begin(rpmGenPin)) {
            std::cerr << "ERROR: Failed to initialize RPM pulse generator on GPIO "
                       << rpmGenPin << std::endl;
            std::cerr << "  Try running with sudo\n";
        }

        if (manualMode) {
            interactiveTestMode(vssGen, rpmGen, renderer, converter, state);
            // After manual mode, continue with defaults or exit
            std::cout << "Exiting test mode." << std::endl;
            return 0;
        }

        // Auto scenario mode
        TestScenario scenario = createScenario(scenarioName);
        TestStep currentStep;
        unsigned long stepStart = 0;
        bool stepComplete = false;

        std::cout << "\n=== Test Scenario: " << scenarioName << " ===" << std::endl;
        std::cout << listScenarios();
        std::cout << "Running " << scenario.size() << " steps...\n" << std::endl;

        scenario.reset();
        scenario.next(currentStep);
        stepStart = millis();
        stepComplete = false;

         // Set initial pulses
        vssGen.setFrequency(speedToVssHz(currentStep.speedKmh, VSS_PULSES_PER_KM));
        rpmGen.setFrequency(rpmToTachHz(currentStep.rpm, TACH_PULSES_PER_REV));
        if (currentStep.speedKmh > 0) vssGen.start();
        if (currentStep.rpm > 0) rpmGen.start();

        std::cout << "Step 1: " << currentStep.speedKmh << " km/h, "
                    << currentStep.rpm << " RPM" << std::endl;
    }

    std::cout << "Ready -- " << (testMode ? "TEST MODE" : "waiting for signals")
                  << "..." << std::endl;

    // ============================================================
    // GPIO epoll event setup
    // ============================================================
    const int MAX_EVENTS = 4;
    struct epoll_event events[MAX_EVENTS];
    struct epoll_event vssEv, rpmEv;

    vssEv.events = EPOLLIN;
    vssEv.data.fd = g_vssReader->getGpioFd();
    rpmEv.events = EPOLLIN;
    rpmEv.data.fd = g_rpmReader->getGpioFd();

    int epollFd = epoll_create1(0);
    if (epollFd >= 0) {
        if (vssEv.data.fd >= 0)
            epoll_ctl(epollFd, EPOLL_CTL_ADD, vssEv.data.fd, &vssEv);
        if (rpmEv.data.fd >= 0)
            epoll_ctl(epollFd, EPOLL_CTL_ADD, rpmEv.data.fd, &rpmEv);
    }

    // ============================================================
    // Main loop -- non-blocking, time-driven
    // ============================================================
    unsigned long lastSignalUpdate = 0;
    unsigned long lastLcdUpdate     = 0;
    unsigned long lastAdcUpdate     = 0;
    unsigned long lastSerialPrint   = 0;
    unsigned long lastScenarioPrint = 0;

    while (!g_shutdown.load()) {
        unsigned long now = millis();

        // --- Process GPIO interrupts via epoll (skip in test mode) ---
        if (!testMode && !manualMode && epollFd >= 0) {
            int ready = epoll_wait(epollFd, events, MAX_EVENTS, 0);
            for (int i = 0; i < ready; i++) {
                if (events[i].data.fd == vssEv.data.fd)
                    vssReader.processInterrupt();
                if (events[i].data.fd == rpmEv.data.fd)
                    rpmReader.processInterrupt();
            }
            while (epoll_wait(epollFd, events, 1, 0) > 0) {
                if (events[0].data.fd == vssEv.data.fd)
                    vssReader.processInterrupt();
                if (events[0].data.fd == rpmEv.data.fd)
                    rpmReader.processInterrupt();
            }
        }

        // --- Test mode: advance scenario and update state ---
        if (testMode) {
            TestStep& cs = currentStep;
            unsigned long elapsed = now - stepStart;

             // Check if current step is complete
            if (elapsed >= cs.durationMs && !stepComplete) {
                stepComplete = true;
                if (scenario.next(cs)) {
                    // New step: update pulse generators
                    vssGen.setFrequency(speedToVssHz(cs.speedKmh, VSS_PULSES_PER_KM));
                    rpmGen.setFrequency(rpmToTachHz(cs.rpm, TACH_PULSES_PER_REV));
                    if (cs.speedKmh > 0) vssGen.start();
                    else vssGen.stop();
                    if (cs.rpm > 0) rpmGen.start();
                    else rpmGen.stop();
                    stepStart = now;
                    stepComplete = false;
                    std::cout << "Step: " << cs.speedKmh << " km/h, "
                               << cs.rpm << " RPM" << std::endl;
                } else {
                     // Scenario complete
                    vssGen.stop();
                    rpmGen.stop();
                    std::cout << "\nScenario complete. Stopping pulses." << std::endl;
                    // Hold at zero for a bit then exit
                    state.speedKmh = 0;
                    state.rpm = 0;
                    state.fuelLevel = cs.fuelLevel;
                    state.coolantC = cs.coolantC;
                    state.batteryV = cs.batteryV;
                    renderer.drawFrame(state);
                    usleep(3000000); // Show final state for 3s
                    break;
                }
            }

             // Apply scenario state (interpolate fuel/temp/batt smoothly)
            if (stepComplete) {
                state.fuelLevel = cs.fuelLevel;
                state.coolantC = cs.coolantC;
                state.batteryV = cs.batteryV;
            } else {
                float t = (float)elapsed / (float)cs.durationMs;
                // Simple linear interpolation from previous step values
                // For simplicity, just use current step values
                state.fuelLevel = cs.fuelLevel;
                state.coolantC = cs.coolantC;
                state.batteryV = cs.batteryV;
            }
        }

        // --- Update frequency measurements ---
        if (now - lastSignalUpdate >= SIGNAL_SAMPLE_MS) {
            lastSignalUpdate = now;

            if (testMode) {
                 // In test mode, use scenario values directly
                state.speedKmh = currentStep.speedKmh;
                state.rpm = currentStep.rpm;
            } else {
                 // Real mode: read from signal readers
                float vssHz = vssReader.getFrequency(SIGNAL_SAMPLE_MS);
                float rpmHz = rpmReader.getFrequency(SIGNAL_SAMPLE_MS);

                state.speedKmh = (float)converter.convertSpeed(
                    vssReader.getPulseCount(), SIGNAL_SAMPLE_MS);
                state.rpm       = (float)converter.convertRPM(
                    rpmReader.getPulseCount(), SIGNAL_SAMPLE_MS);

                state.speedKmh = std::max(0.0f, std::min(state.speedKmh,
                                 (float)SPEEDOMETER_MAX * 1.2f));
                state.rpm       = std::max(0.0f, std::min(state.rpm,
                                 (float)TACHOMETER_MAX * 1.2f));

                vssReader.reset();
                rpmReader.reset();

                std::printf("Speed: %.1f km/h | RPM: %.0f | VSS: %.1f Hz | RPM: %.1f Hz\n",
                            state.speedKmh, state.rpm, vssHz, rpmHz);
            }
        }

        // --- Update display ---
        if (now - lastLcdUpdate >= LCD_UPDATE_MS) {
            lastLcdUpdate = now;
            renderer.drawFrame(state);
        }

        // --- ADC reads (real mode only) ---
        if (!testMode && !manualMode && now - lastAdcUpdate >= ADC_SAMPLE_MS) {
            lastAdcUpdate = now;
            state.fuelLevel   = sensors.readFuelLevel(CH_FUEL_ADC);
            state.coolantC    = sensors.readCoolantTemp(CH_TEMP_ADC);
            state.batteryV    = sensors.readBatteryVoltage(CH_BATT_ADC);
            state.fuelLevel = std::max(0.0f, std::min(state.fuelLevel, 1.0f));
            if (state.coolantC < -50.0f) state.coolantC = 20.0f;
            state.batteryV    = std::max(0.0f, std::min(state.batteryV, 20.0f));
        }

        // --- Diagnostics every second ---
        if (now - lastSerialPrint >= 1000) {
            lastSerialPrint = now;
            if (testMode) {
                std::printf("[test] speed=%.1f rpm=%.0f fuel=%.2f temp=%.1fC bat=%.2fV\n",
                            state.speedKmh, state.rpm, state.fuelLevel,
                            state.coolantC, state.batteryV);
            } else {
                std::printf("[diag] pulses_vss=%u pulses_rpm=%u fuel=%.2f "
                            "temp=%.1f C bat=%.2f V\n",
                            vssReader.getPulseCount(),
                            rpmReader.getPulseCount(),
                            state.fuelLevel,
                            state.coolantC,
                            state.batteryV);
            }
        }

        // Small yield to avoid busy-waiting
        unsigned long nextTick = std::min({
            lastSignalUpdate + SIGNAL_SAMPLE_MS,
            lastLcdUpdate + LCD_UPDATE_MS,
            lastAdcUpdate + ADC_SAMPLE_MS,
            lastSerialPrint + 1000
        });
        unsigned long sleepMs = nextTick > now ? nextTick - now : 1;
        if (sleepMs > 0 && sleepMs < 10) {
            usleep(sleepMs * 1000);
        }
    }

    // Cleanup
    if (epollFd >= 0) close(epollFd);
    close(spiFd);
    return 0;
}
