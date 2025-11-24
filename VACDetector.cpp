#include "../../include.h"
#include "VACDetector.h"
#include <algorithm>
#include <cctype>

VACDetector g_VACDetector;

VACDetector::VACDetector() {
    lastVACCheck = 0;
    emergencyShutdown = false;
    vacBehavior.scanInterval = 0;
    vacBehavior.isScanning = false;
}

bool VACDetector::CheckVACSystem() {
    if (!g_Globals.m_AntiCheat.m_ProcessMonitoring) return false;

    DWORD currentTime = GetTickCount();

    if (currentTime - lastVACCheck > 2000) {
        bool detected = false;

        // Check for VAC modules
        if (CheckVACModules()) {
            AddVACAlert("VAC modules active", VACAlertLevel::WARNING);
            detected = true;
        }

        // Check for VAC memory scanning
        if (g_Globals.m_AntiCheat.m_MemoryScanning && CheckVACScanning()) {
            AddVACAlert("VAC memory scan in progress", VACAlertLevel::WARNING);
            detected = true;
        }

        // Check VAC server responses
        if (CheckVACServerResponse()) {
            AddVACAlert("VAC server response detected", VACAlertLevel::CRITICAL);
            detected = true;
        }

        // Analyze VAC behavior patterns
        if (AnalyzeVACBehavior()) {
            AddVACAlert("VAC behavior pattern detected", VACAlertLevel::HIGH_RISK);
            detected = true;
        }

        lastVACCheck = currentTime;
        return detected;
    }

    return false;
}

bool VACDetector::CheckVACModules() {
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
    if (hSnapshot == INVALID_HANDLE_VALUE) return false;

    MODULEENTRY32 me32;
    me32.dwSize = sizeof(MODULEENTRY32);

    bool foundVAC = false;

    if (Module32First(hSnapshot, &me32)) {
        do {
            // Convert wide string to narrow string
            char narrowName[256];
            WideCharToMultiByte(CP_ACP, 0, me32.szModule, -1, narrowName, 256, NULL, NULL);
            std::string moduleName = ToLower(narrowName);

            for (const auto& vacMod : vacModules) {
                if (moduleName.find(vacMod) != std::string::npos) {
                    LogVACMessage("VAC module detected: " + moduleName, VACAlertLevel::WARNING);
                    foundVAC = true;
                }
            }
        } while (Module32Next(hSnapshot, &me32));
    }

    CloseHandle(hSnapshot);
    return foundVAC;
}

bool VACDetector::CheckVACScanning() {
    // Monitor VAC's signature scanning behavior
    static DWORD lastScanTime = GetTickCount();
    DWORD currentTime = GetTickCount();

    // Check for VAC memory scanning intervals (VAC scans every ~30 seconds)
    if (currentTime - lastScanTime > 25000 && currentTime - lastScanTime < 35000) {
        LogVACMessage("VAC memory scan detected", VACAlertLevel::WARNING);
        return true;
    }

    return CheckVACIntegrityScans();
}

bool VACDetector::CheckVACIntegrityScans() {
    // VAC performs integrity checks on game modules
    if (!g_Memory.IsAttached()) return false;

    std::uintptr_t clientBase = g_ModuleList.m_Client_DLL;
    if (clientBase == 0) return false;

    // Check if VAC is reading our memory regions
    MEMORY_BASIC_INFORMATION mbi;
    if (VirtualQuery((LPCVOID)clientBase, &mbi, sizeof(mbi))) {
        // VAC often sets guard pages during scans
        if (mbi.Protect & PAGE_GUARD) {
            LogVACMessage("VAC guard page detected - active scanning", VACAlertLevel::WARNING);
            return true;
        }
    }
    return false;
}

bool VACDetector::CheckVACServerResponse() {
    if (CheckConsoleForVACMessages()) {
        LogVACMessage("VAC server-side detection detected!", VACAlertLevel::CRITICAL);
        return true;
    }

    // Check for VAC authentication status
    return CheckVACAuthentication();
}

bool VACDetector::CheckConsoleForVACMessages() {
    for (const auto& signature : vacServerSignatures) {
        if (ConsoleContains(signature)) {
            LogVACMessage("VAC message detected: " + signature, VACAlertLevel::CRITICAL);
            return true;
        }
    }
    return false;
}

bool VACDetector::CheckVACAuthentication() {
    // Check VAC authentication status through Steam API
    // This would require Steam API integration
    // For now, return false as placeholder
    return false;
}

