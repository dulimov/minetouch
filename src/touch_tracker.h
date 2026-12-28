#pragma once
// Standalone, unit-testable Android multi-pointer event state machine.
// Actions correspond to android/input.h AMOTION_EVENT_ACTION_* constants.
#include <algorithm>
#include <cstdint>
#include <vector>

namespace mcpe {
constexpr int kMaxPointers = 8; // GAMEACTIVITY_MAX_NUM_POINTERS_IN_MOTION_EVENT
constexpr int kDown = 0, kUp = 1, kMove = 2, kCancel = 3;
constexpr int kPointerDown = 5, kPointerUp = 6;
constexpr int kPointerIndexShift = 8;

struct TouchPoint {
    int64_t source; // Incoming SDL/EGLUT contact ID
    int32_t id;     // Android pointer ID (stable during this contact)
    float x, y;
};
struct TouchFrame {
    int32_t action = kCancel;
    std::vector<TouchPoint> points;
};

class TouchTracker {
    std::vector<TouchPoint> active_;
    int32_t freeId() const {
        for (int32_t id=0; id<32; ++id) {
            if (std::none_of(active_.begin(), active_.end(), [id](const auto &p) { return p.id==id; }))
                return id;
        }
        return -1;
    }
    auto find(int64_t source) {
        return std::find_if(active_.begin(), active_.end(), [source](const auto &p) { return p.source==source; });
    }
    static bool same(float a, float b) { return a == b; }
public:
    const std::vector<TouchPoint>& active() const { return active_; }

    bool down(int64_t source, float x, float y, TouchFrame &f) {
        if (find(source)!=active_.end()) return false; // duplicate DOWN must not orphan previous contact
        if (active_.size()>=kMaxPointers) return false;
        const int32_t id=freeId();
        if (id<0) return false;
        const int32_t index=static_cast<int32_t>(active_.size());
        active_.push_back({source,id,x,y});
        f.points=active_;
        f.action=(index==0 ? kDown : (kPointerDown | (index<<kPointerIndexShift)));
        return true;
    }

    bool move(int64_t source, float x, float y, TouchFrame &f) {
        auto it=find(source);
        if (it==active_.end()) return false;
        it->x=x; it->y=y;
        f.action=kMove;
        f.points=active_;
        return true;
    }

    bool up(int64_t source, float x, float y, TouchFrame &f) {
        auto it=find(source);
        if (it==active_.end()) return false;
        const int32_t index=static_cast<int32_t>(it-active_.begin());
        it->x=x; it->y=y;
        f.action=active_.size()==1 ? kUp : (kPointerUp | (index<<kPointerIndexShift));
        f.points=active_; // Include released pointer BEFORE removing it
        active_.erase(it);
        return true;
    }

    bool cancel(TouchFrame &f) {
        if (active_.empty()) return false;
        f.action=kCancel;
        f.points=active_;
        active_.clear();
        return true;
    }
};
} // namespace mcpe
