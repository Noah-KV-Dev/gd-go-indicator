// Geode v6 strips the "include/" prefix from dependency headers
#if __has_include(<cvolton.level-id-api/EditorIDs.hpp>)
#include <cvolton.level-id-api/EditorIDs.hpp>
#else
#include <cvolton.level-id-api/include/EditorIDs.hpp>
#endif
#include <Geode/modify/PauseLayer.hpp>

#include "layers/LevelIndicatorsList.hpp"
#include "nodes/IndicatorNode.hpp"
#include "GoIndicatorPlayLayer.hpp"

IndicatorNode* GoIndicatorPlayLayer::addIndicator(IndicatorData const &data, float width) const {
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

    for (auto indicator : fields->m_indicators)
        indicator->removeFromParentAndCleanup(true);
    fields->m_indicators.clear();

    if (!IndicatorData::hasIndicators(getLevelId())) return;

    auto indicators = IndicatorData::getIndicators(getLevelId());
    auto universalWidth = geode::Mod::get()->getSavedValue<double>(fmt::format("max-width-{}", getLevelId()), 20.0);
    int index = 0;
    for (auto const& indicator : indicators) {
        if (!indicator.enabled) continue;
        auto individualKey = fmt::format("indicator-width-{}-{}", getLevelId(), index);
        double width = geode::Mod::get()->getSavedValue<double>(individualKey, universalWidth);
        fields->m_indicators.push_back(this->addIndicator(indicator, width));
        index++;
    }
}

void GoIndicatorPlayLayer::setupHasCompleted() {
    PlayLayer::setupHasCompleted();
    if (m_level->isPlatformer()) return;
    this->recreateIndicators();
}

void GoIndicatorPlayLayer::resetLevel() {
    PlayLayer::resetLevel();
    if (m_level->isPlatformer()) return;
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
        if (!pl || pl->m_level->isPlatformer()) return;

        // In 2.2091 the pause layer contents were moved into a main layer, so the
        // side menu may no longer be a direct child of the layer. Search recursively.
        CCNode* menu = this->getChildByIDRecursive("right-button-menu");
        if (!menu) {
            // Fallback in case the menu was renamed/removed: make our own right-side menu.
            auto winSize = cocos2d::CCDirector::get()->getWinSize();
            auto fallback = cocos2d::CCMenu::create();
            fallback->setID("right-button-menu-fallback"_spr);
            fallback->setContentSize({ 40.f, 120.f });
            fallback->setAnchorPoint({ 1.f, 0.5f });
            fallback->setPosition({ winSize.width - 5.f, winSize.height * 0.5f });
            fallback->setLayout(
                geode::ColumnLayout::create()
                    ->setAxisAlignment(geode::AxisAlignment::Center)
                    ->setGap(4.f)
            );
            this->addChild(fallback);
            menu = fallback;
        }

        auto btnSprite = geode::CircleButtonSprite::createWithSprite("button-icon.png"_spr, 1.f,
            geode::CircleBaseColor::Green, geode::CircleBaseSize::Tiny
        );
        btnSprite->setScale(1.2f); // there is no CircleBaseSize for pause buttons :broken_heart:
        auto btn = CCMenuItemSpriteExtra::create(btnSprite, this, menu_selector(GoIndicatorPauseLayer::onAddIndicator));
        btn->setID("indicators-list"_spr);
        menu->addChild(btn);
        menu->updateLayout();
    }
};
