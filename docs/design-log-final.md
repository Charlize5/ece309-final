# Final Project Design Log
**Author:** <your name> · **P2 code used:** <my own | instructor reference> · **P3 code used:** <my own | instructor reference>
**Tools used:** <AI assistants / other tools, and what you used them for>

CLION auto write with pressing tab
VSCODE auto write (which I always regret using)
Google Gemini to help me fix bugs (especially ones caused by memory leakage as described below), gave it my compiler errors, and helped me with ubuntu terminal commands/running tests which I do not have memorized. 

<!-- 700–1,000 words. An argument, not a diary: say what you decided, what
     you rejected, and what evidence backs it up. Paste the numbers your
     tests print. Delete these comments before submitting. -->

## 1. LRU cache: why get and put are O(1)
<!-- List every pointer change in (a) a get() hit on a middle node and
     (b) a put() that evicts. Then argue O(1). -->
unordered map key helper for O(1): Provides a linear (usually) search with a key to a node sitting on the heap. Because there is a head and tail with a doubly-linked list, the elements don't get messed around when sifting through them. 

get() for changing pointers: cut links and allow other nodes to cut in line using n ->prev->next = n->nexf and n->next->prev = n->prev.

then set the prev to null and move n->next = head, head->prev = n. 

For put(): remove the key before killing a victum. Similar, but safer for memory usage after freeing the node: victim = tail_: tail_ = victim->prev; if tail_ != nullptr, tail_->next = nullptr (else head_ = nullptr

insert map system: (pasted) new_node->prev = nullptr, new_node->next = head_; if head_ != nullptr, head_->prev = new_node (else tail_ = new_node); head_ = new_node. 

Allow for the complete manipulation of order, number of elements, and finding elements without relying on the cache at all. 
## 2. Heap and top_k
<!-- Why is top_k O(n log k)? One measurement against a full sort. -->
top-k is the best option for maintaing the heap to size k where the smallest are placed at i=0. The push is for a small heap size is unfortunately O(logk), but compared to head.top... make sure im correct here...
## 3. BST height
<!-- Your printed heights for ids 1..1000 inserted in order vs. shuffled.
     Why do sequential ids degenerate the tree, what does it do to find(),
     and what would fix it? -->

     N=1000 produces h=1000. random heights typcially up to 20 threads. 
     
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
| 100 | | |
| 1,000 | | |
| 5,000 | | |

## 6. Threat model
<!-- 3–5 sentences: what does the default policy chain defend against, and
     what does it NOT? (Hint: python3 is on the allowlist.) -->

## 7. What I would design differently
Well, this was the first project that really give me both syntax inssues and memory issues. Typically, I use Clion and paste in my code to vs (becasause I don't know how to connect to my repo/commit using CLion) and I get minimal errors. This time, I suppose I did not initiate my project in clion correctly, and it did not have c++ as the project language. I spent mulitple hours (and over 10 commits) just fixing issues where copying the code did not fit and cleanly compile into (what I assumed) was the same VSCode environent. Next time, I should definitely stick to one software.

Material-wise, I really struggled with memory management. I had a lot of bugs relating to loop-boundaries, correct bound-checking logic (i.e. should i use != or ==). In my opinion, the memory management (memory_index) for this project was a huge step in difficulty, and I even had terminal messages mentioning "Fatal Memory Leakage Detected," and I had to ask Ai for assistance. Next time, I really need to be more prepared to work with the data structures that I know will be implemented in my final design. Additionally, I need to brush up on my computer memory basics from Assembly code. 

test dialogue: Enumerating objects: 17, done.
Counting objects: 100% (17/17), done.
Delta compression using up to 20 threads
Compressing objects: 100% (9/9), done.
Writing objects: 100% (9/9), 3.34 KiB | 3.34 MiB/s, done.
Total 9 (delta 6), reused 0 (delta 0), pack-reused 0 (from 0)
remote: Resolving deltas: 100% (6/6), completed with 6 local objects.
To https://github.com/Charlize5/ece309-final.git
   343edac..bfb0b20  main -> main