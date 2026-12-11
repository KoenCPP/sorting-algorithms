// Six classic sorting algorithms on std::span, checked against std::sort.
// Build: cl /EHsc /std:c++20 /W4 /O2 sorting.cpp

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <iostream>
#include <random>
#include <span>
#include <string>
#include <utility>
#include <vector>

// Bubble sort: O(n^2), stable, in place. Stops early once a pass makes no swap.
template <std::totally_ordered T>
void BubbleSort(std::span<T> data)
{
    for (std::size_t end = data.size(); end > 1; --end) {
        bool swapped = false;
        for (std::size_t j = 0; j + 1 < end; ++j)
            if (data[j + 1] < data[j]) {
                std::swap(data[j], data[j + 1]);
                swapped = true;
            }
        if (!swapped) return;
    }
}

// Insertion sort: O(n^2), stable, in place. O(n) on nearly sorted input.
template <std::totally_ordered T>
void InsertionSort(std::span<T> data)
{
    for (std::size_t i = 1; i < data.size(); ++i) {
        T key = std::move(data[i]);
        std::size_t j = i;
        while (j > 0 && key < data[j - 1]) {
            data[j] = std::move(data[j - 1]);
            --j;
        }
        data[j] = std::move(key);
    }
}

// Selection sort: O(n^2), not stable, in place. Always n(n-1)/2 comparisons.
template <std::totally_ordered T>
void SelectionSort(std::span<T> data)
{
    for (std::size_t i = 0; i + 1 < data.size(); ++i) {
        std::size_t minIdx = i;
        for (std::size_t j = i + 1; j < data.size(); ++j)
            if (data[j] < data[minIdx])
                minIdx = j;
        if (minIdx != i) std::swap(data[i], data[minIdx]);
    }
}

// Merge sort: O(n log n), stable, O(n) extra memory.
template <std::totally_ordered T>
void MergeSort(std::span<T> data)
{
    if (data.size() <= 1) return;

    const std::size_t mid = data.size() / 2;
    std::vector<T> left (data.begin(), data.begin() + mid);
    std::vector<T> right(data.begin() + mid, data.end());

    MergeSort(std::span<T>{left});
    MergeSort(std::span<T>{right});

    std::size_t l = 0, r = 0, k = 0;
    while (k < data.size()) {
        // Take from the left on ties so equal elements keep their order.
        const bool takeLeft = l < left.size() && (r >= right.size() || !(right[r] < left[l]));
        data[k++] = std::move(takeLeft ? left[l++] : right[r++]);
    }
}

// Quicksort: O(n log n) average, O(n^2) worst case, not stable, in place.
// Lomuto partition around the last element; subspans drive the recursion.
template <std::totally_ordered T>
void QuickSort(std::span<T> data)
{
    if (data.size() <= 1) return;

    const std::size_t last = data.size() - 1;
    std::size_t i = 0;                                  // data[0..i) < pivot
    for (std::size_t j = 0; j < last; ++j)
        if (data[j] < data[last])
            std::swap(data[i++], data[j]);
    std::swap(data[i], data[last]);                     // pivot into its final slot

    QuickSort(data.subspan(0, i));
    QuickSort(data.subspan(i + 1));
}

// Heapsort: O(n log n), not stable, in place.
template <std::totally_ordered T>
void siftDown(std::span<T> data, std::size_t root, std::size_t n)
{
    while (2 * root + 1 < n) {
        std::size_t child = 2 * root + 1;
        if (child + 1 < n && data[child] < data[child + 1])
            ++child;                                    // the larger child
        if (!(data[root] < data[child])) return;
        std::swap(data[root], data[child]);
        root = child;
    }
}

template <std::totally_ordered T>
void HeapSort(std::span<T> data)
{
    const std::size_t n = data.size();
    for (std::size_t i = n / 2; i-- > 0; )              // build the max-heap
        siftDown(data, i, n);
    for (std::size_t end = n; end-- > 1; ) {            // move the max to the end, shrink the heap
        std::swap(data[0], data[end]);
        siftDown(data, 0, end);
    }
}

// ---------------------------------------------------------------------------
// Demo: every algorithm must reproduce std::sort on the same input.
// ---------------------------------------------------------------------------

template <std::totally_ordered T>
bool check(const char* name, void (*sort)(std::span<T>), const std::vector<T>& input)
{
    std::vector<T> expected = input;
    std::sort(expected.begin(), expected.end());

    std::vector<T> actual = input;
    sort(std::span<T>{actual});

    const bool ok = actual == expected;
    std::cout << (ok ? "  ok    " : "  FAIL  ") << name << '\n';
    return ok;
}

template <std::totally_ordered T>
bool checkAll(const char* label, const std::vector<T>& input)
{
    std::cout << label << " (" << input.size() << " elements)\n";
    bool ok = true;
    ok &= check<T>("bubble",    BubbleSort,    input);
    ok &= check<T>("insertion", InsertionSort, input);
    ok &= check<T>("selection", SelectionSort, input);
    ok &= check<T>("merge",     MergeSort,     input);
    ok &= check<T>("quick",     QuickSort,     input);
    ok &= check<T>("heap",      HeapSort,      input);
    return ok;
}

int main()
{
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(-1000, 1000);

    std::vector<int> ints(1000);
    for (int& x : ints) x = dist(rng);

    std::vector<int> sorted = ints;
    std::sort(sorted.begin(), sorted.end());

    std::vector<std::string> words = {"pear", "apple", "fig", "banana", "kiwi",
                                      "apple", "cherry", "date", "fig"};

    bool ok = true;
    ok &= checkAll("random ints", ints);
    ok &= checkAll("already sorted ints", sorted);
    ok &= checkAll("empty", std::vector<int>{});
    ok &= checkAll("strings", words);

    std::cout << (ok ? "all sorts agree with std::sort\n" : "SOME SORTS ARE WRONG\n");
    return ok ? 0 : 1;
}
