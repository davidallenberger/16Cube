#pragma once
// Saving the messages people send, and the owner page's PIN. No hardware here,
// so tests/saved_messages_test.cpp runs it all. WebRemote.cpp supplies the
// flash, the clock and the locking.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace SavedMessages {

constexpr size_t MAX_BODY = 240;  // MessageLogic::MAX_WIRE without its MAX_HEAD

// Plain copy: runs while the caller holds a spinlock, where the printf family
// (which may take a lock of its own) must not. room includes the final 0.
inline void copyBody(char *to, size_t room, const char *from) {
    size_t n = 0;
    while (n + 1 < room && from[n]) {
        to[n] = from[n];
        ++n;
    }
    to[n] = 0;
}

// The words of a page message, "msg:<size>:<color>:<background>:<palette>:<body>".
// nullptr if it is not one, or holds anything but plain characters.
inline const char *bodyOf(const char *msg) {
    if (strncmp(msg, "msg:", 4) && strncmp(msg, "now:", 4)) return nullptr;
    const char *p = msg + 4;
    for (int i = 0; i < 4; ++i) { // four numbers of one or two digits
        const char *from = p;
        while (*p >= '0' && *p <= '9' && p - from < 2) ++p;
        if (p == from || *p++ != ':') return nullptr;
    }
    const size_t n = strlen(p);
    if (!n || n > MAX_BODY) return nullptr;
    for (const char *c = p; *c; ++c)
        if (uint8_t(*c) < 32 || uint8_t(*c) > 126) return nullptr;
    return p;
}

// ---- What to save while someone types ----
// The page sends the whole text again on every keystroke. Save it once: when
// Send is tapped, when typing rests, when it is taken down, or when it is
// mostly deleted to write something else.
constexpr uint32_t REST_MS = 20000;

class Typing {
public:
    template <class Save> void typed(const char *body, uint32_t ms, Save save) {
        const size_t n = strlen(body), longest = strlen(best_);
        // Deleting from the end adds nothing new to save.
        const bool shorter = !strncmp(now_, body, n);
        const bool another = n * 2 < longest || (longest && body[0] != best_[0]);
        if (fresh_ && another) {
            keep(best_, save);
            fresh_ = false;
        }
        if (!shorter) {
            if (!fresh_ || n >= strlen(best_)) copy(best_, body);
            fresh_ = true;
        } else if (!fresh_) {
            copy(best_, body);
        }
        copy(now_, body);
        at_ = ms;
    }
    template <class Save> void sent(const char *body, uint32_t ms, Save save) {
        keep(body, save);
        copy(now_, body);
        copy(best_, body);
        fresh_ = false;
        at_ = ms;
    }
    template <class Save> void rest(uint32_t ms, Save save) {
        if (!fresh_ || uint32_t(ms - at_) < REST_MS) return;
        keep(now_, save);
        copy(best_, now_);
        fresh_ = false;
    }
    // Taken down, or the link dropped: then the page may send it again.
    template <class Save> void ended(bool takenDown, Save save) {
        if (fresh_) keep(now_, save);
        now_[0] = best_[0] = 0;
        fresh_ = false;
        if (takenDown) last_[0] = 0;
    }
    void forget() {
        now_[0] = best_[0] = last_[0] = 0;
        fresh_ = false;
    }

private:
    static void copy(char *to, const char *from) { copyBody(to, MAX_BODY + 1, from); }
    template <class Save> void keep(const char *body, Save save) {
        if (!body[0] || !strcmp(body, last_)) return;  // Send tapped again
        copy(last_, body);
        save(body);
    }
    char now_[MAX_BODY + 1] = "", best_[MAX_BODY + 1] = "", last_[MAX_BODY + 1] = "";
    bool fresh_ = false;  // now_ holds something not saved yet
    uint32_t at_ = 0;
};

