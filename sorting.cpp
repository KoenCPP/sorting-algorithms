// Nine sorting algorithms on std::span, checked against std::sort.
// Build: cl /EHsc /std:c++20 /W4 /O2 sorting.cpp

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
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
// Non-comparison sorts. These never compare two elements; they exploit the
// representation of the key instead, so they are tied to a concrete type.
// ---------------------------------------------------------------------------

// Counting sort: O(n + k) with k = max - min + 1, stable in spirit, O(k) extra memory.
// Count how often each value occurs, then write the values back in order.
void CountingSort(std::span<int> data)
{
    if (data.empty()) return;
    const auto [lo, hi] = std::minmax_element(data.begin(), data.end());
    // hi - lo overflows for a range wider than INT_MAX; counting sort is the wrong tool then anyway.
    std::vector<std::size_t> count(static_cast<std::size_t>(*hi - *lo) + 1);
    const int base = *lo;
    for (int x : data) ++count[static_cast<std::size_t>(x - base)];

    std::size_t k = 0;
    for (std::size_t v = 0; v < count.size(); ++v)
        for (std::size_t c = 0; c < count[v]; ++c)
            data[k++] = base + static_cast<int>(v);
}

// Radix sort (LSD, base 256): O(4n) for 32-bit ints, O(n) extra memory.
// Four stable counting passes, one per byte, from the least significant byte up.
// Flipping the sign bit makes the unsigned order equal to the signed order.
void RadixSort(std::span<int> data)
{
    constexpr std::uint32_t signBit = 0x8000'0000u;
    std::vector<std::uint32_t> keys(data.size());
    for (std::size_t i = 0; i < data.size(); ++i)
        keys[i] = static_cast<std::uint32_t>(data[i]) ^ signBit;

    std::vector<std::uint32_t> tmp(keys.size());
    for (int shift = 0; shift < 32; shift += 8) {
        std::array<std::size_t, 257> count{};           // count[b + 1] = how many have byte b
        for (std::uint32_t k : keys) ++count[((k >> shift) & 0xFFu) + 1];
        for (std::size_t b = 0; b < 256; ++b)           // prefix sum: count[b] = first slot for byte b
            count[b + 1] += count[b];
        for (std::uint32_t k : keys)                    // scatter in order, so the pass is stable
            tmp[count[(k >> shift) & 0xFFu]++] = k;
        keys.swap(tmp);
    }
    for (std::size_t i = 0; i < data.size(); ++i)
        data[i] = static_cast<int>(keys[i] ^ signBit);
}

// Bucket sort: O(n) on average for uniform input in [0, 1), O(n^2) worst case.
// Spread the values over n buckets by magnitude, sort each small bucket, concatenate.
// Requires every value in [0, 1): a negative double cast to size_t is undefined behaviour.
void BucketSort(std::span<double> data)
{
    const std::size_t n = data.size();
    if (n < 2) return;

    std::vector<std::vector<double>> buckets(n);
    for (double x : data) {
        auto b = static_cast<std::size_t>(x * static_cast<double>(n));
        if (b >= n) b = n - 1;                          // guard against rounding just below 1.0
        buckets[b].push_back(x);
    }

    std::size_t k = 0;
    for (std::vector<double>& bucket : buckets) {
        InsertionSort(std::span<double>{bucket});       // buckets are tiny, insertion sort is fast here
        for (double x : bucket) data[k++] = x;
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

    std::uniform_real_distribution<double> unit(0.0, 1.0);
    std::vector<double> reals(1000);
    for (double& x : reals) x = unit(rng);

    bool ok = true;
    ok &= checkAll("random ints", ints);
    ok &= check<int>("counting",  CountingSort, ints);
    ok &= check<int>("radix",     RadixSort,    ints);
    ok &= checkAll("already sorted ints", sorted);
    ok &= check<int>("counting",  CountingSort, sorted);
    ok &= check<int>("radix",     RadixSort,    sorted);
    ok &= checkAll("empty", std::vector<int>{});
    ok &= check<int>("counting",  CountingSort, {});
    ok &= check<int>("radix",     RadixSort,    {});
    ok &= checkAll("strings", words);
    ok &= checkAll("doubles in [0, 1)", reals);
    ok &= check<double>("bucket",  BucketSort,   reals);

    std::cout << (ok ? "all sorts agree with std::sort\n" : "SOME SORTS ARE WRONG\n");
    return ok ? 0 : 1;
}
