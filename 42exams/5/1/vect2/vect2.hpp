#pragma once
#include <iostream>

class vect2 {
    int x, y;
public:
    vect2(int x = 0, int y = 0) : x(x), y(y) {}

    int& operator[](int i) { return i ? y : x; }
    int operator[](int i) const { return i ? y : x; }

    vect2 operator-() const { return vect2(-x, -y); }
    vect2 operator+(const vect2& v) const { return vect2(x + v.x, y + v.y); }
    vect2 operator-(const vect2& v) const { return vect2(x - v.x, y - v.y); }
    vect2 operator*(const vect2& v) const { return vect2(x * v.x, y * v.y); }
    vect2 operator*(int n) const { return vect2(x * n, y * n); }

    vect2& operator+=(const vect2& v) { x += v.x; y += v.y; return *this; }
    vect2& operator-=(const vect2& v) { x -= v.x; y -= v.y; return *this; }
    vect2& operator*=(const vect2& v) { x *= v.x; y *= v.y; return *this; }
    vect2& operator*=(int n) { x *= n; y *= n; return *this; }

    vect2& operator++() { ++x; ++y; return *this; }
    vect2 operator++(int) { vect2 t = *this; ++*this; return t; }
    vect2& operator--() { --x; --y; return *this; }
    vect2 operator--(int) { vect2 t = *this; --*this; return t; }

    bool operator==(const vect2& v) const { return x == v.x && y == v.y; }
    bool operator!=(const vect2& v) const { return !(*this == v); }
};

inline vect2 operator*(int n, const vect2& v) { return v * n; }
inline std::ostream& operator<<(std::ostream& os, const vect2& v) { return os << "{" << v[0] << ", " << v[1] << "}"; }
