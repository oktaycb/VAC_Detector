#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <queue>
#include <Windows.h>
#include <TlHelp32.h>

// Forward declarations
class Color;

class VACDetector {
public:
    enum class VACAlertLevel {
        INFO,
        WARNING,     // VAC scanning detected
        HIGH_RISK,   // VAC module injection
        CRITICAL      // VAC ban/authentication failure
    };

    struct VACAlert {
        VACAlertLevel level;
        std::string message;
        DWORD timestamp;
        Color color;
    };

private:
    std::queue<VACAlert> vacAlerts;
    
    std::vector<std::string> vacProcesses = {
        "steam.exe", "cs2.exe", "gameoverlayrenderer.exe",
        "steamerrorreporter.exe", "steamwebhelper.exe"
    };
    
    std::vector<std::string> vacModules = {
        "vac.dll", "vac3.dll", "vac2.dll", "valve_anticheat.dll",
        "steamservice.dll"
    };
    
    std::vector<std::string> vacServerSignatures = {
        "VAC banned", "VAC authentication failed",
        "Untrusted account", "Game coordinator offline"
    };
    
    struct VACBehavior {
        DWORD scanInterval;
        std::vector<DWORD> scanTimes;
        bool isScanning = false;
    } vacBehavior;
    
    std::vector<std::string> knownModules;
    DWORD lastVACCheck = 0;
    bool emergencyShutdown = false;

public:
    VACDetector();
    ~VACDetector() = default;

    bool CheckVACSystem();
    bool CheckVACModules();
    bool CheckVACScanning();
    bool CheckVACServerResponse();
    bool AnalyzeVACBehavior();
    
    void AddVACAlert(const std::string& message, VACAlertLevel level);
    void RenderVACAlerts();
    void EmergencyVACShutdown();
    
    void ClearAlerts();
    size_t GetAlertCount() const { return vacAlerts.size(); }

private:
    bool CheckVACIntegrityScans();
    bool DetectVACScanPattern(DWORD currentTime);
    bool DetectVACModuleInjection();
    bool IsVACInjectedModule(const std::string& moduleName);
    bool CheckConsoleForVACMessages();
    bool CheckVACAuthentication();
    bool CheckMemoryScanning();
    bool CheckForHooks();
    
    std::string ToLower(std::string str);
    bool ConsoleContains(const std::string& text);
    void LogVACMessage(const std::string& message, VACAlertLevel level);
};

extern VACDetector g_VACDetector;