// ---- The log in flash ----
// Flash::data (mapped memory), size, write(at, bytes, n), erase(at, n).
//
// Erasing takes the LEDs' time, so it happens only in begin(), before they
// start. Afterwards flash is only added to, a record at a time. The first
// sector holds what must be remembered: which build made this log, a mark for
// each time saving was switched (odd = on), and where each clearing happened.
template <class Flash> class Log {
public:
    static constexpr uint32_t MAX_MESSAGES = 3000;
    static constexpr uint32_t DATA = 4096, MAGIC = 0x3147534D, RECORD = 0xC0B1;
    static constexpr uint32_t SWITCHES = 500, CLEARS = 400, BLANK = 0xFFFFFFFF;
    static constexpr uint32_t BUILD = 16, MAX_RECORD = 12 + ((MAX_BODY + 3) & ~size_t(3));

    explicit Log(Flash &flash) : f(flash) {}

    // Before the LEDs start. A log from another build is deleted.
    bool begin(const char (&build)[BUILD]) {
        memcpy(build_, build, BUILD);
        ready_ = false;
        count_ = 0;
        if (word(0) != MAGIC || memcmp(f.data + 4, build, BUILD)) return ready_ = wipe(false);
        switches_ = used(SWITCH_AT, SWITCHES);
        clears_ = used(CLEAR_AT, CLEARS);
        const bool on = switches_ & 1;
        first_ = clears_ ? word(CLEAR_AT + 4 * (clears_ - 1)) : uint32_t(DATA);
        if (first_ < DATA || first_ > f.size || first_ % 4) return ready_ = wipe(false);
        uint32_t at = first_, time;
        const char *body;
        size_t n;
        while (next(at, f.size, time, body, n)) ++count_;
        end_ = afterLastWritten();
        // Everything was cleared: the space is erased now.
        if (!count_ && end_ > DATA) return ready_ = wipe(on);
        // Some came after the clearing: blot out the ones before it.
        if (first_ > DATA && !blot(first_)) return false;
        return ready_ = true;
    }

    bool ready() const { return ready_; }
    bool saving() const { return ready_ && (switches_ & 1); }
    uint32_t count() const { return count_; }
    bool full() const { return count_ >= MAX_MESSAGES || end_ + MAX_RECORD > f.size; }
    uint32_t first() const { return first_; }
    uint32_t end() const { return end_; }

    // From here on: one short write each, between two frames.
    bool setSaving(bool on) {
        if (!ready_ || on == saving()) return ready_;
        if (switches_ >= SWITCHES) return false;
        const uint32_t mark = 0;
        if (!put(SWITCH_AT + 4 * switches_, &mark, 4)) return false;
        ++switches_;
        return true;
    }
    bool clear() {
        if (!ready_) return false;
        if (first_ == end_) return true;
        if (clears_ >= CLEARS) return false;
        const uint32_t to = end_;
        if (!put(CLEAR_AT + 4 * clears_, &to, 4)) return false;
        ++clears_;
        first_ = end_;
        count_ = 0;
        return true;
    }
    bool add(uint32_t time, const char *body) {
        const size_t n = strlen(body);
        if (!saving() || full() || !n || n > MAX_BODY) return false;
        uint32_t record[MAX_RECORD / 4];
        memset(record, 0xFF, sizeof(record));
        record[0] = RECORD | uint32_t(n) << 16;
        record[1] = time;
        memcpy(record + 3, body, n);
        record[2] = check(record, body, n);
        const uint32_t room = 12 + ((uint32_t(n) + 3) & ~3u), at = end_;
        end_ += room;  // even a failed write has used its space
        if (!put(at, record, room)) return false;
        ++count_;
        return true;
    }

    // The next message at or after `at`, before `end`. Skips a record cut
    // short by a power loss.
    bool next(uint32_t &at, uint32_t end, uint32_t &time, const char *&body, size_t &n) const {
        for (; at + 12 <= end; at += 4) {
            const uint32_t head = word(at);
            if (head == BLANK && blankFor(at, MAX_RECORD)) return false;
            n = head >> 16;
            const uint32_t room = 12 + ((uint32_t(n) + 3) & ~3u);
            if ((head & 0xFFFF) != RECORD || !n || n > MAX_BODY || at + room > end) continue;
            uint32_t record[2] = {head, word(at + 4)};
            body = reinterpret_cast<const char *>(f.data + at + 12);
            if (check(record, body, n) != word(at + 8)) continue;
            time = record[1];
            at += room;
            return true;
        }
        return false;
    }

private:
    static constexpr uint32_t SWITCH_AT = 4 + BUILD, CLEAR_AT = SWITCH_AT + 4 * SWITCHES;
    static constexpr uint32_t BLOCK = 65536;
    static_assert(CLEAR_AT + 4 * CLEARS <= DATA, "the first sector holds it all");

    uint32_t word(uint32_t at) const {
        uint32_t v;
        memcpy(&v, f.data + at, 4);
        return v;
    }
    uint32_t used(uint32_t at, uint32_t most) const {
        uint32_t n = 0;
        while (n < most && word(at + 4 * n) != BLANK) ++n;
        return n;
    }
    bool blankFor(uint32_t at, uint32_t n) const {
        for (; n && at < f.size; at += 4, n -= n < 4 ? n : 4)
            if (word(at) != BLANK) return false;
        return true;
    }
    uint32_t afterLastWritten() const {
        uint32_t at = f.size;
        while (at > DATA && word(at - 4) == BLANK) at -= 4;
        return at;
    }
    static uint32_t check(const uint32_t *head, const char *body, size_t n) {
        uint32_t h = 2166136261u;
        const uint8_t *p = reinterpret_cast<const uint8_t *>(head);
        for (int i = 0; i < 8; ++i) h = (h ^ p[i]) * 16777619u;
        for (size_t i = 0; i < n; ++i) h = (h ^ uint8_t(body[i])) * 16777619u;
        return h;
    }
    // Written, and there when read back.
    bool put(uint32_t at, const void *bytes, uint32_t n) {
        return f.write(at, bytes, n) && !memcmp(f.data + at, bytes, n);
    }
    // Last block first: if the power goes halfway, the first sector still
    // says what to do at the next start.
    bool wipe(bool on) {
        for (uint32_t at = f.size; at;) {
            const uint32_t n = at % BLOCK ? at % BLOCK : uint32_t(BLOCK);
            at -= n;
            if (!blankFor(at, n) && (!f.erase(at, n) || !blankFor(at, n))) return false;
        }
        const uint32_t mark = 0, magic = MAGIC;
        switches_ = clears_ = count_ = 0;
        first_ = end_ = DATA;
        if (on) {
            if (!put(SWITCH_AT, &mark, 4)) return false;
            switches_ = 1;
        }
        return put(4, build_, BUILD) && put(0, &magic, 4);
    }
    bool blot(uint32_t to) {
        static const uint32_t zeros[64] = {};
        for (uint32_t at = DATA; at < to;) {
            const uint32_t n = to - at < sizeof(zeros) ? to - at : uint32_t(sizeof(zeros));
            if (memcmp(f.data + at, zeros, n) && !put(at, zeros, n)) return false;
            at += n;
        }
        return true;
    }

    Flash &f;
    char build_[BUILD] = {};
    bool ready_ = false;
    volatile uint32_t count_ = 0, first_ = DATA, end_ = DATA;
    uint32_t switches_ = 0, clears_ = 0;
};
template <class Flash> constexpr uint32_t Log<Flash>::MAX_MESSAGES;
template <class Flash> constexpr uint32_t Log<Flash>::DATA;
template <class Flash> constexpr uint32_t Log<Flash>::BLANK;
template <class Flash> constexpr uint32_t Log<Flash>::RECORD;
template <class Flash> constexpr uint32_t Log<Flash>::MAX_RECORD;

