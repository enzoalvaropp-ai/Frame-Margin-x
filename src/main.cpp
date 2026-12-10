#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <vector>
#include <string>
#include <algorithm>

using namespace geode::prelude;

static const std::vector<std::string> MARGIN_OPTIONS = {
    "Off", "2", "4", "8", "12", "16", "25", "30", "50"
};

int parseMarginValue(const std::string& val) {
    if (val == "Off" || val == "Global") return 0;
    try {
        return std::stoi(val);
    } catch (...) {
        return 0;
    }
}

int getGlobalMarginFrames() {
    auto val = Mod::get()->getSettingValue<std::string>("global-margin");
    return parseMarginValue(val);
}

std::string getModeSettingKey(PlayerObject* player) {
    if (!player) return "cube-margin";
    if (player->m_isShip) return "ship-margin";
    if (player->m_isBird) return "ufo-margin";
    if (player->m_isDart) return "wave-margin";
    if (player->m_isSwing) return "swing-margin";
    if (player->m_isBall) return "ball-margin";
    if (player->m_isRobot) return "robot-margin";
    if (player->m_isSpider) return "spider-margin";
    return "cube-margin";
}

int getActiveMarginFrames(PlayerObject* player) {
    std::string key = getModeSettingKey(player);
    auto modeVal = Mod::get()->getSettingValue<std::string>(key);
    if (modeVal == "Global") {
        return getGlobalMarginFrames();
    }
    return parseMarginValue(modeVal);
}

std::string cycleGlobalMarginSetting() {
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
        int lateFramesLeft = 0;
        bool isReplayingLate = false;
    };

    bool hasTouchingRing() {
        return m_touchingRings && m_touchingRings->count() > 0;
    }

    bool isVehicleMode() {
        return m_isShip || m_isBird || m_isDart || m_isSwing;
    }

    void update(float dt) {
        int margin = getActiveMarginFrames(this);
        auto f = m_fields.self();

        bool canJumpNow = m_isOnGround || this->hasTouchingRing();

        if (margin > 0 && !this->isVehicleMode()) {
            if (canJumpNow) {
                f->lateFramesLeft = margin;
            } else if (f->lateFramesLeft > 0) {
                f->lateFramesLeft--;
            }
        } else {
            f->lateFramesLeft = 0;
        }

        PlayerObject::update(dt);
    }

    void pushButton(PlayerButton btn) {
        auto f = m_fields.self();
        if (f->isReplayingLate || btn != PlayerButton::Jump) {
            PlayerObject::pushButton(btn);
            return;
        }

        int margin = getActiveMarginFrames(this);
        if (margin <= 0 || this->isVehicleMode()) {
            PlayerObject::pushButton(btn);
            return;
        }

        // Si ya pasaste el suelo/orbe pero estás dentro de la ventana de N frames, ejecuta el salto
        if (!m_isOnGround && !this->hasTouchingRing() && f->lateFramesLeft > 0) {
            f->lateFramesLeft = 0;
            bool prevGround = m_isOnGround;
            m_isOnGround = true;
            f->isReplayingLate = true;
            PlayerObject::pushButton(btn);
            f->isReplayingLate = false;
            m_isOnGround = prevGround;
            return;
        }

        PlayerObject::pushButton(btn);
    }

    void releaseButton(PlayerButton btn) {
        PlayerObject::releaseButton(btn);
    }
};

class $modify(MarginPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* hudLabel = nullptr;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        std::string current = Mod::get()->getSettingValue<std::string>("global-margin");
        auto label = CCLabelBMFont::create(fmt::format("MARGIN: {}", current).c_str(), "bigFont.fnt");
        label->setScale(0.35f);
        label->setPosition({winSize.width - 65.f, winSize.height - 42.f});
        label->setOpacity(180);
        this->addChild(label, 100);
        m_fields->hudLabel = label;

        return true;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (m_fields->hudLabel) {
            std::string current = Mod::get()->getSettingValue<std::string>("global-margin");
            m_fields->hudLabel->setString(fmt::format("MARGIN: {}", current).c_str());
        }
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
        label->setScale(0.5f);
        m_fields->marginLabel = label;

        auto btn = CCMenuItemSpriteExtra::create(
            label,
            this,
            menu_selector(MarginPauseLayer::onCycleMargin)
        );
        btn->setPosition({winSize.width - 75.f, winSize.height - 55.f});
        menu->addChild(btn);
    }

    void onCycleMargin(CCObject*) {
        std::string nextVal = cycleGlobalMarginSetting();
        if (m_fields->marginLabel) {
            m_fields->marginLabel->setString(fmt::format("Margin: {}", nextVal).c_str());
        }
    }
};
