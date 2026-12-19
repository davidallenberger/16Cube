#pragma once
// Pellet Chase 2D rules, without drawing or hardware, so the host test can
// play them. One open face with no walls: every light is a pellet, and going
// off one edge comes back on the other side. Eat them all; keep away from the
// three chasers. A big pellet turns them timid for a while.
#include <stdint.h>

template <int W, int H>
class PelletLogic {
  public:
    enum class Event : uint8_t { None, Lost, Won, Caught };
    static constexpr int CHASERS = 3;
    static constexpr uint32_t PLAYER_MS = 165;
    static constexpr uint32_t TIMID_MS = 6000;
    static constexpr uint32_t REST_MS = 2500;  // a caught chaser sits out

    struct Chaser {
        int8_t u, z, du, dz;
        uint32_t movedMs, restUntil;
        bool resting, timid;
    };
    Chaser chasers[CHASERS];
    int8_t u, z, du, dz;
    int left;

    // cells: W x H bytes, owned by the caller. 0 eaten, 1 pellet, 2 big.
    explicit PelletLogic(uint8_t *cells) : cell(cells) {}
    uint8_t at(int cu, int cz) const { return cell[cz * W + cu]; }

    void startLevel(int newLevel, uint32_t now, uint32_t seed) {
        level = newLevel;
        rng = seed ? seed : 1;
        left = W * H;
        for (int i = 0; i < W * H; ++i) cell[i] = 1;
        const int us[2] = {W / 5, W - 1 - W / 5}, zs[2] = {H / 5, H - 1 - H / 5};
        for (int a = 0; a < 2; ++a) for (int b = 0; b < 2; ++b) cell[zs[b] * W + us[a]] = 2;
        startLife(now);
    }
    // Pellets stay eaten; everyone goes back to their places and waits for
    // the player's first move.
    void startLife(uint32_t now) {
        u = W / 2; z = H / 4; du = dz = 0;
        eat(now);
        timidOn = false;
        for (int i = 0; i < CHASERS; ++i) {
            chasers[i] = Chaser();
            place(i);
            chasers[i].movedMs = now;
        }
        movedMs = now;
    }

    void turn(int8_t ndu, int8_t ndz) { if (ndu || ndz) { du = ndu; dz = ndz; } }
    bool waiting() const { return !du && !dz; }
    bool timid(const Chaser &c, uint32_t now) const { return c.timid && timidLeft(now) > 0; }
    uint32_t timidLeft(uint32_t now) const {
        const uint32_t gone = now - timidMs;
        return timidOn && gone < TIMID_MS ? TIMID_MS - gone : 0;
    }
    // 260 ms a step at level 1, 15 less each level, never as fast as you.
    uint32_t chaserMs() const { const int ms = 275 - 15 * level; return ms < 185 ? 185 : ms; }

    Event tick(uint32_t now) {
        if (waiting()) {
            movedMs = now;
            for (Chaser &c : chasers) c.movedMs = now;
            return Event::None;
        }
        Event result = Event::None;
        if (uint32_t(now - movedMs) >= PLAYER_MS) {
            movedMs = now;
            u = int8_t((u + du + W) % W);
            z = int8_t((z + dz + H) % H);
            eat(now);
            const Event e = meet(now);
            if (e == Event::Lost) return e;
            if (e != Event::None) result = e;
            if (!left) return Event::Won;
        }
        for (int i = 0; i < CHASERS; ++i) {
            Chaser &c = chasers[i];
            if (c.resting) {
                if (int32_t(now - c.restUntil) < 0) continue;
                c.resting = c.timid = false;
                place(i);
                c.movedMs = now;
            }
            const uint32_t ms = timid(c, now) ? chaserMs() * 3 / 2 : chaserMs();
            if (uint32_t(now - c.movedMs) < ms) continue;
            c.movedMs = now;
            step(i, now);
            const Event e = meet(now);
            if (e == Event::Lost) return e;
            if (e != Event::None) result = e;
        }
        return result;
    }

    // Shortest way from a to b on an axis that wraps.
    static int delta(int a, int b, int size) {
        const int d = ((b - a) % size + size) % size;
        return d > size / 2 ? d - size : d;
    }

  private:
    uint8_t *cell;
    int level = 1;
    uint32_t movedMs = 0, timidMs = 0, rng = 1;
    bool timidOn = false;

    uint32_t random() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }

    void place(int i) {
        // Along the row farthest from where the player starts (it wraps).
        chasers[i].u = int8_t((W / 2 + (i - 1) * (W / 3) + W) % W);
        chasers[i].z = int8_t((H / 4 + H / 2) % H);
        // Not on top of the player.
        if (dist(chasers[i], u, z) < 4) chasers[i].z = int8_t((z + H / 2) % H);
    }
    static int dist(const Chaser &c, int tu, int tz) {
        const int a = delta(c.u, tu, W), b = delta(c.z, tz, H);
        return (a < 0 ? -a : a) + (b < 0 ? -b : b);
    }
    void eat(uint32_t now) {
        uint8_t &c = cell[z * W + u];
        if (!c) return;
        --left;
        if (c == 2) {
            timidOn = true;
            timidMs = now;
            for (Chaser &x : chasers) if (!x.resting) x.timid = true;
        }
        c = 0;
    }
    Event meet(uint32_t now) {
        Event result = Event::None;
        for (Chaser &c : chasers) {
            if (c.resting || c.u != u || c.z != z) continue;
            if (!timid(c, now)) return Event::Lost;
            c.resting = true;
            c.restUntil = now + REST_MS;
            result = Event::Caught;
        }
        return result;
    }
    void step(int i, uint32_t now) {
        Chaser &c = chasers[i];
        const bool shy = timid(c, now);
        // 0 goes straight for you, 1 aims ahead of you, 2 wanders and only
        // sometimes hunts.
        int tu = u, tz = z;
        if (i == 1) { tu = u + 4 * du; tz = z + 4 * dz; }
        const bool wander = i == 2 && random() % 3;
        static const int8_t D[4][2] = {{0, 1}, {1, 0}, {0, -1}, {-1, 0}};
        int best = -1, bestScore = 0;
        for (int k = 0; k < 4; ++k) {
            if (D[k][0] == -c.du && D[k][1] == -c.dz && (c.du || c.dz) && !shy) continue;  // no U-turns
            Chaser n = c;
            n.u = int8_t((c.u + D[k][0] + W) % W);
            n.z = int8_t((c.z + D[k][1] + H) % H);
            bool taken = false;
            for (int j = 0; j < CHASERS; ++j) {
                taken |= j != i && !chasers[j].resting && chasers[j].u == n.u && chasers[j].z == n.z;
            }
            if (taken) continue;
            int score = wander ? int(random() % 64) : dist(n, tu, tz) * 4 + int(random() % 4);
            if (shy) score = -dist(n, u, z);
            if (best < 0 || score < bestScore) { best = k; bestScore = score; }
        }
        if (best < 0) return;
        c.du = D[best][0]; c.dz = D[best][1];
        c.u = int8_t((c.u + c.du + W) % W);
        c.z = int8_t((c.z + c.dz + H) % H);
    }
};
