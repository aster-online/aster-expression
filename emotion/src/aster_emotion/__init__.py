"""Stable output indices. The inference backend is still under design."""

from enum import IntEnum


class Emotion(IntEnum):
    NEUTRAL = 0
    HAPPY = 1
    CARING = 2
    SURPRISED = 3
    CURIOUS = 4
    SHY = 5
    PROUD = 6
    SAD = 7
