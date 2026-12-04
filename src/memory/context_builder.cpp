// src/memory/context_builder.cpp — YOU IMPLEMENT. Spec §4.4.

#include "memory/context_builder.h"
#include "util/min_heap.h"

ContextPlan select_context(const std::vector<ContextItem>& items,
                           std::size_t budget, std::size_t keep_recent) {
    // TODO: total the tokens; if they fit, keep everything. Otherwise push
    // every unprotected item onto a MinHeap keyed on (drop_rank(role), index)
    // and pop/drop until the total fits or the heap is empty.
    //
    // Clues:
    //  * Heap entries:  MinHeap<std::pair<int, std::size_t>> heap;
    //    std::pair compares .first, then .second, which is exactly
    //    "lowest rank first, then oldest first".
    //  * "The last keep_recent items" start at index items.size() - keep_recent,
    //    but these are unsigned: if keep_recent > items.size() that
    //    subtraction wraps around to a huge number. Handle that case first.
    //  * A vector<bool> keep(items.size(), true) makes the final pass easy:
    //    collect the indices still marked true, in ascending order.
    //  * total_tokens is the sum of the KEPT items; over_budget is
    //    total_tokens > budget.
   ContextPlan plan;
    const std::size_t n = items.size();

    std::size_t total = 0;
    for (const ContextItem& item : items) {
        total += item.tokens;
    }

    // Determine the start index of the protected "recent" window safely
    const std::size_t recent_start = (keep_recent >= n) ? 0 : (n - keep_recent);

    std::vector<bool> keep(n, true); //base case is everything is kept for now

    if (total > budget) {
        MinHeap<std::pair<int, std::size_t>> heap;
//process for checking if an item is protected, and getting rid of the bad ones
        for (std::size_t i = 0; i < recent_start; ++i) {
            const ContextItem& item = items[i];
            if (item.role == Role::System || item.pinned) { // Skip protected items
                continue;
            }
            heap.push({drop_rank(item.role), i}); // Push (rank, index) onto the heap
            //throw them in the heap
        }

        while (total > budget && !heap.empty()) {
            auto [rank, idx] = heap.pop();//throw them in the street 
            (void)rank; //im keepin this for good luck
            keep[idx] = false;// Mark this item to be dropped
            total -= items[idx].tokens; // Update total
        }
    }

    plan.keep.reserve(n); // vip treatemnt
    for (std::size_t i = 0; i < n; ++i) { //check if ++i or i++??**
        if (keep[i]) {
            plan.keep.push_back(i); //organization
        }
    }
    plan.total_tokens = total;
    plan.over_budget = (total > budget); // Set over_budget flag!!
    //^^alarm sounds

    return plan;

}
