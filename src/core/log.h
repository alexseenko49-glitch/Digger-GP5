// core/log.h — thin logging wrappers over raylib TraceLog.
#pragma once
#include "raylib.h"

#define LOGI(...) TraceLog(LOG_INFO, __VA_ARGS__)
#define LOGW(...) TraceLog(LOG_WARNING, __VA_ARGS__)
#define LOGE(...) TraceLog(LOG_ERROR, __VA_ARGS__)
