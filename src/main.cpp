#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <string>
#include <algorithm>
#include <cctype>

using namespace geode::prelude;

namespace {

int parseMarginValue(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    if (value == "off" || value.empty()) {
        return 0;
    }
    try {
        int frames = std::stoi(value);
        return std::max(0, frames);
    } catch (...) {
        return 0;
    }
}

int getGlobalMarginFrames() {
    auto mod = Mod::get();
    if (!mod) return 0;
    auto globalVal = mod->getSettingValue<std::string>("global-margin");
    return parseMarginValue(globalVal);
}

const char* settingKeyForMode(int modeIndex) {
    switch (modeIndex) {
        case 0: return "cube-margin";
        case 1: return "ship-margin";
        case 2: return "ball-margin";
        case 3: return "ufo-margin";
        case 4: return "wave-margin";
        case 5: return "robot-margin";
        case 6: return "spider-margin";
        case 7: return "swing-margin";
        default: return "cube-margin";
    }
}

int getActiveMarginFrames(int modeIndex) {
    auto mod = Mod::get();
    if (!mod) return 0;

    auto modeVal = mod->getSettingValue<std::string>(settingKeyForMode(modeIndex));
    std::string lowerMode = modeVal;
    std::transform(lowerMode.begin(), lowerMode.end(), lowerMode.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });

    if (lowerMode == "global") {
        return getGlobalMarginFrames();
    }
    return parseMarginValue(modeVal);
}

int detectCurrentModeIndex(PlayLayer* layer) {
    if (!layer || !layer->m_player1) {
        return 0;
    }
    PlayerObject* p = layer->m_player1;
    if (p->m_isSwing) return 7;
    if (p->m_isSpider) return 6;
    if (p->m_isRobot) return 5;
    if (p->m_isDart) return 4;
    if (p->m_isBird) return 3;
    if (p->m_isBall) return 2;
    if (p->m_isShip) return 1;
    return 0;
}

} // namespace

$on_mod(Loaded) {
    log::info("Frame Margin cargado. Margen global inicial: {} frames", getGlobalMarginFrames());
}

class $modify(MarginPlayLayer, PlayLayer) {
    struct Fields {
        int m_lastLoggedMargin = -1;
        int m_lastLoggedMode = -1;
        int m_bufferFramesLeft = 0;
        int m_bufferedButton = 1;
        bool m_bufferedPlayer2 = false;
        bool m_replayingBuffer = false;
    };

    void handleButton(bool down, int button, bool isPlayer1) {
        if (!m_fields->m_replayingBuffer) {
            if (down) {
                int modeIdx = detectCurrentModeIndex(this);
                int marginFrames = getActiveMarginFrames(modeIdx);
                if (marginFrames > 0) {
                    m_fields->m_bufferFramesLeft = marginFrames;
                    m_fields->m_bufferedButton = button;
                    m_fields->m_bufferedPlayer2 = !isPlayer1;
                }
            } else {
                m_fields->m_bufferFramesLeft = 0;
            }
        }

        PlayLayer::handleButton(down, button, isPlayer1);
    }

    void update(float dt) {
        PlayLayer::update(dt);

        int modeIdx = detectCurrentModeIndex(this);
        int marginFrames = getActiveMarginFrames(modeIdx);

        if (m_fields->m_bufferFramesLeft > 0) {
            m_fields->m_replayingBuffer = true;
            PlayLayer::handleButton(true, m_fields->m_bufferedButton, !m_fields->m_bufferedPlayer2);
            m_fields->m_replayingBuffer = false;
            m_fields->m_bufferFramesLeft--;
        }

        if (marginFrames != m_fields->m_lastLoggedMargin || modeIdx != m_fields->m_lastLoggedMode) {
            m_fields->m_lastLoggedMargin = marginFrames;
            m_fields->m_lastLoggedMode = modeIdx;
            log::debug("Frame Margin activo -> modo idx: {}, margen: {} frames", modeIdx, marginFrames);
        }
    }
};
