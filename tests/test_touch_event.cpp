// Юнит-тест заполнения GameActivity MotionEvent (src/touch_event.h).
// Собирается на BC-250, где есть android-support-headers.
// Запуск: ANDROID_SUPPORT_INCLUDE=<...>/include tests/run-touch-event-test.sh
#include <cstdio>
#include <cstdlib>

#include "touch_event.h"

static int failures = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);           \
            ++failures;                                                          \
        }                                                                        \
    } while (0)

static mcpe::TouchFrame makeFrame(int32_t action) {
    mcpe::TouchFrame f;
    f.action = action;
    f.points = {{7, 3, 100.0f, 200.0f}};
    return f;
}

int main() {
    using namespace mcpe;

    // 1. Одиночный палец: все поля «настоящего» касания заполнены.
    {
        const TouchFrame f = makeFrame(kDown);
        GameActivityMotionEvent ev;
        fillTouchMotionEvent(ev, f, 1000, 1000);
        CHECK(ev.source == AINPUT_SOURCE_TOUCHSCREEN);
        CHECK(ev.action == kDown);
        CHECK(ev.pointerCount == 1);
        CHECK(ev.eventTime == 1000);
        CHECK(ev.downTime == 1000);
        const GameActivityPointerAxes &p = ev.pointers[0];
        CHECK(p.id == 3);
        CHECK(p.toolType == AMOTION_EVENT_TOOL_TYPE_FINGER);
        CHECK(p.axisValues[AMOTION_EVENT_AXIS_X] == 100.0f);
        CHECK(p.axisValues[AMOTION_EVENT_AXIS_Y] == 200.0f);
        CHECK(p.rawX == 100.0f);
        CHECK(p.rawY == 200.0f);
        CHECK(p.axisValues[AMOTION_EVENT_AXIS_PRESSURE] == 1.0f);
        CHECK(p.axisValues[AMOTION_EVENT_AXIS_SIZE] == 1.0f);
        CHECK(p.axisValues[AMOTION_EVENT_AXIS_TOUCH_MAJOR] == 1.0f);
        CHECK(p.axisValues[AMOTION_EVENT_AXIS_TOUCH_MINOR] == 1.0f);
    }

    // 2. Два пальца: оба помечены FINGER и несут свои координаты.
    {
        TouchFrame f;
        f.action = kPointerDown | (1 << kPointerIndexShift);
        f.points = {{7, 0, 10.0f, 20.0f}, {9, 1, 30.0f, 40.0f}};
        GameActivityMotionEvent ev;
        fillTouchMotionEvent(ev, f, 2000, 1000);
        CHECK(ev.pointerCount == 2);
        CHECK(ev.downTime == 1000);   // downTime не переписывается на втором пальце
        CHECK(ev.pointers[1].id == 1);
        CHECK(ev.pointers[1].toolType == AMOTION_EVENT_TOOL_TYPE_FINGER);
        CHECK(ev.pointers[1].axisValues[AMOTION_EVENT_AXIS_X] == 30.0f);
        CHECK(ev.pointers[1].axisValues[AMOTION_EVENT_AXIS_Y] == 40.0f);
    }

    // 3. Мышь: один указатель, toolType=MOUSE, rawY не подменяется на X.
    {
        GameActivityMotionEvent ev;
        fillMouseMotionEvent(ev, AINPUT_SOURCE_MOUSE, 3, AMOTION_EVENT_ACTION_DOWN, 1, 55.0f, 66.0f, 0.0f, 3000, 3000);
        CHECK(ev.source == AINPUT_SOURCE_MOUSE);
        CHECK(ev.pointerCount == 1);
        CHECK(ev.eventTime == 3000);
        CHECK(ev.pointers[0].toolType == AMOTION_EVENT_TOOL_TYPE_MOUSE);
        CHECK(ev.pointers[0].axisValues[AMOTION_EVENT_AXIS_X] == 55.0f);
        CHECK(ev.pointers[0].axisValues[AMOTION_EVENT_AXIS_Y] == 66.0f);
        CHECK(ev.pointers[0].rawX == 55.0f);
        CHECK(ev.pointers[0].rawY == 66.0f);
    }

    // 4. Прокрутка: VSCROLL попадает в тот же указатель.
    {
        GameActivityMotionEvent ev;
        fillMouseMotionEvent(ev, AINPUT_SOURCE_MOUSE, 3, AMOTION_EVENT_ACTION_SCROLL, 0, 5.0f, 6.0f, -1.0f, 4000, 4000);
        CHECK(ev.pointers[0].axisValues[AMOTION_EVENT_AXIS_VSCROLL] == -1.0f);
    }

    if (failures) {
        std::printf("RESULT=fail failures=%d\n", failures);
        return 1;
    }
    std::printf("RESULT=pass\n");
    return 0;
}
