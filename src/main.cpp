#include <Geode/Geode.hpp>
#include <Geode/modify/SetGroupIDLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <charconv>
#include <optional>
#include "../remap.hpp"

using namespace geode::prelude;

namespace {
std::optional<int> readNumber(TextInput* input) {
    auto const& text = input->getString();
    int value = 0;
    auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    if (result.ec != std::errc{} || result.ptr != text.data() + text.size()) {
        return std::nullopt;
    }
    return value;
}

class RemapPopup : public geode::Popup {
    LevelEditorLayer* m_editor = nullptr;
    TextInput* m_first = nullptr;
    TextInput* m_last = nullptr;
    TextInput* m_amount = nullptr;

    bool init(LevelEditorLayer* editor) {
        if (!Popup::init(320.f, 186.f)) return false;
        m_editor = editor;
        setTitle("Group Shifter");
        auto* scope = CCLabelBMFont::create("Preview uses object group memberships", "bigFont.fnt");
        scope->setScale(.42f);
        scope->setPosition({160.f, 133.f});
        m_mainLayer->addChild(scope);
        m_first = addInput("From / At", 63.f);
        m_last = addInput("To / End", 160.f);
        m_amount = addInput("Amount", 257.f);
        addMode("Move", 63.f, 0);
        addMode("Insert", 160.f, 1);
        addMode("Shift", 257.f, 2);
        return true;
    }

    TextInput* addInput(char const* label, float x) {
        auto* input = TextInput::create(86.f, label);
        input->setPosition({x, 96.f});
        m_mainLayer->addChild(input);
        return input;
    }

    void addMode(char const* label, float x, int mode) {
        auto* item = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(label), this, menu_selector(RemapPopup::onPreview));
        item->setTag(mode);
        auto* menu = CCMenu::create();
        menu->setPosition({x, 45.f});
        menu->addChild(item);
        m_mainLayer->addChild(menu);
    }

    void onPreview(CCObject* sender) {
        using namespace group_shifter;
        try {
            auto const mode = static_cast<Mode>(static_cast<CCNode*>(sender)->getTag());
            auto const first = readNumber(m_first);
            auto const last = mode == Mode::Insert ? first : readNumber(m_last);
            auto const amount = mode == Mode::Move ? std::optional<int>{0} : readNumber(m_amount);
            if (!first || !last || !amount) {
                geode::createQuickPopup("Remap Preview", "Enter a whole number in each required field.", "OK");
                return;
            }
            IDs used;
            for (auto* object : CCArrayExt<GameObject*>(m_editor->getAllObjects())) {
                if (!object->m_groups) continue;
                for (int i = 0; i < object->m_groupCount && i < 10; ++i) {
                    used.insert((*object->m_groups)[i]);
                }
            }
            auto const mapping = plan(mode, used, *first, *last, *amount, 9999);
            auto message = fmt::format("{} group IDs would change.", mapping.size());
            int shown = 0;
            for (auto const& [source, target] : mapping) {
                if (shown++ == 8) {
                    message += "\n...";
                    break;
                }
                message += fmt::format("\n{} to {}", source, target);
            }
            geode::createQuickPopup("Remap Preview", message, "OK");
        } catch (std::exception const& error) {
            geode::createQuickPopup("Remap Preview", error.what(), "OK");
        }
    }

public:
    static RemapPopup* create(LevelEditorLayer* editor) {
        auto* popup = new RemapPopup;
        if (popup->init(editor)) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};
}

class $modify(GroupShifterGroupPopup, SetGroupIDLayer) {
    bool init(GameObject* object, CCArray* objects) {
        if (!SetGroupIDLayer::init(object, objects)) return false;

        auto* button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("REMAP", "bigFont.fnt", "GJ_button_04.png"),
            this, menu_selector(GroupShifterGroupPopup::onRemap));
        button->setID("group-shifter-remap");
        button->setScale(.55f);
        button->setPosition({-194.f, 126.f});
        m_buttonMenu->addChild(button, 10);
        return true;
    }

    void onRemap(CCObject*) {
        if (auto* editor = LevelEditorLayer::get()) {
            if (auto* popup = RemapPopup::create(editor)) popup->show();
        }
    }
};
