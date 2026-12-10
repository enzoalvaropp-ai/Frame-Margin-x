#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <vector>
#include <string>
#include <algorithm>

using namespace geode::prelude;

static const std::vector<std::string> MARGIN_OPTIONS = {
    "Off", "2", "4", "8", "12", "16", "25", "30", "50"
};

int getActiveMarginFrames() {
    auto val = Mod::get()->getSettingValue<std::string>("global-margin");
    if (val == "Off") return 0;
    try {
        return std::stoi(val);
    } catch (...) {
        return 0;
    }
}

std::string cycleMarginSetting() {
    auto current = Mod::get()->getSettingValue<std::string>("global-margin");
    auto it = std::find(MARGIN_OPTIONS.begin(), MARGIN_OPTIONS.end(), current);
    size_t nextIdx = 0;
    if (it != MARGIN_OPTIONS.end()) {
        nextIdx = (static_cast<size_t>(std::distance(MARGIN_OPTIONS.begin(), it)) + 1) % MARGIN_OPTIONS.size();
    }
    std::string nextVal = MARGIN_OPTIONS[nextIdx];
    Mod::get()->setSettingValue<std::string>("global-margin", nextVal);
    return nextVal;
}

class $modify(MarginPlayerObject, PlayerObject) {
    struct Fields {
        int earlyBufferFrames = 0;
        int coyoteFrames = 0;
        bool isReplayingInput = false;
    };

    void update(float dt) {
        int margin = getActiveMarginFrames();
        auto f = m_fields.self();

        if (m_isOnGround) {
            f->coyoteFrames = margin;
        } else if (f->coyoteFrames > 0) {
            f->coyoteFrames--;
        }

        PlayerObject::update(dt);

        if (margin > 0 && f->earlyBufferFrames > 0) {
            f->earlyBufferFrames--;
            if (m_isOnGround || !m_touchingRings.empty()) {
                f->earlyBufferFrames = 0;
                f->isReplayingInput = true;
                this->pushButton(PlayerButton::Jump);
                f->isReplayingInput = false;
            }
        }
    }

    bool pushButton(PlayerButton btn) {
        auto f = m_fields.self();
        if (f->isReplayingInput || btn != PlayerButton::Jump) {
            return PlayerObject::pushButton(btn);
        }

        int margin = getActiveMarginFrames();
        if (margin <= 0) {
            return PlayerObject::pushButton(btn);
        }

        bool isStandardPlatformMode = !m_isShip && !m_isWave && !m_isUFO && !m_isSwing;

        if (!m_isOnGround && f->coyoteFrames > 0 && m_touchingRings.empty() && isStandardPlatformMode) {
            f->coyoteFrames = 0;
            m_isOnGround = true;
            return PlayerObject::pushButton(btn);
        }

        bool res = PlayerObject::pushButton(btn);

        if (!m_isOnGround && m_touchingRings.empty() && isStandardPlatformMode) {
            f->earlyBufferFrames = margin;
        }

        return res;
    }

    bool releaseButton(PlayerButton btn) {
        if (btn == PlayerButton::Jump) {
            m_fields->earlyBufferFrames = 0;
        }
        return PlayerObject::releaseButton(btn);
    }
};

class $modify(MarginPauseLayer, PauseLayer) {
    struct Fields {
        CCLabelBMFont* marginLabel = nullptr;
    };

    void customSetup() {
        PauseLayer::customSetup();

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        this->addChild(menu, 100);

        std::string current = Mod::get()->getSettingValue<std::string>("global-margin");
        auto label = CCLabelBMFont::create(fmt::format("Margin: {}", current).c_str(), "goldFont.fnt");
        label->setScale(0.55f);
        m_fields->marginLabel = label;

        auto btn = CCMenuItemSpriteExtra::create(
            label,
            this,
            menu_selector(MarginPauseLayer::onCycleMargin)
        );
        btn->setPosition({75.f, winSize.height - 25.f});
        menu->addChild(btn);
    }

    void onCycleMargin(CCObject*) {
        std::string nextVal = cycleMarginSetting();
        if (m_fields->marginLabel) {
            m_fields->marginLabel->setString(fmt::format("Margin: {}", nextVal).c_str());
        }
    }
};
