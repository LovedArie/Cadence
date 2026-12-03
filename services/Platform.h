#pragma once

namespace cadence::platform {

/// Keeps the app's screen out of screenshots and the recent-apps preview
/// (Android). Does nothing on other systems.
void setScreenHidden(bool hidden);

} // namespace cadence::platform
