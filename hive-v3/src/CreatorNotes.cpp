#include "CreatorNotes.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include "ModernUI.hpp"
#include <Geode/ui/TextInput.hpp>

#include <algorithm>
#include <cctype>
#include <string>
#include <utility>
#include <cstdint>
#include <vector>

using namespace geode::prelude;

namespace {
    constexpr char const* activeLevelIdKey = "hive-v4.creator.active-level-id";
    constexpr char const* activeLevelNameKey = "hive-v4.creator.active-level-name";

    std::string creatorKey(int levelId, char const* field) {
        return fmt::format("hive-v4.creator.level-{}.{}", levelId, field);
    }

    std::string trimText(std::string value) {
        const auto first = std::find_if_not(value.begin(), value.end(),
            [](unsigned char ch) { return std::isspace(ch) != 0; });
        const auto last = std::find_if_not(value.rbegin(), value.rend(),
            [](unsigned char ch) { return std::isspace(ch) != 0; }).base();
        if (first >= last) return {};
        return std::string(first, last);
    }

    std::string shortened(std::string value, size_t maxLength) {
        std::replace(value.begin(), value.end(), '\n', ' ');
        std::replace(value.begin(), value.end(), '\r', ' ');
        if (value.size() > maxLength) {
            value.resize(maxLength > 3 ? maxLength - 3 : maxLength);
            if (maxLength > 3) value += "...";
        }
        return value;
    }

    std::vector<std::string> loadList(int levelId, char const* field) {
        auto mod = Mod::get();
        return mod ? mod->getSavedValue<std::vector<std::string>>(
            creatorKey(levelId, field), std::vector<std::string>{}
        ) : std::vector<std::string>{};
    }

    void saveList(int levelId, char const* field, std::vector<std::string> const& values) {
        if (auto mod = Mod::get()) {
            mod->setSavedValue<std::vector<std::string>>(creatorKey(levelId, field), values);
        }
    }

    CCLabelTTF* addLabel(
        CCNode* parent,
        std::string const& text,
        CCPoint position,
        float scale,
        ccColor3B color,
        float maxWidth = 0.f
    ) {
        if (!parent || text.empty()) return nullptr;
        auto label = CCLabelTTF::create(text.c_str(), "Arial", 24.f);
        if (!label) return nullptr;
        if (maxWidth > 0.f && label->getContentSize().width > 0.f) {
            scale = std::min(scale, maxWidth / label->getContentSize().width);
        }
        label->setAnchorPoint({0.f, .5f});
        label->setPosition(position);
        label->setScale(maxWidth > 0.f && label->getContentSize().width > 0.f ? std::min(scale * 1.25f, maxWidth / label->getContentSize().width) : scale * 1.25f);
        label->setColor(color);
        parent->addChild(label);
        return label;
    }

    geode::Button* createCreatorButton(
        CCMenu* menu,
        CCObject* target,
        SEL_MenuHandler callback,
        std::string const& title,
        CCPoint position,
        float scale = .52f,
        int tag = 0
    ) {
        if (!menu) return nullptr;
        auto item = hive::ui::menuButton(menu, title, {170.f, 30.f},
            position, target, callback, tag, false);
        return item;
    }

    class CreatorHistoryPopup final : public hive::ui::Window {
        int m_levelId = 0;
        std::string m_levelName;

    public:
        static CreatorHistoryPopup* create(int levelId, std::string levelName) {
            auto node = new CreatorHistoryPopup();
            if (node && node->init(levelId, std::move(levelName))) {
                node->autorelease();
                return node;
            }
            CC_SAFE_DELETE(node);
            return nullptr;
        }

