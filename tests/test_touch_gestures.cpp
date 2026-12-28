// Жестовый тест: tap / drag (свайп списка) / release / два пальца / cancel.
//
// Проверяет ровно то, что уходит в игру: последовательность
// GameActivityMotionEvent от TouchTracker + GestureClock + fillTouchMotionEvent.
// Именно на eventTime/downTime/action/pointer index/ui-toolType опирается UI
// Minecraft, тогда как движение в мире читает только координаты.
//
// Сборка: ANDROID_SUPPORT_INCLUDE=<...>/include tests/run-touch-event-test.sh
#include <cstdio>

#include "touch_event.h"

static int failures = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);           \
            ++failures;                                                          \
        }                                                                        \
    } while (0)

namespace {

using namespace mcpe;

// Эмулятор клиента: 16 мс между событиями, как реальный поток касаний.
struct Sender {
    TouchTracker tracker;
    GestureClock clock;
    int64_t now = 1000000000;

    bool send(bool down, bool up, bool cancel, int64_t src, float x, float y,
              GameActivityMotionEvent &out) {
        now += 16000000;
        TouchFrame f;
        bool ok = down ? tracker.down(src, x, y, f)
                       : up ? tracker.up(src, x, y, f)
                            : cancel ? tracker.cancel(f) : tracker.move(src, x, y, f);
        if (!ok) return false;
        fillTouchMotionEvent(out, f, now, clock.onEvent(f.action, now));
        return true;
    }
    bool down(int64_t s, float x, float y, GameActivityMotionEvent &o) { return send(true, false, false, s, x, y, o); }
    bool move(int64_t s, float x, float y, GameActivityMotionEvent &o) { return send(false, false, false, s, x, y, o); }
    bool up(int64_t s, float x, float y, GameActivityMotionEvent &o) { return send(false, true, false, s, x, y, o); }
    bool cancel(GameActivityMotionEvent &o) { return send(false, false, true, 0, 0, 0, o); }
};

constexpr int kPointerIndexShift = 8;

void testTap() {
    Sender s;
    GameActivityMotionEvent down{}, up{}, again{};
    CHECK(s.down(1, 1000.0f, 800.0f, down));
    CHECK(down.action == kDown);
    CHECK(down.pointerCount == 1);
    CHECK(down.eventTime == down.downTime);          // нажатие начинается «сейчас»
    CHECK(down.pointers[0].toolType == AMOTION_EVENT_TOOL_TYPE_FINGER);
    CHECK(down.pointers[0].axisValues[AMOTION_EVENT_AXIS_PRESSURE] == 1.0f);

    CHECK(s.up(1, 1002.0f, 801.0f, up));
    CHECK(up.action == kUp);
    CHECK(up.pointerCount == 1);
    CHECK(up.downTime == down.downTime);             // downTime не переписан
    CHECK(up.eventTime - up.downTime == 16000000);   // длительность нажатия 16 мс

    // Новый тап после release — новый жест, а не продолжение старого.
    CHECK(s.down(2, 500.0f, 500.0f, again));
    CHECK(again.downTime == again.eventTime);
    CHECK(again.downTime != down.downTime);
}

void testDrag() {
    Sender s;
    GameActivityMotionEvent ev{}, prev{};
    CHECK(s.down(1, 1024.0f, 900.0f, prev));
    const int64_t downTime = prev.downTime;

    const float ys[] = {820.0f, 700.0f, 560.0f, 380.0f};
    for (float y : ys) {
        CHECK(s.move(1, 1024.0f, y, ev));
        CHECK(ev.action == kMove);
        CHECK(ev.pointerCount == 1);
        CHECK(ev.downTime == downTime);              // жест один
        CHECK(ev.eventTime > prev.eventTime);        // время монотонно — нужен velocity
        CHECK(ev.pointers[0].axisValues[AMOTION_EVENT_AXIS_Y] == y);
        prev = ev;
    }

    GameActivityMotionEvent up{};
    CHECK(s.up(1, 1024.0f, 300.0f, up));
    CHECK(up.action == kUp);
    CHECK(up.downTime == downTime);
    CHECK(up.pointers[0].axisValues[AMOTION_EVENT_AXIS_Y] == 300.0f);
}

void testTwoFingers() {
    Sender s;
    GameActivityMotionEvent d1{}, d2{}, mv{}, up1{}, mv2{}, up2{};
    CHECK(s.down(10, 300.0f, 400.0f, d1));
    CHECK(d1.action == kDown);
    const int64_t downTime = d1.downTime;

    CHECK(s.down(11, 700.0f, 900.0f, d2));
    CHECK(d2.action == (kPointerDown | (1 << kPointerIndexShift)));
    CHECK(d2.pointerCount == 2);
    CHECK(d2.downTime == downTime);

    CHECK(s.move(10, 310.0f, 380.0f, mv));
    CHECK(mv.action == kMove);
    CHECK(mv.pointerCount == 2);
    CHECK(mv.downTime == downTime);
    CHECK(mv.pointers[0].axisValues[AMOTION_EVENT_AXIS_X] == 310.0f);
    CHECK(mv.pointers[1].axisValues[AMOTION_EVENT_AXIS_X] == 700.0f);

    // Отпускаем ПЕРВЫЙ палец: индекс 0, отпущенный указатель ещё в списке.
    CHECK(s.up(10, 315.0f, 375.0f, up1));
    CHECK(up1.action == (kPointerUp | (0 << kPointerIndexShift)));
    CHECK(up1.pointerCount == 2);
    CHECK(up1.downTime == downTime);

    CHECK(s.move(11, 705.0f, 895.0f, mv2));
    CHECK(mv2.action == kMove);
    CHECK(mv2.pointerCount == 1);
    CHECK(mv2.downTime == downTime);

    CHECK(s.up(11, 706.0f, 894.0f, up2));
    CHECK(up2.action == kUp);
    CHECK(up2.pointerCount == 1);
    CHECK(up2.downTime == downTime);

    // После последнего UP жест закрыт: следующее касание — новый downTime.
    GameActivityMotionEvent next{};
    CHECK(s.down(12, 100.0f, 100.0f, next));
    CHECK(next.downTime == next.eventTime);
}

void testCancel() {
    Sender s;
    GameActivityMotionEvent d1{}, d2{}, c{};
    CHECK(s.down(20, 100.0f, 100.0f, d1));
    CHECK(s.down(21, 200.0f, 200.0f, d2));
    CHECK(s.cancel(c));
    CHECK(c.action == kCancel);
    CHECK(c.pointerCount == 2);

    GameActivityMotionEvent next{};
    CHECK(s.down(22, 300.0f, 300.0f, next));
    CHECK(next.action == kDown);
    CHECK(next.downTime == next.eventTime);          // после cancel жест новый
}

// Контракт: потерянный UP нельзя «переиграть» в трекере — повторный DOWN
// отвергается, поэтому слой game-window обязан закрыть старый контакт
// (scripts/patch-gamewindow-lost-up-recovery.py). Проверяем обе половины.
void testLostUpRecovery() {
    Sender s;
    GameActivityMotionEvent d1{}, dup{}, end{}, fresh{};
    CHECK(s.down(30, 400.0f, 400.0f, d1));

    CHECK(!s.down(30, 401.0f, 401.0f, dup));         // дубликат DOWN отвергнут
    CHECK(s.up(30, 401.0f, 401.0f, end));            // закрываем потерянный контакт
    CHECK(end.action == kUp);
    CHECK(s.down(30, 402.0f, 402.0f, fresh));        // теперь DOWN проходит
    CHECK(fresh.action == kDown);
}

} // namespace

int main() {
    testTap();
    testDrag();
    testTwoFingers();
    testCancel();
    testLostUpRecovery();
    if (failures) {
        std::printf("RESULT=fail failures=%d\n", failures);
        return 1;
    }
    std::printf("RESULT=pass\n");
    return 0;
}
