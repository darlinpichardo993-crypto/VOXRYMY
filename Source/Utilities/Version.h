#pragma once

#ifndef VOXYMY_VERSION_STRING
 #define VOXYMY_VERSION_STRING "0.0.0-dev"
#endif

namespace vox
{
inline constexpr const char* kPluginName    = "VOXYMY";
inline constexpr const char* kCompanyName   = "YMY Audio Engineering";
inline constexpr const char* kVersionString = VOXYMY_VERSION_STRING;

/** Version hint attached to every parameter registered in the current release.
    Parameters added in later releases must use a higher hint so hosts
    (AU/VST3 version handling) can tell them apart. IDs are never renamed. */
inline constexpr int kParameterVersion = 2;

/** Version of the serialised state format (see Parameters/StateSerializer). */
inline constexpr int kStateVersion = 1;

/** Root tag of the persisted state (also the APVTS ValueTree type). */
inline constexpr const char* kStateType = "VOXYMY";
} // namespace vox