        bool init(int levelId, std::string levelName) {
            const auto win = CCDirector::sharedDirector()->getWinSize();
            const float width = std::min(560.f, std::max(340.f, win.width * .86f));
            const float height = std::min(440.f, std::max(300.f, win.height * .84f));
            if (!Window::init(width, height)) return false;

            m_levelId = levelId;
            m_levelName = std::move(levelName);
            setTitle("CREATOR HISTORY");
            setKeypadEnabled(true);

            addLabel(m_mainLayer, m_levelName, {22.f, height - 52.f},
                .46f, ccc3(255, 225, 120), width - 44.f);

            auto changes = loadList(m_levelId, "history");
            auto checkpoints = loadList(m_levelId, "checkpoints");

            addLabel(m_mainLayer, fmt::format("NOTE CHANGES ({})", changes.size()),
                {22.f, height - 88.f}, .48f, ccc3(255, 225, 120));
            addLabel(m_mainLayer, fmt::format("CHECKPOINTS ({})", checkpoints.size()),
                {width * .53f, height - 88.f}, .48f, ccc3(255, 225, 120));

            const size_t changeCount = std::min<size_t>(10, changes.size());
            const size_t checkpointCount = std::min<size_t>(10, checkpoints.size());
            for (size_t i = 0; i < changeCount; ++i) {
                const auto& value = changes[changes.size() - 1 - i];
                addLabel(m_mainLayer, value,
                    {22.f, height - 118.f - static_cast<float>(i) * 25.f},
                    .37f, ccc3(235, 235, 235), width * .47f);
            }
            for (size_t i = 0; i < checkpointCount; ++i) {
                const auto& value = checkpoints[checkpoints.size() - 1 - i];
                addLabel(m_mainLayer, value,
                    {width * .53f, height - 118.f - static_cast<float>(i) * 25.f},
                    .37f, ccc3(235, 235, 235), width * .43f);
            }

            if (changeCount == 0) {
                addLabel(m_mainLayer, "No saved note changes.",
                    {22.f, height - 118.f}, .40f, ccc3(200, 200, 200));
            }
            if (checkpointCount == 0) {
                addLabel(m_mainLayer, "No checkpoints saved.",
                    {width * .53f, height - 118.f}, .40f, ccc3(200, 200, 200));
            }
            return true;
        }
    };

    class CreatorNotesPopup final : public hive::ui::Window {
        int m_levelId = 0;
        std::string m_levelName;
        geode::TextInput* m_notesInput = nullptr;
        geode::TextInput* m_taskInput = nullptr;
        CCNode* m_tasksContainer = nullptr;
        CCLabelTTF* m_tasksPageLabel = nullptr;
        CCLabelTTF* m_feedbackLabel = nullptr;
        int m_taskPage = 0;

        std::string notesKey() const {
            return creatorKey(m_levelId, "notes");
        }

        void refreshTasks() {
            if (!m_tasksContainer) return;
            m_tasksContainer->removeAllChildrenWithCleanup(true);
            auto tasks = loadList(m_levelId, "tasks");
            auto menu = CCMenu::create();
            if (!menu) return;
            menu->setPosition({0.f, 0.f});

            constexpr size_t pageSize = 5;
            const size_t pageCount = (tasks.size() + pageSize - 1) / pageSize;
            m_taskPage = pageCount == 0 ? 0
                : std::clamp(m_taskPage, 0, static_cast<int>(pageCount) - 1);
            if (m_tasksPageLabel) {
                const auto pageText = fmt::format("TASK LIST ({}/{})",
                    pageCount == 0 ? 0 : m_taskPage + 1, pageCount);
                m_tasksPageLabel->setString(pageText.c_str());
            }
            const size_t firstVisible = static_cast<size_t>(m_taskPage) * pageSize;
            const size_t visible = std::min(pageSize, tasks.size() - firstVisible);
            for (size_t row = 0; row < visible; ++row) {
                const size_t index = firstVisible + row;
                const auto& stored = tasks[index];
                const bool done = stored.rfind("1|", 0) == 0;
                const std::string title = stored.size() > 2 ? stored.substr(2) : stored;
                const auto text = fmt::format("{} {}", done ? "[DONE]" : "[TODO]",
                    shortened(title, 46));
                createCreatorButton(menu, this,
                    menu_selector(CreatorNotesPopup::toggleTask),
                    text,
                    {m_tasksContainer->getContentSize().width * .5f,
                     m_tasksContainer->getContentSize().height - 17.f
                        - static_cast<float>(row) * 22.f},
                    .38f, static_cast<int>(index));
            }
            m_tasksContainer->addChild(menu);
            if (tasks.empty()) {
                addLabel(m_tasksContainer, "No tasks yet. Add one above.",
                    {8.f, m_tasksContainer->getContentSize().height * .5f},
                    .40f, ccc3(195, 195, 195));
            }
        }

