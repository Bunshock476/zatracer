#pragma once

typedef struct Interval {
    float min;
    float max;
} Interval;

#define INTERVAL_INIT(min, max) (Interval){min, max}

inline bool interval_surrounds(Interval iv, float x) {
    return iv.min < x && x < iv.max;
}

inline bool interval_contains(Interval iv, float x) {
    return iv.min <= x && x <= iv.max;
}

inline float interval_size(Interval iv) {
    return iv.max - iv.min;
}

inline float interval_clamp(Interval iv, float x) {
    if (x < iv.min) return iv.min;
    if (x > iv.max) return iv.max;
    return x;
}
