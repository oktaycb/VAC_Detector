# VAC Detector

A comprehensive Valve Anti-Cheat (VAC) detection system for CS2 that monitors VAC activity and provides real-time alerts about potential detection risks.

## Overview

This VAC detection system monitors various aspects of Valve's Anti-Cheat system including:
- VAC module loading and injection
- Memory scanning patterns
- Server-side responses
- Behavioral analysis
- Authentication status

## Features

- **Real-time VAC Module Detection**: Monitors for VAC DLLs being loaded into the process
- **Memory Scan Detection**: Identifies when VAC is actively scanning memory
- **Behavioral Analysis**: Detects VAC's predictable scanning patterns (30-60 second intervals)
- **Server Response Monitoring**: Checks for VAC ban messages and authentication failures
- **Alert System**: Color-coded alerts with severity levels (INFO, WARNING, HIGH_RISK, CRITICAL)
- **Emergency Shutdown**: Automatic shutdown on critical detections

## Alert Levels

| Level | Color | Description |
|-------|-------|-------------|
| `INFO` | Green | Informational messages |
| `WARNING` | Yellow | VAC scanning detected |
| `HIGH_RISK` | Orange | VAC module injection detected |
| `CRITICAL` | Red | VAC ban/authentication failure |

## Implementation Guide

### 1. Prerequisites

```cpp
#include <Windows.h>
#include <TlHelp32.h>
#include <string>
#include <vector>
#include <queue>
```

### 2. Integration Steps

#### Step 1: Include Headers

```cpp
#include "VACDetector.h"
```

#### Step 2: Initialize the Global Detector

The detector is automatically initialized as a global instance:

```cpp
extern VACDetector g_VACDetector;
```

#### Step 3: Configure Settings

Ensure your globals/settings structure includes these options:

```cpp
struct AntiCheatSettings {
    bool m_ProcessMonitoring = true;    // Enable/disable VAC detection
    bool m_MemoryScanning = true;       // Enable memory scan detection
    bool m_DetectionAlerts = true;      // Show visual alerts
    bool m_AutoShutdown = true;         // Auto-shutdown on critical detection
};
```

#### Step 4: Main Loop Integration

Call the VAC detector in your main game loop:

```cpp
void MainLoop() {
    // Check VAC system every iteration
    if (g_VACDetector.CheckVACSystem()) {
        // VAC activity detected
    }
    
    // Render alerts on screen
    g_VACDetector.RenderVACAlerts();
}
```

### 3. Core Functions

#### CheckVACSystem()
Main detection function that runs all checks. Call this in your main loop (checks are throttled to every 2 seconds).

```cpp
bool detected = g_VACDetector.CheckVACSystem();
```

#### RenderVACAlerts()
Renders visual alerts on screen using ImGui. Call this in your render loop.

```cpp
g_VACDetector.RenderVACAlerts();
```

#### AddVACAlert()
Manually add custom VAC alerts.

```cpp
g_VACDetector.AddVACAlert("Custom warning", VACDetector::VACAlertLevel::WARNING);
```

#### EmergencyVACShutdown()
Triggers emergency shutdown (automatically called on CRITICAL alerts if auto-shutdown enabled).

```cpp
g_VACDetector.EmergencyVACShutdown();
```

### 4. Detection Methods

#### Module Detection
Scans loaded modules for known VAC DLLs:
- `vac.dll`, `vac2.dll`, `vac3.dll`
- `valve_anticheat.dll`
- `steamservice.dll`

#### Scan Pattern Detection
Monitors for VAC's predictable scanning intervals (25-65 seconds).

#### Memory Protection Detection
Checks for PAGE_GUARD flags that VAC sets during active scans.

#### Server Message Detection
Monitors for critical server messages:
- "VAC banned"
- "VAC authentication failed"
- "Untrusted account"
- "Game coordinator offline"

### 5. Dependencies

This implementation requires:

