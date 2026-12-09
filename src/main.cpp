#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

using namespace geode::prelude;

// How long (in seconds) a midair click is remembered before it is thrown away.
// 0.10 = 100 ms. Change this number to make the buffer longer or shorter.
constexpr float BUFFER_WINDOW = 0.10f;

class $modify(BufferedGameLayer, GJBaseGameLayer) {
    struct Fields {
        bool pending = false;    // a click is waiting for the player to land
        bool pendingP1 = true;   // which player the click was for
        float age = 0.f;         // how long the click has been waiting
        bool held = false;       // is the real button held down right now
        bool injecting = false;  // true only while we send our own click
    };

    void handleButton(bool down, int button, bool isPlayer1) {
        if (button == 1 && !m_fields->injecting) {
            m_fields->held = down;
            if (down) {
                auto player = isPlayer1 ? m_player1 : m_player2;
                if (player && !player->m_isOnGround) {
                    // clicked in the air: remember it
                    m_fields->pending = true;
                    m_fields->pendingP1 = isPlayer1;
                    m_fields->age = 0.f;
                }
                else {
                    m_fields->pending = false;
                }
            }
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void update(float dt) {
        GJBaseGameLayer::update(dt);

        if (!m_fields->pending) return;

        m_fields->age += dt;
        if (m_fields->age > BUFFER_WINDOW) {
            m_fields->pending = false;
            return;
        }

        auto player = m_fields->pendingP1 ? m_player1 : m_player2;
        if (player && player->m_isOnGround) {
            m_fields->pending = false;

            // If the button is still held, the game already jumps on landing,
            // so we only need to step in when it was released before landing.
            if (!m_fields->held) {
                m_fields->injecting = true;
                GJBaseGameLayer::handleButton(true, 1, m_fields->pendingP1);
                GJBaseGameLayer::handleButton(false, 1, m_fields->pendingP1);
                m_fields->injecting = false;
            }
        }
    }
};
