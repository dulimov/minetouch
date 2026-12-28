#pragma once
// Заполнение GameActivity MotionEvent из нашего TouchFrame.
//
// Чистые функции без SDL/JNI/глобалов: их проверяет tests/test_touch_event.cpp
// на реальных заголовках android/game_activity_events.h.
//
// Зачем: раньше шим заполнял только X/Y, оставляя toolType=UNKNOWN
// (AMOTION_EVENT_TOOL_TYPE_UNKNOWN = 0), AXIS_PRESSURE/SIZE/TOUCH_MAJOR = 0 и
// eventTime=downTime=0. Настоящий GameActivity для пальца отдаёт
// toolType=FINGER и ненулевые pressure/size, а UI Minecraft опирается на
// toolType/pressure и на монотонное eventTime для tap/long-press/velocity.
// Управление в мире читает только позиции, поэтому drag работал, а кнопки
// интерфейса и инвентаря — нет.

#include <cstddef>
#include <cstdint>

#include <android/input.h>
#include <android/game_activity_events.h>

#include "touch_tracker.h"

namespace mcpe {

static_assert(kMaxPointers <= GAMEACTIVITY_MAX_NUM_POINTERS_IN_MOTION_EVENT,
              "touch tracker exceeds GameActivity pointer buffer");
// downTime жеста: фиксируется на первом ACTION_DOWN и не меняется до
// ACTION_UP/ACTION_CANCEL. Android строит на этом продолжительность нажатия
// (tap/long-press) и скорость прокрутки; при downTime=eventTime=0 UI-жесты
// (свайп списка, «нажатие с первого раза») не срабатывают, хотя движение
// персонажа по позициям работает.
class GestureClock {
    int64_t downNs_ = 0;

public:
    // Возвращает downTime (нс) для текущего события action.
    int64_t onEvent(int32_t action, int64_t nowNs) {
        const int32_t masked = action & 0xff; // без pointer index в старших битах
        if (masked == kDown || downNs_ == 0) downNs_ = nowNs;
        const int64_t down = downNs_;
        if (masked == kUp || masked == kCancel) downNs_ = 0;
        return down;
    }
};



// toolType/pressure/size — свойства «настоящего пальца», не зависят от точки.
inline void setFingerPoint(GameActivityPointerAxes &out, int32_t id, float x, float y) {
    out.id = id;
    out.toolType = AMOTION_EVENT_TOOL_TYPE_FINGER;
    out.axisValues[AMOTION_EVENT_AXIS_X] = x;
    out.axisValues[AMOTION_EVENT_AXIS_Y] = y;
    out.axisValues[AMOTION_EVENT_AXIS_PRESSURE] = 1.0f;
    out.axisValues[AMOTION_EVENT_AXIS_SIZE] = 1.0f;
    out.axisValues[AMOTION_EVENT_AXIS_TOUCH_MAJOR] = 1.0f;
    out.axisValues[AMOTION_EVENT_AXIS_TOUCH_MINOR] = 1.0f;
    out.rawX = x;
    out.rawY = y;
}

inline void fillTouchMotionEvent(GameActivityMotionEvent &ev,
                                 const TouchFrame &frame,
                                 int64_t eventTimeNs,
                                 int64_t downTimeNs) {
    ev = GameActivityMotionEvent{};
    ev.source = AINPUT_SOURCE_TOUCHSCREEN;
    ev.action = frame.action;
    ev.eventTime = eventTimeNs;
    ev.downTime = downTimeNs;
    ev.deviceId = 0;
    ev.precisionX = 1.0f;
    ev.precisionY = 1.0f;
    ev.pointerCount = static_cast<uint32_t>(frame.points.size());
    for (size_t i = 0; i < frame.points.size(); ++i) {
        const auto &p = frame.points[i];
        setFingerPoint(ev.pointers[i], p.id, p.x, p.y);
    }
}

// Мышь: одиночный указатель, toolType=MOUSE. Нужна для совместной работы с
// тачем, когда клиент запущен без MCPELAUNCHER_CLIENT_FORCED_INPUT_MODE.
inline void fillMouseMotionEvent(GameActivityMotionEvent &ev,
                                 int32_t source,
                                 int32_t deviceId,
                                 int32_t action,
                                 int32_t buttonState,
                                 float x,
                                 float y,
                                 float scrollY,
                                 int64_t eventTimeNs,
                                 int64_t downTimeNs) {
    ev = GameActivityMotionEvent{};
    ev.source = source;
    ev.deviceId = deviceId;
    ev.action = action;
    ev.buttonState = buttonState;
    ev.eventTime = eventTimeNs;
    ev.downTime = downTimeNs;
    ev.precisionX = 1.0f;
    ev.precisionY = 1.0f;
    ev.pointerCount = 1;
    GameActivityPointerAxes &p = ev.pointers[0];
    setFingerPoint(p, 0, x, y);
    p.toolType = AMOTION_EVENT_TOOL_TYPE_MOUSE;
    p.axisValues[AMOTION_EVENT_AXIS_VSCROLL] = scrollY;
    p.axisValues[AMOTION_EVENT_AXIS_PRESSURE] = 1.0f;
}

} // namespace mcpe