// ---- The owner page's PIN ----
// The right PIN earns the phone a pass: 32 random hex digits in a cookie, good
// for 12 hours or until the cube is switched off. After five wrong tries
// nobody can try for a minute, then 2, 4, 8 and 15 after each further one;
// passes already given keep working.
class PinGate {
public:
    static constexpr uint32_t PASS_MS = 12UL * 3600 * 1000;
    static constexpr int PASSES = 4, LENGTH = 32, FREE_TRIES = 5;

    // Seconds until the next try is allowed, 0 = now.
    uint32_t wait(uint32_t ms) {
        if (waitMs_ && uint32_t(ms - since_) >= waitMs_) waitMs_ = 0;
        return waitMs_ ? (waitMs_ - uint32_t(ms - since_) + 999) / 1000 : 0;
    }
    bool tryPin(const char *given, const char *pin, uint32_t ms) {
        if (wait(ms)) return false;
        // The same time for every wrong PIN.
        const size_t n = strlen(pin), g = strlen(given);
        uint8_t differs = g != n;
        for (size_t i = 0; i < n; ++i) differs |= uint8_t(pin[i] ^ (i < g ? given[i] : 0));
        if (!differs) {
            wrong_ = 0;
            return true;
        }
        if (wrong_ < 255) ++wrong_;
        if (wrong_ >= FREE_TRIES) {
            const int k = wrong_ - FREE_TRIES;
            waitMs_ = 60000UL * (k > 3 ? 15 : 1 << k);
            since_ = ms;
        }
        return false;
    }
    // Four random words make a pass; the oldest one makes room.
    const char *give(const uint32_t (&random)[4], uint32_t ms) {
        expire(ms);
        Pass *to = &passes_[0];
        for (Pass &p : passes_) {
            if (!p.text[0]) {
                to = &p;
                break;
            }
            if (uint32_t(ms - p.since) > uint32_t(ms - to->since)) to = &p;
        }
        for (int i = 0; i < LENGTH; ++i) to->text[i] = "0123456789abcdef"[random[i / 8] >> (28 - i % 8 * 4) & 15];
        to->text[LENGTH] = 0;
        to->since = ms;
        return to->text;
    }
    // Is a good pass in this Cookie header?
    bool allowed(const char *cookies, uint32_t ms) { return find(cookies, ms) != nullptr; }
    void giveUp(const char *cookies, uint32_t ms) {
        if (Pass *p = find(cookies, ms)) p->text[0] = 0;
    }
    // Call now and then: also keeps old passes from outliving the clock's wrap.
    bool anyLeft(uint32_t ms) {
        expire(ms);
        for (const Pass &p : passes_) if (p.text[0]) return true;
        return false;
    }

private:
    struct Pass {
        char text[LENGTH + 1] = "";
        uint32_t since = 0;
    };
    void expire(uint32_t ms) {
        for (Pass &p : passes_) if (p.text[0] && uint32_t(ms - p.since) >= PASS_MS) p.text[0] = 0;
    }
    Pass *find(const char *cookies, uint32_t ms) {
        expire(ms);
        while ((cookies = strstr(cookies, "cubina="))) {
            cookies += 7;
            if (strlen(cookies) < size_t(LENGTH)) return nullptr;
            for (Pass &p : passes_) {
                if (!p.text[0]) continue;
                uint8_t differs = 0;
                for (int i = 0; i < LENGTH; ++i) differs |= uint8_t(p.text[i] ^ cookies[i]);
                if (!differs && (!cookies[LENGTH] || cookies[LENGTH] == ';')) return &p;
            }
        }
        return nullptr;
    }
    Pass passes_[PASSES];
    int wrong_ = 0;
    uint32_t waitMs_ = 0, since_ = 0;
};

}  // namespace SavedMessages