- **Windows API**: For process/module enumeration
- **ImGui**: For rendering alerts (optional, can be replaced)
- **Global Memory Manager**: `g_Memory` for memory operations
- **Module List**: `g_ModuleList` for base addresses
- **Logging System**: `LOG_ERROR`, `LOG_WARNING`, `LOG_INFO` macros

### 6. Customization

#### Modify Detection Thresholds

```cpp
// In CheckVACSystem(), change detection interval (default: 2000ms)
if (currentTime - lastVACCheck > 2000) { 
    // Detection logic
}

// In CheckVACScanning(), modify scan interval detection (default: 25-35 seconds)
if (currentTime - lastScanTime > 25000 && currentTime - lastScanTime < 35000) {
    // Scan detected
}
```

#### Add Custom VAC Signatures

```cpp
std::vector<std::string> vacModules = {
    "vac.dll", "vac3.dll", "vac2.dll", "valve_anticheat.dll",
    "steamservice.dll",
    "your_custom_module.dll"  // Add here
};

std::vector<std::string> vacServerSignatures = {
    "VAC banned", "VAC authentication failed",
    "Your custom signature"  // Add here
};
```

#### Customize Alert Colors

```cpp
// In AddVACAlert(), modify colors
case VACAlertLevel::WARNING:
    alert.color = Color(255, 255, 0, 255); // Current: Yellow
    break;
```

### 7. Example Implementation

```cpp
#include "VACDetector.h"

int main() {
    // Initialize your cheat/application
    
    while (running) {
        // Main game loop
        
        // VAC Detection
        if (g_VACDetector.CheckVACSystem()) {
            // Optional: Add custom behavior on detection
            PlayAlertSound();
        }
        
        // Render
        ImGui::Begin("Main Window");
        // ... your UI code
        ImGui::End();
        
        // Render VAC alerts overlay
        g_VACDetector.RenderVACAlerts();
        
        // Check alert count
        if (g_VACDetector.GetAlertCount() > 5) {
            // Multiple detections - high risk
        }
    }
    
    return 0;
}
```

### 8. Performance Considerations

- **Check Frequency**: Main checks run every 2 seconds (configurable)
- **Memory Overhead**: Minimal - stores only last 10 alerts
- **CPU Impact**: Low - uses efficient Windows API calls
- **Alert Display**: Shows maximum 5 alerts, fades after 8 seconds

### 9. Important Notes

⚠️ **Warning**: This code is for educational purposes only. Using cheats or bypassing anti-cheat systems violates game Terms of Service and can result in permanent bans.

- VAC detection patterns may change with updates
- Not all detection methods are 100% reliable
- Emergency shutdown may not prevent all detections
- Console monitoring requires additional hooks (not implemented)
- Steam API authentication check is a placeholder

### 10. Troubleshooting

#### No Alerts Showing
- Ensure `g_Globals.m_AntiCheat.m_DetectionAlerts` is `true`
- Verify ImGui is properly initialized
- Check if `RenderVACAlerts()` is being called

#### False Positives
- Adjust scan interval thresholds in `DetectVACScanPattern()`
- Modify module detection to be more specific

#### Crashes on Module Enumeration
- Ensure process has proper privileges
- Add error handling for `CreateToolhelp32Snapshot()`

### 11. API Reference

#### Public Methods

```cpp
// Main detection function
bool CheckVACSystem();

// Individual detection checks
bool CheckVACModules();
bool CheckVACScanning();
bool CheckVACServerResponse();
bool AnalyzeVACBehavior();

// Alert management
void AddVACAlert(const std::string& message, VACAlertLevel level);
void RenderVACAlerts();
void ClearAlerts();
size_t GetAlertCount() const;

// Emergency functions
void EmergencyVACShutdown();
```

## License

Educational purposes only. Use at your own risk.

## Contributing

To contribute improvements:
1. Test thoroughly on CS2
2. Document detection methods
3. Provide examples
4. Follow existing code style

