#include <Geode/Geode.hpp>
#include <Geode/modify/FLAlertLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/MDPopup.hpp>
#include <Geode/ui/TextInput.hpp>

#include <Geode/mapping/CCScale9Sprite.hpp>
#include <charconv>
#include <optional>
#include <string_view>
#include "../remap.hpp"

using namespace geode::prelude;

namespace {
using group_shifter::Mode;
constexpr Mode visibleModes[] = {Mode::Move, Mode::Shift};
std::optional<int> readNumber(TextInput* input) {
    if (!input) return std::nullopt;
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

    Mode m_mode = Mode::Move;

    bool init(LevelEditorLayer* editor, Mode mode) {
        if (!Popup::init(mode == Mode::Move ? 240.f : 320.f, 125.f)) return false;
        m_editor = editor;
        m_mode = mode;
        setTitle(mode == Mode::Move ? "Move group" : "Shift groups");

        if (mode == Mode::Shift) {
            m_first = addInput("From", 63.f);
            m_last = addInput("To", 160.f);
            m_last->setEnabled(false);
            refreshShiftEnd();
            m_amount = addInput("Amount", 257.f);
        } else {
            m_first = addInput("From", 69.f);
            m_last = addInput("To", 171.f);
        }
        addPreviewButton();
        return true;
    }

    TextInput* addInput(char const* label, float x) {
        auto* input = TextInput::create(86.f, label);
        input->setPosition({x, 67.f});
        m_mainLayer->addChild(input);
        return input;
    }

    void addPreviewButton() {
        auto* item = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Preview"), this, menu_selector(RemapPopup::onPreview));

        auto* menu = CCMenu::create();
        menu->setPosition({m_size.width * .5f, 25.f});
        menu->addChild(item);
        m_mainLayer->addChild(menu);
    }

    group_shifter::IDs usedGroups() const {
        group_shifter::IDs used;
        if (!m_editor || LevelEditorLayer::get() != m_editor) return used;
        auto* objects = m_editor->getAllObjects();
        if (!objects) return used;
        for (auto* object : CCArrayExt<GameObject*>(objects)) {
            if (!object || !object->m_groups) continue;
            for (int i = 0; i < object->m_groupCount && i < static_cast<int>(object->m_groups->size()); ++i) {
                used.insert((*object->m_groups)[i]);
            }
        }
        return used;
    }

    std::optional<int> refreshShiftEnd() {
        if (!m_editor || LevelEditorLayer::get() != m_editor || !m_last) return std::nullopt;
        auto const nextFree = m_editor->getNextFreeGroupID({});
        if (nextFree <= 1) {
            m_last->setString("");
            return std::nullopt;
        }
        m_last->setString(fmt::format("{}", nextFree - 1));
        return nextFree - 1;
    }
    void onPreview(CCObject*) {
        using namespace group_shifter;
        try {
            if (!m_editor || LevelEditorLayer::get() != m_editor) return;
            auto const mode = m_mode;
            auto const first = readNumber(m_first);
            auto const last = mode == Mode::Shift ? refreshShiftEnd() : readNumber(m_last);
            auto const amount = mode == Mode::Move ? std::optional<int>{0} : readNumber(m_amount);
            if (mode == Mode::Shift && !last) {
                geode::createQuickPopup("Shift groups", "The next free ID leaves no positive group IDs to shift.", "OK");
                return;
            }
            if (!first || !last || !amount) {
                geode::createQuickPopup("Remap Preview", "Enter a whole number in each required field.", "OK");
                return;
            }
            auto const used = usedGroups();

            const char* error = nullptr;
            IDs blockers;
            auto const mapping = plan(mode, used, *first, *last, *amount, 9999, &error,
                                      mode == Mode::Shift ? &blockers : nullptr);
            if (!blockers.empty()) {
                std::string message = "These destination groups are already in use:\n\n";
                for (int destination : blockers) {
                    message += fmt::format("- Group **{} to {}**\n", static_cast<long long>(destination) - *amount, destination);
                }
                if (auto* popup = geode::MDPopup::create("Shift blocked", std::move(message), "OK")) {
                    popup->show();
                }
                return;
            }
            if (error) {
                geode::createQuickPopup("Remap Preview", error, "OK");
                return;
            }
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
    static RemapPopup* create(LevelEditorLayer* editor, Mode mode) {
        auto* popup = new RemapPopup;
        if (popup->init(editor, mode)) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};
}

namespace {
CCMenuItemSpriteExtra* findStockButton(CCNode* node, std::string_view name) {
    if (!node) return nullptr;
    if (auto* item = typeinfo_cast<CCMenuItemSpriteExtra*>(node)) {
        if (auto* sprite = typeinfo_cast<ButtonSprite*>(item->getNormalImage())) {
            if (sprite->m_label) {
                const char* caption = sprite->m_label->getString();
                if (caption && std::string_view(caption) == name) return item;
            }
        }
    }
    auto* children = node->getChildren();
    if (!children) return nullptr;
    for (auto* child : CCArrayExt<CCNode*>(children)) {
        if (auto* copy = findStockButton(child, name)) return copy;
    }
    return nullptr;
}
}

class $modify(GroupShifterAlertLayer, FLAlertLayer) {
    void show() {
        FLAlertLayer::show();
        auto* popup = typeinfo_cast<SetGroupIDLayer*>(this);
        if (!popup || getChildByIDRecursive("group-shifter-remap")) return;

        auto const window = CCDirector::sharedDirector()->getWinSize();
        auto* copy = findStockButton(popup, "Copy");
        if (!copy) copy = findStockButton(popup, "COPY");
        auto* paste = findStockButton(popup, "Paste");
        if (!paste) paste = findStockButton(popup, "PASTE");
        if (!copy || !paste) {
            geode::log::warn("Edit Group COPY or PASTE button was unavailable");
            return;
        }

        CCMenuItemSpriteExtra* references[] = {copy, paste};
        char const* captions[] = {"MOVE", "SHIFT"};
        char const* ids[] = {"group-shifter-remap", "group-shifter-shift"};
        for (int row = 0; row < 2; ++row) {
            auto* reference = references[row];
            auto* menu = typeinfo_cast<CCMenu*>(reference->getParent());
            auto* original = typeinfo_cast<ButtonSprite*>(reference->getNormalImage());
            if (!menu || !original || !original->m_BGSprite || !original->m_label) continue;

            auto* stockBackground = original->m_BGSprite;
            auto* background = stockBackground->resizableSpriteWithCapInsets(stockBackground->getCapInsets());
            auto* stockLabel = original->m_label;
            auto const* font = stockLabel->getFntFile();
            if (!font || !*font) continue;
            auto* label = CCLabelBMFont::create(captions[row], font);
            if (!background || !label) continue;
            auto* face = CCNode::create();
            face->setContentSize(original->getContentSize());
            face->setAnchorPoint(original->getAnchorPoint());
            background->setContentSize(stockBackground->getContentSize());
            background->setAnchorPoint(stockBackground->getAnchorPoint());
            background->setPosition(stockBackground->getPosition());
            background->setScaleX(stockBackground->getScaleX());
            background->setScaleY(stockBackground->getScaleY());
            background->setColor(stockBackground->getColor());
            face->addChild(background);
            label->setAnchorPoint(stockLabel->getAnchorPoint());
            label->setPosition(stockLabel->getPosition());
            label->setScaleX(stockLabel->getScaleX());
            label->setScaleY(stockLabel->getScaleY());
            label->setColor(stockLabel->getColor());
            face->addChild(label);

            auto* button = CCMenuItemSpriteExtra::create(
                face, this, menu_selector(GroupShifterAlertLayer::onRemap));
            button->setID(ids[row]);
            button->setTag(static_cast<int>(visibleModes[row]));
            button->setScale(reference->getScale());
            button->m_baseScale = reference->m_baseScale;
            button->m_animationType = reference->m_animationType;
            button->m_animationEnabled = reference->m_animationEnabled;
            button->m_scaleMultiplier = reference->m_scaleMultiplier;
            button->m_duration = reference->m_duration;
            button->m_unselectedDuration = reference->m_unselectedDuration;
            button->m_colorEnabled = reference->m_colorEnabled;
            button->m_colorDip = reference->m_colorDip;
            button->m_clickColor = reference->m_clickColor;
            auto const position = menu->convertToWorldSpace(reference->getPosition());
            button->setPosition(menu->convertToNodeSpace({window.width - position.x, position.y}));
            menu->addChild(button, 10);
        }
    }
    void onRemap(CCObject* sender) {
        auto const mode = static_cast<Mode>(static_cast<CCNode*>(sender)->getTag());
        geode::queueInMainThread([owner = Ref<FLAlertLayer>(this), mode] {
            if (!owner->isRunning()) return;
            if (auto* editor = LevelEditorLayer::get()) {
                if (auto* popup = RemapPopup::create(editor, mode)) popup->show();
            }
        });
    }
};
