// include/util/min_heap.h
//pasting from clion gave me issues (i think i maybe worte it with some C code lol
//so im typin a lot of it in by hand)
// YOU IMPLEMENT (this whole file; it is a template, so the code lives in the
// header). Spec §4.1.
//
// A binary MIN-heap stored in an array (a std::vector), plus top_k(), which
// uses a size-k min-heap to pick the k largest items in O(n log k).
//
// Rules for this file:
//   * Write sift-up and sift-down yourself.
//   * Do NOT use std::priority_queue, std::make_heap / push_heap / pop_heap /
//     sort_heap, std::sort / stable_sort / partial_sort / nth_element, or
//     std::set / multiset / map / multimap (full list: spec §7.3).
//   * std::vector is fine as the storage array; std::swap, std::reverse and
//     std::pair are fine too.
//
// `Less` is a "less-than" function object, exactly like the one std::sort
// takes: less(a, b) is true when a should come before b. The heap keeps the
// SMALLEST element (by less) at the top.

#pragma once
#include <algorithm>
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>

template <typename T, typename Less = std::less<T>>
class MinHeap {
public:
    explicit MinHeap(Less less = Less()) : less_(std::move(less)) {}

    // Adds value. O(log n).
    void push(T value) {
        //it took me way to long to find data reference, im too dyslexic for this.
        // TODO: append to data_, then sift the new element up.
        // Clue: compare with less_(a, b), never a < b. Some element types
        // (e.g. the provided memory_store.cpp's Scored struct) have no
        // operator<, and a min-heap of std::greater must still work.
        data_.push_back(std::move(value)); // move avoids copying big strings
        sift_up(data_.size() - 1); //move up
    }

    // The smallest element. Throws std::out_of_range if empty. O(1).
    const T& top() const {
        // TODO
        //if check for emptyness 
        if (data_.empty()) throw std::out_of_range("MinHeap::top on empty heap");
        return data_[0]; //retirn the first element
       // throw std::out_of_range("MinHeap::top not implemented");
    }

    // Removes and returns the smallest element. Throws std::out_of_range if
    // empty. O(log n). 
    T pop() {
        // TODO: save the root, move the last element to the root, shrink,
        // sift down, return the saved root.
        //^^ you got it besty
        // Clue: check empty() first. With one element, there is no "last
        // element" to move: just take it and pop_back().
        // Clue: T result = std::move(data_[0]); then move the last element
        // into slot 0 (moving avoids copying big strings).

        if (data_.empty()) throw std::out_of_range("MinHeap::pop on empty heap");
        //the same check but again. we are not playing around here.
        T result = std::move(data_[0]); //save location
        if (data_.size() == 1) {
            data_.pop_back(); //if only one element, just pop it
            //PIPLUP*
         //^^this was different from the clion auto code, check here??

return result; //return the saved root 
        }
        data_[0] = std::move(data_.back()); //move the last element to the root
        data_.pop_back(); //shrink the vector
        sift_down(0); //sift down the new root
        return result; //return the saved root
        //throw std::out_of_range("MinHeap::pop not implemented");
       //
    }

    std::size_t size() const noexcept { return data_.size(); }
    bool        empty() const noexcept { return data_.empty(); }
    void        clear() noexcept { data_.clear(); }

private:
    // ===== YOUR HELPERS AND MEMBERS =====
    // Children of index i are 2i+1 and 2i+2; its parent is (i-1)/2.
    // Suggested: void sift_up(std::size_t i);  void sift_down(std::size_t i);
    // Clue: use std::size_t (not int) for indices, or -Wsign-compare warns
    // every time you compare with data_.size(). Careful: (i-1)/2 with i == 0
    // underflows, so sift_up must stop at i == 0.
    // Clue: in sift_down, the right child may not exist: check
    // 2*i+2 < data_.size() before reading it. Swap with the SMALLER child.
    //^^you cant tell me what to do

    void sift_up(std::size_t i) {
        while (i > 0) {
            std::size_t parent = (i - 1) / 2;
            if (less_(data_[i], data_[parent])) { 
            std::swap(data_[i], data_[parent]); //swap with parent
            i = parent; //move up to the parent index
        }
        else {
            //if i is 0, we are at the root, so we stop
            break;
        } //this ight be the compile error?
    }

}

    void sift_down(std::size_t i) { //replace this from clion. **
        std::size_t n = data_.size();
        while (true) {
            std::size_t left = 2 * i + 1;
            std::size_t right = 2 * i + 2;
            std::size_t smallest = i;

            if (left < n && less_(data_[left], data_[smallest])) {
                smallest = left;
            }
            if (right < n && less_(data_[right], data_[smallest])) {
                smallest = right;
            }
            if (smallest != i) { //invert comaprison 
                
            std::swap(data_[i], data_[smallest]); //swap with the smallest child
            i = smallest; //move down to the smallest child index
            //next in line plz
            //dont break here, we need to keep sifting down until we reach rock bottm
            }
            else {
                break; //no more sifting down needed
            }
        }
       
        }
    

    std::vector<T> data_;
    Less           less_;
};

// Returns the k LARGEST items of `items` (by `less`), largest first.
//   * k == 0 or items empty -> empty result
//   * k >= items.size()     -> every item, largest first
// Must keep a MinHeap of at most k items (the k largest seen so far, with
// the smallest of them on top), so it runs in O(n log k) time and O(k) extra
// space. Items that compare equal may come out in any order.
template <typename T, typename Less = std::less<T>>
//no errors here, keep as is. yipee
std::vector<T> top_k(const std::vector<T>& items, std::size_t k, Less less = Less()) {
    // TODO: keep a MinHeap<T, Less> of at most k items. For each item: if
    // the heap has fewer than k items, push it; otherwise, if the heap's top
    // is less than the item, pop the top and push the item. At the end, pop
    // everything (smallest first) and return it reversed.
    //
    // Clues:
    //  * k == 0: return {} BEFORE the loop (top() on an empty heap throws).
    //  * Build the heap WITH the comparator:  MinHeap<T, Less> heap(less);
    //    Writing  MinHeap<T, Less> heap;  fails for lambdas ("use of deleted
    //    function ... lambda") because a lambda can't be default-constructed.
    //  * "top is less than the item" means  less(heap.top(), item),  not
    //    heap.top() < item.  Read less(a, b) as "a is WORSE than b": the heap
    //    keeps the k best items with the worst of them on top.
    //  * std::reverse (from <algorithm>) flips a vector.

    if (k == 0 || items.empty()) return {}; //return empty vector if k is 0 or items is empty
    MinHeap<T, Less> heap(less); //create a min heap with the comparator
    for (const auto& item : items) { //iterate through the items
        if (heap.size() < k) { //if the heap has fewer than k items
            heap.push(item); //push the item onto the heap
        } else if (less(heap.top(), item)) { //if the heap's top is
            heap.pop(); //pop the top item off the heap
            heap.push(item); //push the new item onto the heap
        }//^^this is exaclty the same as clion
    }
    std::vector<T> result; //result space
    while (!heap.empty()) { //while the heap is not empty
        result.push_back(heap.pop()); //pop the top item off the heap and push it onto the result vector
    }//follow basic vecor operations.
    std::reverse(result.begin(), result.end()); //reverse the result vector
    return result;

    (void)items;
    (void)k;
    (void)less;
    return {}; //i guess this can stay here for good luck
}