        void setFeedback(std::string const& text) {
            if (m_feedbackLabel) m_feedbackLabel->setString(text.c_str());
        }

        void saveNotes(CCObject*) {
            auto mod = Mod::get();
            if (!mod || !m_notesInput) return;

            const std::string value = m_notesInput->getString();
            mod->setSavedValue<std::string>(notesKey(), value);

            auto history = loadList(m_levelId, "history");
            history.push_back(fmt::format("Update {}: {}",
                history.size() + 1, shortened(value.empty() ? "(empty note)" : value, 58)));
            if (history.size() > 20) {
                history.erase(history.begin(), history.begin() + (history.size() - 20));
            }
            saveList(m_levelId, "history", history);
            setFeedback("Notes saved for this level.");
        }

        void addTask(CCObject*) {
            if (!m_taskInput) return;
            const auto task = trimText(m_taskInput->getString());
            if (task.empty()) {
                setFeedback("Enter a task before adding it.");
                return;
            }

            auto tasks = loadList(m_levelId, "tasks");
            tasks.push_back("0|" + shortened(task, 90));
            if (tasks.size() > 30) tasks.erase(tasks.begin());
            saveList(m_levelId, "tasks", tasks);
            m_taskInput->setString("");
            m_taskPage = tasks.empty() ? 0 : static_cast<int>((tasks.size() - 1) / 5);
            refreshTasks();
            setFeedback("Task added.");
        }

        void previousTaskPage(CCObject*) {
            if (m_taskPage <= 0) return;
            --m_taskPage;
            refreshTasks();
        }

        void nextTaskPage(CCObject*) {
            const auto tasks = loadList(m_levelId, "tasks");
            const int pageCount = static_cast<int>((tasks.size() + 4) / 5);
            if (m_taskPage + 1 >= pageCount) return;
            ++m_taskPage;
            refreshTasks();
        }

        void toggleTask(CCObject* sender) {
            if (!sender) return;
            const auto index = static_cast<size_t>(sender->getTag());
            auto tasks = loadList(m_levelId, "tasks");
            if (index >= tasks.size()) return;

            auto& value = tasks[index];
            if (value.rfind("1|", 0) == 0) value.replace(0, 2, "0|");
            else if (value.rfind("0|", 0) == 0) value.replace(0, 2, "1|");
            else value = "1|" + value;

            saveList(m_levelId, "tasks", tasks);
            refreshTasks();
        }

        void saveCheckpoint(CCObject*) {
            const auto notes = m_notesInput ? m_notesInput->getString() : std::string{};
            auto checkpoints = loadList(m_levelId, "checkpoints");
            checkpoints.push_back(fmt::format("Checkpoint {}: {}",
                checkpoints.size() + 1,
                shortened(notes.empty() ? "(no note text)" : notes, 58)));
            if (checkpoints.size() > 20) {
                checkpoints.erase(checkpoints.begin(),
                    checkpoints.begin() + (checkpoints.size() - 20));
            }
            saveList(m_levelId, "checkpoints", checkpoints);

            auto history = loadList(m_levelId, "history");
            history.push_back(fmt::format("Checkpoint saved ({})", checkpoints.size()));
            if (history.size() > 20) {
                history.erase(history.begin(), history.begin() + (history.size() - 20));
            }
            saveList(m_levelId, "history", history);
            setFeedback("Checkpoint saved.");
        }

        void openHistory(CCObject*) {
            if (auto popup = CreatorHistoryPopup::create(m_levelId, m_levelName)) {
                popup->show();
            }
        }

