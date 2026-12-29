#include <jni.h>
#include <memory>
#include "../../battle/encounter.h"

namespace {
using namespace riven;

// FieldBridge serializes JNI calls. A sortie is disposable and never holds
// pointers to the campaign, which applies the final casualty percentages.
struct TacticalField {
    theater::Sortie battle;
    vector<int> selected;
    bool autoplay = false;
    static constexpr int width = 137, height = 73;

    explicit TacticalField(theater::Mission mission) : battle(mission) { select(0, 0); }

    vector<float> terrain() const {
        const auto origin = battle.center - V{68, 40};
        vector<float> out{float(width), float(height), origin.x, origin.z};
        out.reserve(4 + width * height);
        for (int z = 0; z < height; ++z)
            for (int x = 0; x < width; ++x)
                out.push_back(battle.g.nav.height(origin + V{float(x), float(z)}));
        return out;
    }

    bool chosen(int id) const {
        return std::find(selected.begin(), selected.end(), id) != selected.end();
    }
    static bool available(const Entity& e) {
        return e.side == 0 && e.mobile() && e.up();
    }
    void select(int op, int id) {
        auto& g = battle.g;
        auto* match = g.get(id);
        if ((op == 1 || op == 2) && (!match || !available(*match))) return;
        selected.clear();
        for (const auto& e : g.all) {
            if (!available(e)) continue;
            if (op == 0 || (op == 1 && e.id == id) || (op == 2 && e.k == match->k)
                    || (op == 3 && g.idle(e))) selected.push_back(e.id);
        }
    }

    void order(int op, int id, V p) {
        if (battle.done() || op < 0 || op > 10) return;
        auto& g = battle.g;
        autoplay = op == 7;
        if (autoplay) {
            select(0, 0);
            if (g.ticks % (5 * ticksPerSecond)) battle.direct(0);
            return;
        }
        if (op <= 3) {
            select(op, id);
            return;
        }
        int goal = -1, target = 0;
        if (op >= 8) {
            goal = op - 8;
            p = battle.post[goal];
        } else if (op == 5) {
            const auto* depot = g.find(0, Depot);
            p = depot ? depot->p : battle.home[0];
        } else if (op == 4) {
            if (id > 0) {
                const auto* enemy = g.get(id);
                if (!enemy || !enemy->active() || !enemy->side || g.seen(*enemy, 0) != 2) return;
                p = enemy->p;
                target = id;
            } else if (!std::isfinite(p.x) || !std::isfinite(p.z)) return;
        }
        int slot = 0;
        for (int unit : selected) {
            auto* e = g.get(unit);
            if (!e || !available(*e)) continue;
            if (op == 6) {
                e->orders.clear();
                continue;
            }
            auto dest = p + theater::Sortie::formation(slot);
            // Keep the outside members of a formation on the visible field.
            const auto c = battle.center;
            dest = {clamp(dest.x, c.x - 66, c.x + 66), clamp(dest.z, c.z - 38, c.z + 30)};
            if (!target && e->type().domain == Land) dest = g.nav.snapLand(dest, e->p);
            if (g.command(*e, dest, false, target, false, goal)) ++slot;
        }
    }

    vector<float> frame(int steps) {
        auto& g = battle.g;
        for (int i = 0; i < clamp(steps, 0, theater::Sortie::limit) && !battle.done(); ++i) {
            int before = battle.arrived;
            battle.step(autoplay);
            if (autoplay && before != battle.arrived) select(0, 0);
        }
        vector<float> out{float(g.ticks), battle.score[0] * dt, battle.score[1] * dt,
            float(g.winner), float(battle.remaining(0)), float(100 - battle.remaining(1)),
            float(battle.arrived), battle.center.x, battle.center.z};
        out.reserve(20 + g.all.size() * 10 + g.fx.size() * 7);
        for (const auto& post : g.beacons)
            out.insert(out.end(), {post.p.x, post.p.z, float(post.owner)});
        const auto unitCount = out.size();
        out.push_back(0);
        for (const auto& e : g.all) {
            if (!e.active() || (e.side && g.seen(e, 0) != 2)) continue;
            ++out[unitCount];
            out.insert(out.end(), {float(e.id), float(e.side), float(e.model()),
                e.p.x, g.nav.height(e.p) + airY(e.k), e.p.z, e.face,
                clamp(e.hp / e.type().hp, 0.f, 1.f), float(chosen(e.id)), float(e.mobile())});
        }
        const auto shotCount = out.size();
        out.push_back(0);
        for (const auto& f : g.fx) {
            if (f.burst || f.time <= 0) continue;
            // A hit on a friendly unit can originate outside our vision.
            // Avoid revealing a hidden artillery position with its tracer.
            if (f.side && std::none_of(g.all.begin(), g.all.end(), [&](const auto& e) {
                return e.side == f.side && e.active() && g.seen(e, 0) == 2 && sq(e.p - f.a) <= 4;
            })) continue;
            ++out[shotCount];
            out.insert(out.end(), {f.a.x, g.nav.height(f.a) + f.y1, f.a.z,
                f.b.x, g.nav.height(f.b) + f.y2, f.b.z, float(f.side)});
        }
        return out;
    }
};
std::unique_ptr<TacticalField> field;

jfloatArray floats(JNIEnv* env, const vector<float>& values) {
    const auto count = static_cast<jsize>(values.size());
    auto result = env->NewFloatArray(count);
    if (result && count) env->SetFloatArrayRegion(result, 0, count, values.data());
    return result;
}
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_abner_empires_FieldBridge_start(JNIEnv* env, jclass, jint seed, jint terrain,
        jint attack, jint defense, jint era) {
    field.reset();
    if (seed < 1 || terrain < 0 || terrain > 5 || attack < 1 || attack > 999 ||
            defense < 1 || defense > 999 || era < 0 || era > 5)
        return env->NewStringUTF("Invalid field orders. Return to the campaign.");
    try {
        field = std::make_unique<TacticalField>(theater::Mission{seed, terrain, attack, defense, era});
        return env->NewStringUTF("");
    } catch (const std::exception&) {
        return env->NewStringUTF("The battlefield could not be prepared.");
    }
}

extern "C" JNIEXPORT jfloatArray JNICALL
Java_org_abner_empires_FieldBridge_terrain(JNIEnv* env, jclass) {
    try {
        if (field) return floats(env, field->terrain());
    } catch (const std::exception&) { field.reset(); }
    return env->NewFloatArray(0);
}

extern "C" JNIEXPORT jfloatArray JNICALL
Java_org_abner_empires_FieldBridge_frame(JNIEnv* env, jclass, jint steps) {
    try {
        if (field) return floats(env, field->frame(steps));
    } catch (const std::exception&) { field.reset(); }
    return env->NewFloatArray(0);
}

extern "C" JNIEXPORT void JNICALL
Java_org_abner_empires_FieldBridge_order(JNIEnv*, jclass, jint op, jint id, jfloat x, jfloat z) {
    try {
        if (field) field->order(op, id, {x, z});
    } catch (const std::exception&) { field.reset(); }
}

extern "C" JNIEXPORT void JNICALL
Java_org_abner_empires_FieldBridge_close(JNIEnv*, jclass) {
    field.reset();
}
