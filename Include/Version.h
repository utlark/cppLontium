#pragma once

/// Application version. Increment it on every deploy; --version reports it
/// for on-board build verification.
#define LONTIUM_VERSION "1.3.6"

/// Build stamp (compile date and time) that distinguishes rebuilds of the same version.
#define LONTIUM_BUILD_STAMP __DATE__ " " __TIME__
