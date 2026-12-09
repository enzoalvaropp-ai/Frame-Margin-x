#include <Geode/Geode.hpp>

using namespace geode::prelude;

$on_mod(Loaded) {
    log::info("Frame Margin loaded. Configuration metadata is ready.");
    log::warn(
        "Input-margin simulation is not enabled in this foundation build. "
        "No gameplay inputs are modified yet."
    );
}
