#include <cvolton.level-id-api/EditorIDs.hpp>
#include <Geode/modify/PauseLayer.hpp>

#include "layers/LevelIndicatorsList.hpp"
#include "nodes/IndicatorNode.hpp"
#include "GoIndicatorPlayLayer.hpp"

IndicatorNode* GoIndicatorPlayLayer::addIndicator(IndicatorData const &data, float width) const {
    if (!m_progressBar) return nullptr;
    auto indicator = IndicatorNode::create(data, width);
    indicator->setID(fmt::format("indicator-{:.2f}"_spr, width));

    double percentage = data.percentage;
    if (data.isBestMode()) {
        percentage = m_level->m_normalPercent.value();
    }

    auto progress = static_cast<float>(m_progressBar->getContentSize().width * percentage / 100.0);
    m_progressBar->addChildAtPosition(indicator, geode::Anchor::Left, { progress, 0 });
    return indicator;
}

std::string GoIndicatorPlayLayer::getLevelId() const {
    if (m_level->m_levelType == GJLevelType::Editor) {
        return fmt::format("editor-{}", EditorIDs::getID(m_level));
    }
    return fmt::format("level-{}", m_level->m_levelID.value());
}

void GoIndicatorPlayLayer::recreateIndicators() {
    auto fields = m_fields.self();

    for (auto indicator : fields->m_indicators) {
        if (indicator) indicator->removeFromParentAndCleanup(true);
    }
    fields->m_indicators.clear();

    if (!IndicatorData::hasIndicators(getLevelId())) return;

    auto indicators = IndicatorData::getIndicators(getLevelId());
    auto universalWidth = geode::Mod::get()->getSavedValue<double>(fmt::format("max-width-{}", getLevelId()), 20.0);
    int index = 0;
    for (auto const& indicator : indicators) {
        if (!indicator.enabled) continue;
        auto individualKey = fmt::format("indicator-width-{}-{}", getLevelId(), index);
        double width = geode::Mod::get()->getSavedValue<double>(individualKey, universalWidth);
        if (auto node = this->addIndicator(indicator, width)) {
            fields->m_indicators.push_back(node);
        }
        index++;
    }
}

void GoIndicatorPlayLayer::setupHasCompleted() {
    PlayLayer::setupHasCompleted();
    if (!m_level || m_level->isPlatformer()) return;
    this->recreateIndicators();
}

void GoIndicatorPlayLayer::resetLevel() {
    PlayLayer::resetLevel();
    if (!m_level || m_level->isPlatformer()) return;
    this->recreateIndicators();
}

struct GoIndicatorPauseLayer final : geode::Modify<GoIndicatorPauseLayer, PauseLayer> {
    void onAddIndicator(CCObject*) {
        auto pl = static_cast<GoIndicatorPlayLayer*>(PlayLayer::get());
        if (!pl) return;
        LevelIndicatorsList::create(pl->getLevelId())->show();
    }

    void customSetup() override {
        PauseLayer::customSetup();
        auto pl = PlayLayer::get();
        if (!pl || !pl->m_level || pl->m_level->isPlatformer()) return;

        cocos2d::CCNode* menu = this->getChildByID("right-button-menu");
        if (!menu) {
            auto winWidth = cocos2d::CCDirector::sharedDirector()->getWinSize().width;
            for (auto* child : geode::cocos::CCArrayExt<cocos2d::CCNode*>(this->getChildren())) {
                if (geode::cast::typeinfo_cast<cocos2d::CCMenu*>(child)) {
                    for (auto* item : geode::cocos::CCArrayExt<cocos2d::CCNode*>(child->getChildren())) {
                        auto worldPos = child->convertToWorldSpace(item->getPosition());
                        if (worldPos.x > winWidth * 0.8f && worldPos.y > 100.f) {
                            menu = child;
                            break;
                        }
                    }
                }
                if (menu) break;
            }
        }
        if (!menu) return;

        auto btnSprite = geode::CircleButtonSprite::createWithSprite("button-icon.png"_spr, 1.f,
            geode::CircleBaseColor::Green, geode::CircleBaseSize::Tiny
        );
        if (!btnSprite) return;
        btnSprite->setScale(1.2f);
        auto btn = CCMenuItemSpriteExtra::create(btnSprite, this, menu_selector(GoIndicatorPauseLayer::onAddIndicator));
        btn->setID("indicators-list"_spr);

        if (menu->getLayout()) {
            menu->addChild(btn);
            menu->updateLayout();
        } else {
            float lowestY = 9999.f;
            float targetX = 0.f;
            for (auto* item : geode::cocos::CCArrayExt<cocos2d::CCNode*>(menu->getChildren())) {
                if (item->getPositionY() < lowestY) {
                    lowestY = item->getPositionY();
                    targetX = item->getPositionX();
                }
            }
            btn->setPosition({ targetX, lowestY - 36.f });
            menu->addChild(btn);
        }
    }
};
