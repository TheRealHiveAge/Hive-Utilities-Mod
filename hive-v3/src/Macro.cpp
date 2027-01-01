#include "Macro.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/GameToolbox.hpp>
#include <Geode/binding/PlayerObject.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/utils/Keyboard.hpp>
#include <Geode/modify/CheckpointObject.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <array>
#include <fstream>
#include <vector>

using namespace geode::prelude;

namespace {
    using hive::macro::Mode;

    struct Input {
        unsigned int frame;
        int button;
        bool down;
        bool player1;
    };

    Mode selected = Mode::Off;
    Mode active = Mode::Off; // modo da tentativa atual
    std::vector<Input> inputs;
    size_t nextInput = 0;
    unsigned int frame = 0; // passos de fisica desde o inicio da tentativa
    bool injecting = false;
    int activeSlot = 1;       // slot da tentativa atual
    bool stepping = false;    // frame stepper ligado (so na gravacao)
    bool stepRequested = false;

    // Estado do jogador que o checkpoint do jogo nao guarda por completo.
    struct PlayerState {
        double yVelocity = 0.0;
        float rotation = 0.f;
        float rotationSpeed = 0.f;
        float slopeAngle = 0.f;
        float slopeAngleRadians = 0.f;
        bool rotating = false;
        bool onGround = false;
        bool onSlope = false;
        bool wasOnSlope = false;

        void capture(PlayerObject* p) {
            if (!p) return;
            yVelocity = p->m_yVelocity;
            rotation = p->getRotation();
            rotationSpeed = p->m_rotationSpeed;
            slopeAngle = p->m_slopeAngle;
            slopeAngleRadians = p->m_slopeAngleRadians;
            rotating = p->m_isRotating;
            onGround = p->m_isOnGround;
            onSlope = p->m_isOnSlope;
            wasOnSlope = p->m_wasOnSlope;
        }

        void restore(PlayerObject* p) const {
            if (!p) return;
            p->m_yVelocity = yVelocity;
            p->setRotation(rotation);
            p->m_rotationSpeed = rotationSpeed;
            p->m_slopeAngle = slopeAngle;
            p->m_slopeAngleRadians = slopeAngleRadians;
            p->m_isRotating = rotating;
            p->m_isOnGround = onGround;
            p->m_isOnSlope = onSlope;
            p->m_wasOnSlope = wasOnSlope;
        }
    };

    // Mesma semente para o mesmo frame, na gravacao e na reproducao.
    uint64_t frameSeed(unsigned int value) {
        uint64_t seed = (value + 1ull) * 0x9E3779B97F4A7C15ull;
        return seed ^ (seed >> 31);
    }

    bool isPlayLayer(GJBaseGameLayer* layer) {
        auto play = PlayLayer::get();
        return play && static_cast<GJBaseGameLayer*>(play) == layer;
    }

    std::filesystem::path saveDir() {
        return std::filesystem::path(Mod::get()->getSaveDir().native());
    }

    std::filesystem::path macroPath(GJGameLevel* level) {
        const int id = level->m_levelID.value();
        auto name = id > 0 ? fmt::format("{}", id) : std::string(level->m_levelName);
        for (auto& c : name) {
            if (!std::isalnum(static_cast<unsigned char>(c))) c = '_';
        }
        return saveDir() / (activeSlot == 1 ? fmt::format("macro-{}.txt", name) : fmt::format("macro-{}-{}.txt", name, activeSlot));
    }

    void save(GJGameLevel* level) {
        if (active != Mode::Record || inputs.empty()) return;
        std::ofstream file(macroPath(level), std::ios::trunc);
        for (auto const& input : inputs) {
            file << input.frame << ' ' << input.button << ' ' << input.down << ' ' << input.player1 << '\n';
        }
    }

    void load(GJGameLevel* level) {
        inputs.clear();
        std::ifstream file(macroPath(level));
        Input input{};
        while (file >> input.frame >> input.button >> input.down >> input.player1) {
            inputs.push_back(input);
        }
    }

    // Solta no ponto de retorno o que ainda estava apertado na gravacao.
    void releaseHeld() {
        std::array<std::array<bool, 4>, 2> held{};
        for (auto const& input : inputs) {
            if (input.button > 0 && input.button < 4) held[input.player1][input.button] = input.down;
        }
        for (int player = 0; player < 2; ++player) {
            for (int button = 1; button < 4; ++button) {
                if (held[player][button]) inputs.push_back({frame, button, false, player == 1});
            }
        }
    }
}

namespace hive::macro {
    Mode mode() { return selected; }
    void setMode(Mode value) { selected = value; }
    std::size_t inputCount() { return inputs.size(); }

    int slot() { return Mod::get()->getSavedValue<int>("hive-v4.macro.slot", 1); }
    void setSlot(int value) { Mod::get()->setSavedValue<int>("hive-v4.macro.slot", value); }

    std::size_t savedCount() {
        std::error_code error;
        std::size_t count = 0;
        for (auto const& entry : std::filesystem::directory_iterator(saveDir(), error)) {
            if (entry.path().filename().string().starts_with("macro-")) ++count;
        }
        return count;
    }
}