bool VACDetector::AnalyzeVACBehavior() {
    // VAC has predictable scanning patterns
    DWORD currentTime = GetTickCount();

    // Detect VAC scan intervals (typically 30-60 seconds)
    if (DetectVACScanPattern(currentTime)) {
        LogVACMessage("VAC scanning pattern detected", VACAlertLevel::WARNING);
        return true;
    }

    // Detect VAC module injection
    if (DetectVACModuleInjection()) {
        LogVACMessage("VAC module injection detected", VACAlertLevel::HIGH_RISK);
        return true;
    }

    return false;
}

bool VACDetector::DetectVACScanPattern(DWORD currentTime) {
    vacBehavior.scanTimes.push_back(currentTime);

    // Keep only recent scan times
    if (vacBehavior.scanTimes.size() > 10) {
        vacBehavior.scanTimes.erase(vacBehavior.scanTimes.begin());
    }

    // Analyze scan intervals
    if (vacBehavior.scanTimes.size() >= 3) {
        for (size_t i = 1; i < vacBehavior.scanTimes.size(); i++) {
            DWORD interval = vacBehavior.scanTimes[i] - vacBehavior.scanTimes[i - 1];

            // VAC typically scans every 30-60 seconds
            if (interval >= 25000 && interval <= 65000) {
                return true;
            }
        }
    }
    return false;
}

bool VACDetector::DetectVACModuleInjection() {
    // Check for new modules being injected by VAC
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
    if (hSnapshot == INVALID_HANDLE_VALUE) return false;

    MODULEENTRY32 me32;
    me32.dwSize = sizeof(MODULEENTRY32);

    bool newInjectionDetected = false;

    if (Module32First(hSnapshot, &me32)) {
        do {
            // Convert wide string to narrow string
            char narrowName[256];
            WideCharToMultiByte(CP_ACP, 0, me32.szModule, -1, narrowName, 256, NULL, NULL);
            std::string moduleName = narrowName;

            // Check if this is a new module
            if (std::find(knownModules.begin(), knownModules.end(), moduleName) == knownModules.end()) {
                // Check if it looks like VAC injected module
                if (IsVACInjectedModule(moduleName)) {
                    LogVACMessage("Potential VAC injection detected: " + moduleName, VACAlertLevel::HIGH_RISK);
                    newInjectionDetected = true;
                }
                knownModules.push_back(moduleName);
            }
        } while (Module32Next(hSnapshot, &me32));
    }

    CloseHandle(hSnapshot);
    return newInjectionDetected;
}

bool VACDetector::IsVACInjectedModule(const std::string& moduleName) {
    // VAC often injects modules with random names
    // Look for suspicious characteristics
    std::string lowerName = ToLower(moduleName);

    return lowerName.length() == 8 && // Random 8-character names
        lowerName.find("vac") == std::string::npos && // Not obvious VAC name
        lowerName.find("valve") == std::string::npos &&
        lowerName.find("steam") == std::string::npos;
}

bool VACDetector::CheckMemoryScanning() {
    if (!g_Memory.IsAttached()) return false;

    // Monitor for unexpected memory access patterns
    static DWORD lastCheck = GetTickCount();
    DWORD currentTime = GetTickCount();

    if (currentTime - lastCheck < 1000) return false; // Check once per second

    // Monitor for memory scanning
    MEMORY_BASIC_INFORMATION mbi;
    std::uintptr_t clientBase = g_ModuleList.m_Client_DLL;

    if (VirtualQuery((LPCVOID)clientBase, &mbi, sizeof(mbi))) {
        // Check if memory protection changed unexpectedly
        if (mbi.Protect != PAGE_EXECUTE_READ) {
            LogVACMessage("Memory protection changed - possible scan detected", VACAlertLevel::WARNING);
            lastCheck = currentTime;
            return true;
        }
    }

    lastCheck = currentTime;
    return false;
}

bool VACDetector::CheckForHooks() {
    if (!g_Memory.IsAttached()) return false;

    // Placeholder - would need specific function offsets
    return false;
}

