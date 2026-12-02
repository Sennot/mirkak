#include "wave_trail.hpp"
#include "shape_renderer.hpp"

#include <array>
#include <cmath>
#include <deque>

using namespace geode::prelude;

namespace layoutfeed::wave_trail {
    namespace {
        struct Path {
            struct Sample { CCPoint position; double distance; };
            std::deque<Sample> samples;
            Ref<shapes::Node> stroke;

            void sample(PlayerObject* player) {
                if (!player || !player->m_isDart || player->m_isDead) {
                    samples.clear();
                    return;
                }
                auto const pos = player->getPosition();
                double distance = 0.;
                if (!samples.empty()) {
                    auto const delta = pos - samples.back().position;
                    auto const length = delta.getLength();
                    if (length == 0.f) return;
                    if (length > 120.f) samples.clear(); // teleport
                    else {
                        distance = samples.back().distance + length;
                        if (samples.size() >= 2) {
                            auto const prev = samples.back().position - samples[samples.size() - 2].position;
                            if (prev.dot(delta) > 0.f && std::abs(prev.cross(delta)) < .001f)
                                samples.pop_back();
                        }
                    }
                }
                samples.push_back({pos, distance});
                while (samples.size() > 2 && distance - samples[1].distance > 2048.)
                    samples.pop_front();
            }
        };

        std::array<Path, 2> paths;
        WeakRef<PlayLayer> owner;

        bool prepare(Path& path, PlayerObject* display) {
            auto* native = display->m_waveTrail;
            auto* parent = native ? native->getParent() : nullptr;
            if (!parent || !display->getParent() || path.samples.size() < 2 || !shapes::ready()) return false;
            if (!path.stroke) path.stroke = shapes::Node::create(nullptr);
            auto* stroke = path.stroke.data();
            if (!stroke) return false;

            // Both the native trail and the player use level coordinates.
            // Anchor vertices at the icon, like HardStreak does, keeping
            // them local even at start positions far from the level origin.
            auto const origin = path.samples.back().position;
            auto const toTrail = CCAffineTransformConcat(display->getParent()->nodeToWorldTransform(),
                                                         CCAffineTransformInvert(parent->nodeToWorldTransform()));
            stroke->setPosition(CCPointApplyAffineTransform(display->getPosition(), toTrail));
            int const order = native->getZOrder();
            if (stroke->getParent() != parent) {
                if (stroke->getParent()) stroke->removeFromParentAndCleanup(false);
                parent->addChild(stroke, order);
            } else if (stroke->getZOrder() != order) {
                parent->reorderChild(stroke, order);
            }

            auto& batch = stroke->batch();
            batch.clear();
            auto color = native->getColor();
            ccColor4F const tint{color.r / 255.f, color.g / 255.f, color.b / 255.f,
                                 display->getOpacity() / 255.f};
            float const radius = 3.f * display->m_vehicleSize;
            auto local = [&](CCPoint const& point) {
                auto const delta = point - origin;
                return CCPoint{toTrail.a * delta.x + toTrail.c * delta.y, toTrail.b * delta.x + toTrail.d * delta.y};
            };
            for (size_t i = 1; i < path.samples.size(); ++i)
                batch.segment(local(path.samples[i - 1].position), local(path.samples[i].position), radius, tint);
            stroke->setVisible(!batch.empty());
            return !batch.empty();
        }
    }

    void reset() {
        for (auto& path : paths) {
            if (path.stroke && path.stroke->getParent()) path.stroke->removeFromParentAndCleanup(false);
            path = {};
        }
        owner = nullptr;
    }

    void sample(PlayLayer* playing) {
        if (owner.lock().data() != playing) {
            reset();
            owner = playing;
        }
        paths[0].sample(playing->m_player1);
        paths[1].sample(playing->m_gameState.m_isDualMode ? playing->m_player2 : nullptr);
    }

    Pass::Pass(PlayLayer* playing, PlayLayer* displayed, bool enabled) {
        if (!enabled || owner.lock().data() != playing) return;
        bool const layout = playing == displayed;
        for (int i = 0; i < 2; ++i) {
            if (i && !(playing->m_gameState.m_isDualMode && displayed->m_gameState.m_isDualMode)) break;
            auto* real = i ? playing->m_player2 : playing->m_player1;
            auto* target = i ? displayed->m_player2 : displayed->m_player1;
            if (!real || !real->m_isDart || real->m_isDead || !target) continue;
            if (!layout && (target->m_isHidden || !target->isVisible() || !target->getOpacity())) continue;
            auto* native = target->m_waveTrail;
            if (!native) continue;
            if (prepare(paths[i], target) && native->isVisible()) {
                hidden[i] = native;
                native->setVisible(false);
            }
        }
    }

    Pass::~Pass() {
        for (auto& path : paths)
            if (path.stroke) path.stroke->setVisible(false);
        for (auto* native : hidden)
            if (native) native->setVisible(true);
    }
}
