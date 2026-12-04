# Final Project Design Log
**Author:** <your name> · **P2 code used:** <my own | instructor reference> · **P3 code used:** <my own | instructor reference>
**Tools used:** <AI assistants / other tools, and what you used them for>

CLION auto write with pressing tab
VSCODE auto write (which I always regret using)
Google Gemini to help me fix bugs (especially ones caused by memory leakage as described below), gave it my compiler errors, and helped me with ubuntu terminal commands/running tests which I do not have memorized. Also, it helped me clean test_final.cpp, write "pol_allowlist_confirm_and_patterns", and add an actual "hand-drawn" test example in the comments for the bst_shape_height: 

// Hand-drawn shape:
    //        20
    //       /  \
    //     10    30
    //          /  \
    //         25  35

Gemini also provided some examples for numbers i could plug into my tests. 
<!-- 700–1,000 words. An argument, not a diary: say what you decided, what
     you rejected, and what evidence backs it up. Paste the numbers your
     tests print. Delete these comments before submitting. -->

## 1. LRU cache: why get and put are O(1)
<!-- List every pointer change in (a) a get() hit on a middle node and
     (b) a put() that evicts. Then argue O(1). -->
unordered map key helper for O(1): Provides a constqnt O(1) (usually) lookup with a key to a node sitting on the heap. Because there is a head and tail with a doubly-linked list, the elements don't get messed around when sifting through them. 

get() for changing pointers: cut links and allow other nodes to cut in line using n ->prev->next = n->nexf and n->next->prev = n->prev.

then set the prev to null and move n->next = head, head->prev = n. 

For put(): remove the key before killing a victum. Similar, but safer for memory usage after freeing the node: victim = tail_: tail_ = victim->prev; if tail_ != nullptr, tail_->next = nullptr (else head_ = nullptr

insert map system: (pasted) new_node->prev = nullptr, new_node->next = head_; if head_ != nullptr, head_->prev = new_node (else tail_ = new_node); head_ = new_node. 

Allow for the complete manipulation of order, number of elements, and finding elements without relying on the cache at all. 
## 2. Heap and top_k
<!-- Why is top_k O(n log k)? One measurement against a full sort. -->
top-k is the best option for maintaing the heap to size k where the smallest are placed at i=0. Checking heap.top() takes O(1) time, so we only use the Olog k of pop() and push() when a new item actually beats the current root. Doing at most Olog k) work across n items plus O(klog k) to pop and reverse the final results gives O(n log k)time and O(k) space. 

In my benchmark on N=100,000 and K=10, top_k took 15.13 ms compared to 107.15 ms for std::sort.
## 3. BST height
<!-- Your printed heights for ids 1..1000 inserted in order vs. shuffled.
     Why do sequential ids degenerate the tree, what does it do to find(),
     and what would fix it? -->

     N=1000 produces h=1000. random heights typcially produces h=22.
     
     Sequential IDs degenerate the tree because memortystore numerically assigns the ids in increasing order. Therefore, each key must be larger than all previous keys, making a BST with a giant right-leaning branch. 

     find() impact: shifts to O(n). In order to fix this, we can use AVL rotations for insert and remove to restore the logorithmic function. This balances the tree.

## 4. Three colors in DFS
<!-- Why gray and black must be different. Give a small graph where a
     visited/not-visited DFS would report a cycle that is not there. -->
Two visit color cases are required here to represent the state in which a node is still on the recursion stack or a the state in which a node and its peripherals have completed searching. A cycle can only exist when an adge leads to a gray node. 

Example of a false gray state: 
(AB), (AC), (BC)

using only two states: C appears twice and the DFS detects a full cycle.

Black and gray: When the node approaches AC the second time, it already knows that C is black and skips the cycle. 
## 5. Inverted index vs. linear scan
<!-- Your timing table at 100 / 1,000 / 5,000 documents, and what the trend
     shows. -->

| documents | index (ms/query) | linear (ms/query) |
|---|---|---|
| 100  | - .065| - 19.94|
| 1,000 | - .34 |- 193.32|
| 5,000 | - 1.32 |- 921|

This shows a linear model (total corpus size) because it re-tokens documents when added to the queue. 
## 6. Threat model
<!-- 3–5 sentences: what does the default policy chain defend against, and
     what does it NOT? (Hint: python3 is on the allowlist.) -->

     The defaule policy chain defends against improper terminal commands through defense-in-depth. It blocks command chains and forces a person to confirm certain actions (like commit). It cannot "sandbox" items on the allow list, so a python command may have undesired access to files (without human approval).

## 7. What I would design differently
Well, this was the first project that really give me both syntax inssues and memory issues. Typically, I use Clion and paste in my code to vs (becasause I don't know how to connect to my repo/commit using CLion) and I get minimal errors. This time, I suppose I did not initiate my project in clion correctly, and it did not have c++ as the project language. I spent mulitple hours (and over 10 commits) just fixing issues where copying the code did not fit and cleanly compile into (what I assumed) was the same VSCode environent. Next time, I should definitely stick to one software.

Material-wise, I really struggled with memory management. I had a lot of bugs relating to loop-boundaries, correct bound-checking logic (i.e. should i use != or ==). In my opinion, the memory management (memory_index) for this project was a huge step in difficulty, and I even had terminal messages mentioning "Fatal Memory Leakage Detected," and I had to ask Ai for assistance. Next time, I really need to be more prepared to work with the data structures that I know will be implemented in my final design. Additionally, I need to brush up on my computer memory basics from Assembly code. 

test dialogue for proof[PASS] heap_pops_in_order
[PASS] lru_evicts_least_recently_used
[PASS] bst_remove_two_children
[PASS] ctx_spec_example
[PASS] pol_rate_limit_window_boundary
[PASS] pol_chain_first_deny_stops_first_ask_wins
[PASS] graph_order_and_cycle_message
[PASS] index_ranking_and_ties
[PASS] ctx_pinned_protection_and_over_budget
[bench §2] N=100000 K=10 top_k=15.1344 ms vs std::sort=107.148 ms
[PASS] heap_top_k_edge_cases_and_benchmark
[PASS] lru_capacity_0_upsate
[PASS] lru_erase_head_middle_tail
[PASS] bst_shape_height_and_remove_cases
[bench §3] BST height (N=1000): sequential=1000, done shufflin'!22
[PASS] bst_height_sequential_vs_shuffled
[PASS] pol_allowlist_confirm_and_patterns
[PASS] graph_chain_self_loop_and_three_cycle
[PASS] pol_rate_limit_zero_max
[PASS] pol_nested_chain_and_empty_chain
[PASS] graph_missing_and_dependents_order
[PASS] index_duplicate_tokens_and_empty_queries
[bench §5] docs=100 index=0.0652972 ms/query linear=19.9353 ms/query
[bench §5] docs=1000 index=0.342678 ms/query linear=193.318 ms/query
[bench §5] docs=5000 index=1.31673 ms/query linear=921.144 ms/query
[PASS] index_benchmark_vs_linear

---- summary ----
  bst            3 /   3
  ctx            2 /   2
  graph          3 /   3
  heap           2 /   2
  index          3 /   3
  lru            3 /   3
  pol            5 /   5
  TOTAL         21 /  21