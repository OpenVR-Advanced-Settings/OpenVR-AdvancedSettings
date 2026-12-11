#pragma once

namespace application_strings
{
constexpr auto applicationOrganizationName = "AdvancedSettings-Team";
constexpr auto applicationName = "OVR Advanced Settings";
constexpr const char* applicationKey = "steam.overlay.1009850";
constexpr const char* applicationDisplayName = "OVR Advanced Settings";
constexpr const char* versionCheckUrl
    = "https://raw.githubusercontent.com/OpenVR-Advanced-Settings/"
      "OpenVR-AdvancedSettings/master/ver/versioncheck.json";

constexpr const char* applicationVersionString = APPLICATION_VERSION;

#ifndef APPLICATION_COMMIT
#    define APPLICATION_COMMIT "unknown"
#endif
//hash of git commit, used to help identify exact build (cmake sets)
constexpr const char* applicationCommit = APPLICATION_COMMIT;

// Detect if SteamFrame at compile time
#if defined( __linux__ ) && defined( __aarch64__ )
constexpr bool k_nativeHeadsetBuild = true;
#else
constexpr bool k_nativeHeadsetBuild = false;
#endif

} // namespace application_strings
