#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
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
        int bufferedFramesLeft = 0;
        bool isReplaying = false;
    };

    bool hasTouchingRing() {
        return m_touchingRings && m_touchingRings->count() > 0;
    }

    bool isVehicleMode() {
        return m_isShip || m_isBird || m_isDart || m_isSwing;
    }

    bool canJumpNow() {
        return m_isOnGround || this->hasTouchingRing();
    }

    void fireBufferedJump() {
        auto f = m_fields.self();
        f->bufferedFramesLeft = 0;
        f->isReplaying = true;
        this->pushButton(PlayerButton::Jump);
        f->isReplaying = false;
    }

    void update(float dt) {
        int margin = getActiveMarginFrames(this);
        auto f = m_fields.self();

        if (margin <= 0 || this->isVehicleMode()) {
            f->bufferedFramesLeft = 0;
        } else if (f->bufferedFramesLeft > 0) {
            if (this->canJumpNow()) {
                this->fireBufferedJump();
            } else {
                f->bufferedFramesLeft--;
            }
        }

        PlayerObject::update(dt);

        if (margin > 0 && !this->isVehicleMode() && f->bufferedFramesLeft > 0 && this->canJumpNow()) {
            this->fireBufferedJump();
        }
    }
};

class $modify(MarginGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);

        if (!down || button != static_cast<int>(PlayerButton::Jump)) return;

        auto* player = isPlayer1 ? m_player1 : m_player2;
        if (!player) return;

        auto* mPlayer = reinterpret_cast<MarginPlayerObject*>(player);
        auto f = mPlayer->m_fields.self();
        if (f->isReplaying) return;

        int margin = getActiveMarginFrames(player);
        if (margin <= 0 || mPlayer->isVehicleMode()) {
            f->bufferedFramesLeft = 0;
            return;
        }

        if (!mPlayer->canJumpNow()) {
            f->bufferedFramesLeft = margin;
        } else {
            f->bufferedFramesLeft = 0;
        }
    }
};

class $modify(MarginPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* hudLabel = nullptr;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;

        if (!m_fields->hudLabel) {
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            std::string current = Mod::get()->getSettingValue<std::string>("global-margin");
            auto label = CCLabelBMFont::create(fmt::format("MARGIN: {}", current).c_str(), "bigFont.fnt");
            label->setTag(987654);
            label->setScale(0.32f);
            label->setPosition({winSize.width - 95.f, winSize.height - 22.f});
            label->setOpacity(170);
            if (auto* old = this->getChildByTag(987654)) {
                old->removeFromParent();
            }
            this->addChild(label, 100);
            m_fields->hudLabel = label;
        }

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
        label->setScale(0.45f);
        m_fields->marginLabel = label;

        auto btn = CCMenuItemSpriteExtra::create(
            label,
            this,
            menu_selector(MarginPauseLayer::onCycleMargin)
        );
        btn->setPosition({winSize.width - 105.f, winSize.height - 32.f});
        menu->addChild(btn);
    }

    void onCycleMargin(CCObject*) {
        std::string nextVal = cycleGlobalMarginSetting();
        if (m_fields->marginLabel) {
            m_fields->marginLabel->setString(fmt::format("Margin: {}", nextVal).c_str());
        }
    }
};
