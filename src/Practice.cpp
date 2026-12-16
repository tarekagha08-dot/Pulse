#include "Practice.hpp"
#include "Config.hpp"
#include "Replay.hpp"
#include <ranges>

using namespace geode::prelude;

namespace pulse {
void PracticeState::addObject(GameObject* object) {
    if (!object) return;
    switch (object->m_objectID) {
        case 31:
            if (auto start = typeinfo_cast<StartPosObject*>(object)) m_positions.emplace_back(start);
            break;
        case 12: case 13: case 47: case 111: case 660: case 745: case 1331: case 1933:
        case 200: case 201: case 202: case 203: case 1334:
        case 99: case 101: case 286: case 287: case 45: case 46: case 10: case 11: case 2926:
            m_portals.push_back({object->getPositionX(), object->m_objectID});
            break;
    }
}

void PracticeState::finishLoading(PlayLayer* play) {
    std::erase_if(m_positions, [](auto const& start) {
        return !start->m_startSettings || start->m_startSettings->m_disableStartPos;
    });
    std::ranges::stable_sort(m_positions, {}, [](auto const& start) {
        return start->getPositionX();
    });
    std::ranges::stable_sort(m_portals, {}, &Portal::x);
    m_loaded = true;

    auto const& config = Config::get();
    if (config.startSwitcher && !m_positions.empty() && (!config.startNoPractice || !play->m_isPracticeMode)) {
        play->setActiveStartPosObject(m_positions.back().data());
    }
}

int PracticeState::selectedIndex(PlayLayer* play) const {
    auto current = std::ranges::find_if(m_positions, [play](auto const& start) {
        return start.data() == play->m_startPosObject;
    });
    return current == m_positions.end() ? 0 : static_cast<int>(current - m_positions.begin()) + 1;
}

bool PracticeState::canSwitch(PlayLayer* play) const {
    auto const& config = Config::get();
    return m_loaded && !m_positions.empty() && config.startSwitcher && !play->m_isPaused &&
        !play->m_levelEndAnimationStarted && !play->m_hasCompletedLevel &&
        (!config.startNoPractice || !play->m_isPracticeMode) && Replay::get().active == Replay::Idle;
}

bool PracticeState::switchTo(PlayLayer* play, int direction) {
    if (!canSwitch(play)) return false;

    auto const count = static_cast<int>(m_positions.size()) + 1;
    auto index = (selectedIndex(play) + direction + count) % count;
    auto next = index == 0 ? nullptr : m_positions[index - 1].data();

    play->switchToStartPosObject(next);
    return true;
}

StartState::StartState(LevelSettingsObject const& settings)
    : mode(settings.m_startMode), speed(settings.m_startSpeed), mini(settings.m_startMini),
      dual(settings.m_startDual), mirror(settings.m_mirrorMode), flipped(settings.m_isFlipped) {}

void StartState::apply(LevelSettingsObject& settings) const {
    settings.m_startMode = mode;
    settings.m_startSpeed = speed;
    settings.m_startMini = mini;
    settings.m_startDual = dual;
    settings.m_mirrorMode = mirror;
    settings.m_isFlipped = flipped;
}

StartState PracticeState::infer(PlayLayer* play, StartPosObject* start) const {
    StartState original(*start->m_startSettings);
    auto const& authored = *start->m_startSettings;
    auto level = play->m_levelSettings;
    if (!m_loaded || !level || play->m_isPlatformer) return original;

    // Online StartPos settings are authored for this exact spawn. X-order cannot
    // reconstruct states reached through pads, orbs, or non-linear routes.
    if (authored.m_online || authored.m_reverseGameplay || authored.m_rotateGameplay || authored.m_spawnGroup != 0 ||
        authored.m_targetOrder != 0 || authored.m_targetChannel != 0 || level->m_reverseGameplay ||
        level->m_rotateGameplay) return original;

    StartState state(*level);
    auto const x = start->getPositionX();
    for (auto portal : m_portals) {
        if (portal.x >= x) break;
        switch (portal.id) {
            case 12: state.mode = 0; break;
            case 13: state.mode = 1; break;
            case 47: state.mode = 2; break;
            case 111: state.mode = 3; break;
            case 660: state.mode = 4; break;
            case 745: state.mode = 5; break;
            case 1331: state.mode = 6; break;
            case 1933: state.mode = 7; break;
            case 200: state.speed = Speed::Slow; break;
            case 201: state.speed = Speed::Normal; break;
            case 202: state.speed = Speed::Fast; break;
            case 203: state.speed = Speed::Faster; break;
            case 1334: state.speed = Speed::Fastest; break;
            case 99: state.mini = false; break;
            case 101: state.mini = true; break;
            case 286: state.dual = true; break;
            case 287: state.dual = false; break;
            case 45: state.mirror = true; break;
            case 46: state.mirror = false; break;
            case 10: state.flipped = false; break;
            case 11: state.flipped = true; break;
            case 2926: state.flipped = !state.flipped; break;
        }
    }
    return state;
}

void PracticeState::refreshControls(PlayLayer* play, CCNode* parent) const {
    auto menu = static_cast<CCMenu*>(parent->getChildByID("pulse-startpos"));
    if (!canSwitch(play) || !Config::get().startArrows) {
        if (menu) menu->setVisible(false);
        return;
    }

    if (!menu) {
        menu = CCMenu::create();
        menu->setID("pulse-startpos");
        menu->setAnchorPoint({0, 0});
        parent->addChild(menu, 501);

        for (int direction : {-1, 1}) {
            auto face = CCNode::create();
            face->setContentSize({28.f, 28.f});
            auto icon = CCDrawNode::create();
            constexpr ccColor4F rim{.52f,.66f,.70f,.90f};
            constexpr ccColor4F edge{.06f,.15f,.19f,.96f};
            constexpr ccColor4F teal{.12f,.55f,.55f,.90f};
            CCPoint outer[] = {{14.f - 6.f * direction,6.f},
                               {14.f + 8.f * direction,14.f},
                               {14.f - 6.f * direction,22.f}};
            CCPoint inner[] = {{14.f - 4.6f * direction,8.5f},
                               {14.f + 5.3f * direction,14.f},
                               {14.f - 4.6f * direction,19.5f}};
            if (direction < 0) {
                std::swap(outer[0], outer[2]);
                std::swap(inner[0], inner[2]);
            }
            icon->drawPolygon(outer,3,edge,.95f,rim);
            icon->drawPolygon(inner,3,teal,0.f,teal);
            face->addChild(icon);
            auto button = CCMenuItemExt::createSpriteExtra(face, [play, direction](auto*) {
                if (PlayLayer::get() == play) pulse::switchStart(play, direction);
            });
            button->setPosition({35.f * direction, 0});
            menu->addChild(button);
        }
        auto label = CCLabelBMFont::create("", "bigFont.fnt");
        label->setID("index");
        label->setScale(.50f);
        menu->addChild(label);
    }

    auto label = static_cast<CCLabelBMFont*>(menu->getChildByID("index"));
    auto index = selectedIndex(play);
    auto display = fmt::format("{}/{}", index, m_positions.size());
    if (display != label->getString()) {
        label->setString(display.c_str());
        label->setScale(std::min(.50f,56.f / std::max(1.f,label->getContentWidth())));
    }

    auto director = CCDirector::get();
    auto size = director->getVisibleSize();
    auto origin = director->getVisibleOrigin();
    float scale = Config::get().startScale / 100.f;
    menu->setScale(scale);
    menu->setPosition(parent->convertToNodeSpace({origin.x + size.width * .5f, origin.y + 7.f + 14.f * scale}));
    menu->setVisible(true);
}
}