    public:
        static CreatorNotesPopup* create(int levelId, std::string levelName) {
            auto node = new CreatorNotesPopup();
            if (node && node->init(levelId, std::move(levelName))) {
                node->autorelease();
                return node;
            }
            CC_SAFE_DELETE(node);
            return nullptr;
        }

        bool init(int levelId, std::string levelName) {
            const auto win = CCDirector::sharedDirector()->getWinSize();
            const float width = std::min(600.f, std::max(370.f, win.width * .88f));
            const float height = std::min(500.f, std::max(390.f, win.height * .88f));
            if (!Window::init(width, height)) return false;

            m_levelId = levelId;
            m_levelName = std::move(levelName);
            setTitle("CREATOR NOTES");
            setKeypadEnabled(true);

            if (m_levelId == 0) {
                addLabel(m_mainLayer,
                    "Open a level in the editor to create level-specific notes.",
                    {24.f, height * .55f}, .50f, ccc3(255, 255, 255), width - 48.f);
                return true;
            }

            addLabel(m_mainLayer,
                fmt::format("{}  |  LEVEL ID: {}", m_levelName, m_levelId),
                {22.f, height - 48.f}, .43f, ccc3(255, 225, 120), width - 44.f);

            hive::ui::panel(m_mainLayer, {width - 50.f, 116.f},
                {width * .5f, height - 125.f}, hive::ui::colors::card);
            m_notesInput = geode::TextInput::createMultiline(
                {width - 50.f, 116.f}, "Write notes for this level...", "geode.loader/mdFont.fnt"
            );
            if (m_notesInput) {
                m_notesInput->hideBG();
                m_notesInput->setTextColor(ccc4(235, 241, 250, 255));
                m_notesInput->setPlaceholderColor(ccc4(139, 153, 176, 255));
                m_notesInput->setCaretColor(ccc4(139, 111, 255, 255));
                m_notesInput->setSelectionColor(ccc4(85, 105, 160, 255));
                m_notesInput->setPadding({12.f, 8.f});
                m_notesInput->setMaxCharCount(3000);
                m_notesInput->setWrap(true);
                if (auto mod = Mod::get()) {
                    m_notesInput->setString(
                        mod->getSavedValue<std::string>(notesKey(), std::string{})
                    );
                }
                m_notesInput->setPosition({width * .5f, height - 125.f});
                m_mainLayer->addChild(m_notesInput, 2);
            }

            auto menu = CCMenu::create();
            if (menu) {
                menu->setPosition({0.f, 0.f});
                createCreatorButton(menu, this,
                    menu_selector(CreatorNotesPopup::saveNotes),
                    "SAVE NOTES", {width * .5f, height - 205.f}, .50f);
                m_mainLayer->addChild(menu, 5);
            }

            hive::ui::panel(m_mainLayer, {width - 160.f, 36.f},
                {width * .39f, height - 249.f}, hive::ui::colors::card);
            m_taskInput = geode::TextInput::create(width - 160.f, "Add a task...", "geode.loader/mdFont.fnt");
            if (m_taskInput) {
                m_taskInput->hideBG();
                m_taskInput->setTextColor(ccc4(235, 241, 250, 255));
                m_taskInput->setPlaceholderColor(ccc4(139, 153, 176, 255));
                m_taskInput->setCaretColor(ccc4(139, 111, 255, 255));
                m_taskInput->setSelectionColor(ccc4(85, 105, 160, 255));
                m_taskInput->setPadding({12.f, 6.f});
                m_taskInput->setMaxCharCount(90);
                m_taskInput->setPosition({width * .39f, height - 249.f});
                m_mainLayer->addChild(m_taskInput, 3);
            }

            auto taskMenu = CCMenu::create();
            if (taskMenu) {
                taskMenu->setPosition({0.f, 0.f});
                createCreatorButton(taskMenu, this,
                    menu_selector(CreatorNotesPopup::addTask),
                    "ADD TASK", {width * .83f, height - 249.f}, .43f);
                m_mainLayer->addChild(taskMenu, 5);
            }

            m_tasksPageLabel = addLabel(m_mainLayer, "TASK LIST (0/0)",
                {22.f, height - 286.f}, .43f, ccc3(255, 225, 120), width - 150.f);

            auto pageMenu = CCMenu::create();
            if (pageMenu) {
                pageMenu->setPosition({0.f, 0.f});
                createCreatorButton(pageMenu, this,
                    menu_selector(CreatorNotesPopup::previousTaskPage),
                    "PREV", {width - 102.f, height - 286.f}, .34f);
                createCreatorButton(pageMenu, this,
                    menu_selector(CreatorNotesPopup::nextTaskPage),
                    "NEXT", {width - 46.f, height - 286.f}, .34f);
                m_mainLayer->addChild(pageMenu, 6);
            }
            m_tasksContainer = CCNode::create();
            if (m_tasksContainer) {
                m_tasksContainer->setContentSize({width - 44.f, 124.f});
                m_tasksContainer->setAnchorPoint({0.f, 0.f});
                m_tasksContainer->setPosition({22.f, 82.f});
                m_mainLayer->addChild(m_tasksContainer, 3);
                refreshTasks();
            }

            m_feedbackLabel = addLabel(m_mainLayer, "Changes are saved locally for this level.",
                {22.f, 18.f}, .38f, ccc3(190, 210, 225), width - 44.f);

            auto bottomMenu = CCMenu::create();
            if (bottomMenu) {
                bottomMenu->setPosition({0.f, 0.f});
                createCreatorButton(bottomMenu, this,
                    menu_selector(CreatorNotesPopup::saveCheckpoint),
                    "SAVE CHECKPOINT", {width * .27f, 48.f}, .46f);
                createCreatorButton(bottomMenu, this,
                    menu_selector(CreatorNotesPopup::openHistory),
                    "VIEW HISTORY", {width * .73f, 48.f}, .46f);
                m_mainLayer->addChild(bottomMenu, 6);
            }
            return true;
        }
    };
}