void VACDetector::AddVACAlert(const std::string& message, VACAlertLevel level) {
    if (!g_Globals.m_AntiCheat.m_DetectionAlerts) return;

    VACAlert alert;
    alert.level = level;
    alert.message = message;
    alert.timestamp = GetTickCount();

    // Set color based on alert level
    switch (level) {
    case VACAlertLevel::INFO:
        alert.color = Color(0, 255, 0, 255); // Green
        break;
    case VACAlertLevel::WARNING:
        alert.color = Color(255, 255, 0, 255); // Yellow
        break;
    case VACAlertLevel::HIGH_RISK:
        alert.color = Color(255, 165, 0, 255); // Orange
        break;
    case VACAlertLevel::CRITICAL:
        alert.color = Color(255, 0, 0, 255); // Red
        break;
    }

    vacAlerts.push(alert);

    // Log alert using LOG_ERROR
    LOG_ERROR("[VAC ALERT - {}] {}",
        (level == VACAlertLevel::CRITICAL ? "CRITICAL" :
            level == VACAlertLevel::HIGH_RISK ? "HIGH_RISK" :
            level == VACAlertLevel::WARNING ? "WARNING" : "INFO"),
        message);

    // Auto-shutdown on critical alerts
    if (level == VACAlertLevel::CRITICAL && g_Globals.m_AntiCheat.m_AutoShutdown) {
        EmergencyVACShutdown();
    }

    // Keep only last 10 alerts
    while (vacAlerts.size() > 10) {
        vacAlerts.pop();
    }
}

void VACDetector::RenderVACAlerts() {
    if (vacAlerts.empty() || !g_Globals.m_AntiCheat.m_DetectionAlerts) return;

    ImDrawList* drawList = ImGui::GetBackgroundDrawList();
    float y = 150.0f;
    int index = 0;

    // Copy queue to iterate safely
    std::queue<VACAlert> tempAlerts = vacAlerts;

    while (!tempAlerts.empty() && index < 5) { // Show max 5 alerts
        VACAlert alert = tempAlerts.front();
        tempAlerts.pop();

        // Fade out old alerts
        DWORD age = GetTickCount() - alert.timestamp;
        float alpha = std::max(0.0f, 1.0f - (age / 8000.0f)); // 8 second fade

        if (alpha > 0.1f) {
            float yPos = y + (index * 35.0f);

            // Get color components from alert.color
            uint8_t colorR = alert.color.r();
            uint8_t colorG = alert.color.g();
            uint8_t colorB = alert.color.b();

            // Background box
            ImU32 bgColor = IM_COL32(0, 0, 0, static_cast<int>(alpha * 200));
            drawList->AddRectFilled(
                ImVec2(45.0f, yPos),
                ImVec2(400.0f, yPos + 30.0f),
                bgColor,
                4.0f
            );

            // Border based on severity
            ImU32 borderColor = IM_COL32(
                colorR,
                colorG,
                colorB,
                static_cast<int>(alpha * 255)
            );
            drawList->AddRect(
                ImVec2(45.0f, yPos),
                ImVec2(400.0f, yPos + 30.0f),
                borderColor,
                4.0f,
                0,
                2.0f
            );

            // Alert text
            ImU32 textColor = IM_COL32(
                colorR,
                colorG,
                colorB,
                static_cast<int>(alpha * 255)
            );
            std::string displayText = "[VAC] " + alert.message;
            drawList->AddText(
                ImVec2(55.0f, yPos + 8.0f),
                textColor,
                displayText.c_str()
            );

            index++;
        }
    }
}

void VACDetector::EmergencyVACShutdown() {
    if (emergencyShutdown) return; // Prevent multiple shutdowns

    emergencyShutdown = true;
    LOG_ERROR("EMERGENCY VAC SHUTDOWN - Detection imminent!");

    // Clear all traces
    if (g_Memory.IsAttached()) {
        g_Memory.Detach();
    }

    // Clear sensitive data
    SecureZeroMemory(&vacBehavior, sizeof(vacBehavior));
    ClearAlerts();

    // Close immediately
    ExitProcess(0);
}

void VACDetector::ClearAlerts() {
    while (!vacAlerts.empty()) {
        vacAlerts.pop();
    }
}

std::string VACDetector::ToLower(std::string str) {
    std::transform(str.begin(), str.end(), str.begin(), ::tolower);
    return str;
}

bool VACDetector::ConsoleContains(const std::string& text) {
    // This would require hooking CS2's console
    // For now, return false as placeholder
    return false;
}

void VACDetector::LogVACMessage(const std::string& message, VACAlertLevel level) {
    switch (level) {
    case VACAlertLevel::CRITICAL:
    case VACAlertLevel::HIGH_RISK:
        LOG_ERROR("[VAC] {}", message);
        break;
    case VACAlertLevel::WARNING:
        LOG_WARNING("[VAC] {}", message);
        break;
    default:
        LOG_INFO("[VAC] {}", message);
        break;
    }
}