# Sorting algorithms

Nine sorting algorithms in C++20, each a function over `std::span`.

Comparison sorts, templates that work on any totally ordered type:
bubble, insertion, selection, merge, quick and heap sort.

Non-comparison sorts, tied to a concrete key type:

- counting sort on `int`, O(n + k) with k the value range
- radix sort on `int`, LSD base 256, four stable passes, sign bit flipped so negatives order correctly
- bucket sort on `double` in [0, 1), n buckets each finished with insertion sort

The program sorts random ints, sorted ints, an empty range, strings and
uniform doubles with every applicable algorithm and checks the result
against `std::sort`.

Build: `build.bat`, or `cl /EHsc /std:c++20 /W4 /O2 sorting.cpp`.
