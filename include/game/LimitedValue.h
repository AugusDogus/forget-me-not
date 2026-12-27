#ifndef GAME_LIMITED_VALUE_H
#define GAME_LIMITED_VALUE_H

template <class T> struct LimitedValue {
    T value;
    T maximum;
    T minimum;

    explicit LimitedValue(T limit) {
        minimum = 0;
        maximum = limit;
        Set(0);
    }

    void Set(T amount) {
        value = amount;
        if (value < minimum) {
            value = minimum;
        } else if (maximum < value) {
            value = maximum;
        }
    }
};

#endif
