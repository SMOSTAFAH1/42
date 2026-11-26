#pragma once
#include "searchable_bag.hpp"

class set {
    searchable_bag &bag;
    set();
    set(const set&);
    set& operator=(const set&);
public:
    set(searchable_bag &b) : bag(b) {}
    ~set() {}

    bool has(int v) const { return bag.has(v); }
    void insert(int v) { if (!has(v)) bag.insert(v); }
    void insert(int *arr, int s) { for (int i = 0; i < s; i++) insert(arr[i]); }
    void print() const { bag.print(); }
    void clear() { bag.clear(); }
    const searchable_bag& get_bag() { return bag; }
};