namespace hive::creator {
    int currentLevelId() {
        auto mod = Mod::get();
        if (!mod) return 0;
        const int editorId = mod->getSavedValue<int>(activeLevelIdKey, 0);
        if (editorId != 0) return editorId;
        return mod->getSavedValue<int>("hive-v4.attempts.last-level-id", 0);
    }

    std::string currentLevelName() {
        auto mod = Mod::get();
        if (!mod) return "No level selected";
        auto name = mod->getSavedValue<std::string>(activeLevelNameKey, std::string{});
        if (!name.empty()) return name;
        name = mod->getSavedValue<std::string>("hive-v4.attempts.last-level-name", std::string{});
        return name.empty() ? "No level selected" : name;
    }

    int taskCount() {
        const auto id = currentLevelId();
        return id == 0 ? 0 : static_cast<int>(loadList(id, "tasks").size());
    }

    int checkpointCount() {
        const auto id = currentLevelId();
        return id == 0 ? 0 : static_cast<int>(loadList(id, "checkpoints").size());
    }

    int historyCount() {
        const auto id = currentLevelId();
        return id == 0 ? 0 : static_cast<int>(loadList(id, "history").size());
    }

    void openEditor() {
        if (auto popup = CreatorNotesPopup::create(currentLevelId(), currentLevelName())) {
            popup->show();
        }
    }
}

class $modify(HiveCreatorEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;
        if (editorLayer && editorLayer->m_level) {
            const std::string levelName = editorLayer->m_level->m_levelName.c_str();
            int levelId = static_cast<int>(editorLayer->m_level->m_levelID);
            if (levelId <= 0) {
                uint32_t hash = 2166136261u;
                for (unsigned char ch : levelName) {
                    hash = (hash ^ ch) * 16777619u;
                }
                levelId = static_cast<int>((hash & 0x7fffffffu) + 1u);
            }
            if (auto mod = Mod::get()) {
                mod->setSavedValue<int>(activeLevelIdKey, levelId);
                mod->setSavedValue<std::string>(activeLevelNameKey, levelName);
            }
        }
        return true;
    }
};