class $modify(HiveMacroCheckpoint, CheckpointObject) {
    struct Fields {
        unsigned int frame = 0;
        PlayerState player1;
        PlayerState player2;
    };
};

class $modify(HiveMacroGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (isPlayLayer(this)) {
            // Durante a reproducao, so os inputs da macro valem.
            if (active == Mode::Play && !injecting) return;
            if (active == Mode::Record) inputs.push_back({frame, button, down, isPlayer1});
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processQueuedButtons(float dt, bool clearInputQueue) {
        const bool step = dt > 0.f && isPlayLayer(this) && !m_levelEndAnimationStarted;
        if (step && active == Mode::Play) {
            while (nextInput < inputs.size() && inputs[nextInput].frame <= frame) {
                const auto input = inputs[nextInput++];
                injecting = true;
                this->handleButton(input.down, input.button, input.player1);
                injecting = false;
            }
        }
        if (step && active != Mode::Off) GameToolbox::fast_srand(frameSeed(frame));
        GJBaseGameLayer::processQueuedButtons(dt, clearInputQueue);
        if (step) ++frame;
    }
};

class $modify(HiveMacroPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        active = Mode::Off;
        inputs.clear();
        frame = 0;
        return PlayLayer::init(level, dontCreateObjects);
    }

    void resetLevel() {
        const bool sameRecording = active == Mode::Record && selected == Mode::Record;
        active = Mode::Off; // ignora inputs gerados pelo proprio reset
        auto checkpoint = m_isPracticeMode ? this->getLastCheckpoint() : nullptr;
        PlayLayer::resetLevel();

        frame = checkpoint ? static_cast<HiveMacroCheckpoint*>(checkpoint)->m_fields->frame : 0;
        nextInput = 0;
        activeSlot = hive::macro::slot();
        stepRequested = false;
        if (selected != Mode::Record) stepping = false;
        if (checkpoint && selected == Mode::Record) {
            auto fields = static_cast<HiveMacroCheckpoint*>(checkpoint)->m_fields.self();
            fields->player1.restore(m_player1);
            fields->player2.restore(m_player2);
        }
        if (selected == Mode::Record) {
            if (!sameRecording) inputs.clear();
            std::erase_if(inputs, [](Input const& input) { return input.frame >= frame; });
            releaseHeld();
        } else if (selected == Mode::Play) {
            load(m_level);
            while (nextInput < inputs.size() && inputs[nextInput].frame < frame) ++nextInput;
            // Modo de teste ate sair da fase: a reproducao nunca salva progresso.
            m_isTestMode = true;
        }
        active = selected;

        this->removeChildByID("hive-macro-status"_spr);
        if (active != Mode::Off) {
            auto label = CCLabelBMFont::create(active == Mode::Record ? "REC" : "BOT", "bigFont.fnt");
            label->setScale(.35f);
            label->setOpacity(160);
            label->setPosition({CCDirector::sharedDirector()->getWinSize().width - 24.f, 12.f});
            label->setID("hive-macro-status"_spr);
            this->addChild(label, 1000);
        }
    }

    CheckpointObject* createCheckpoint() {
        auto checkpoint = PlayLayer::createCheckpoint();
        if (checkpoint) {
            auto fields = static_cast<HiveMacroCheckpoint*>(checkpoint)->m_fields.self();
            fields->frame = frame;
            fields->player1.capture(m_player1);
            fields->player2.capture(m_player2);
        }
        return checkpoint;
    }

    void levelComplete() {
        save(m_level);
        // Gravacao pronta: desliga para a proxima tentativa nao sobrescrever.
        if (active == Mode::Record) selected = active = Mode::Off;
        PlayLayer::levelComplete();
    }

    void onQuit() {
        // Gravacao incompleta so substitui uma macro salva se for do practice.
        std::error_code error;
        if (m_isPracticeMode || !std::filesystem::exists(macroPath(m_level), error)) save(m_level);
        active = Mode::Off;
        stepping = false;
        PlayLayer::onQuit();
    }
};

class $modify(HiveMacroScheduler, CCScheduler) {
    void update(float dt) {
        auto play = PlayLayer::get();
        if (!stepping || active != Mode::Record || !play || play->m_isPaused) {
            return CCScheduler::update(dt);
        }
        if (stepRequested) {
            stepRequested = false;
            CCScheduler::update(1.f / 240.f);
        }
    }
};

// Computador: C liga/desliga o frame stepper, V avanca um passo.
$on_mod(Loaded) {
    KeyboardInputEvent().listen([](KeyboardInputData& data) {
        auto play = PlayLayer::get();
        if (!play || play->m_isPaused || active != Mode::Record) return false;
        const bool press = data.action == KeyboardInputData::Action::Press;
        if (press && data.key == cocos2d::KEY_C) {
            stepping = !stepping;
            // Gravacao com stepper nao conta como progresso.
            if (stepping) play->m_isTestMode = true;
        }
        if (stepping && data.key == cocos2d::KEY_V
            && data.action != KeyboardInputData::Action::Release) {
            stepRequested = true;
        }
        return false;
    }).leak();
}
