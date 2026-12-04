// tests/final/test_final.cpp — YOUR TEST SUITE (spec §8).
//
// You need at least 20 tests. The 8 examples below are given and count:
//   Memory  (4): heap, lru, bst, ctx
//   Policy  (2): pol x2
//   Skills  (2): graph, index
// Write at least 12 more of your own, covering the list in spec §8.
// Name tests <area>_<what> with the areas heap, lru, bst, ctx, pol, graph,
// index, so the summary groups them.
//
//   ./build/test_final              run everything
//   ./build/test_final lru_         only tests whose names start with lru_
//   ./build/test_final =lru_evicts_least_recently_used    one test, exactly
//   ./build/test_final --list       list test names
//
// If a sanitizer error (ASan/UBSan) aborts the run, the tests after it do
// not run: rerun the failing test alone with =its_name and read the FIRST
// stack frame that is in your own file.
//
// CHECK_EQ(a, b) prints both values when it fails (vectors too), so prefer
// it over CHECK(a == b).
//
// Helpers you can use (tests/test_helpers.h): TempDir, write_text,
// write_skill, FixedPolicy, ScriptedConfirmer, LinesInput, StringOutput,
// parse_ok, args1. ManualClock is in policy/policy.h.

#include "../mini_test.h"
#include "../test_helpers.h"
//^^ yipee

#include "memory/context_builder.h"
#include "memory/memory_index.h"
#include "memory/memory_store.h"
#include "policy/policies.h"
#include "policy/policy_chain.h"
#include "skills/dep_graph.h"
#include "skills/skill_catalog.h"
#include "skills/skill_index.h"
#include "util/lru_cache.h"
#include "util/min_heap.h"

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>//I'm using these
#include <algorithm>
#include <chrono>
#include <iostream>
#include <numeric>
#include <random> //rng include
#include <stdexcept>


// =========================================================================
// Memory — 4 examples
// =========================================================================

// Example 1 (heap): items come back smallest first, duplicates included.
TEST(heap_pops_in_order) {
    MinHeap<int> h;
    for (int x : {5, 1, 4, 1, 3}) h.push(x);
    CHECK_EQ(h.size(), std::size_t{5});
    CHECK_EQ(h.top(), 1);
    std::vector<int> got;
    while (!h.empty()) got.push_back(h.pop());
    CHECK_EQ(got, (std::vector<int>{1, 1, 3, 4, 5}));
}

// Example 2 (lru): the least recently USED entry is evicted, and get()
// counts as a use.
TEST(lru_evicts_least_recently_used) {
    LruCache<std::string, int> c(2);
    c.put("a", 1);
    c.put("b", 2);
    REQUIRE(c.get("a") != nullptr);   // "a" is now the most recent
    c.put("c", 3);                    // full: "b" must go
    CHECK(c.contains("a"));
    CHECK(!c.contains("b"));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"c", "a"}));
    CHECK_EQ(c.stats().evictions, std::size_t{1});
}

// Example 3 (bst): removing a node with two children keeps the tree sorted,
// keeps every other record, and lowers size() by exactly one.
TEST(bst_remove_two_children) {
    MemoryIndex t;
    for (std::uint64_t id : {50, 30, 70, 60, 80}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    REQUIRE(t.remove(70));
    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r) { ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{30, 50, 60, 80}));
    CHECK(t.find(70) == nullptr);
    REQUIRE(t.find(80) != nullptr);
    CHECK_EQ(t.find(80)->text, std::string("m80"));
    CHECK_EQ(t.size(), std::size_t{4});
}

// Example 4 (ctx): the worked example in spec §4.4.
TEST(ctx_spec_example) {
    std::vector<ContextItem> items{
        {Role::System, 10, false},     // 0  protected
        {Role::User, 10, false},       // 1
        {Role::Assistant, 10, false},  // 2  dropped 3rd (oldest assistant)
        {Role::Tool, 10, false},       // 3  dropped 1st
        {Role::Assistant, 10, false},  // 4
        {Role::Tool, 10, false},       // 5  dropped 2nd
        {Role::User, 10, false},       // 6  recent: protected
        {Role::Assistant, 10, false}}; // 7  recent: protected
    ContextPlan p = select_context(items, 50, 2);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 4, 6, 7}));
    CHECK_EQ(p.total_tokens, std::size_t{50});
    CHECK(!p.over_budget);
}

// =========================================================================
// Policy — 2 examples
// =========================================================================

// Example 5 (pol): the sliding window. A request exactly `window` seconds
// after an allowed one no longer counts it.
TEST(pol_rate_limit_window_boundary) {
    ManualClock clock(100);
    RateLimitPolicy p(2, 10.0, clock);   // at most 2 per 10 s
    CommandRequest req;
    req.program = "ls";
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 100
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 101
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Deny);    // t = 102: two in the window
    clock.advance(8);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 110: 100 has left (110 - 100 = 10)
    CHECK(p.tracked() <= 2u);
}

// Example 6 (pol): first Deny wins and later policies are not asked; with no
// Deny, the FIRST Ask is returned unchanged.
TEST(pol_chain_first_deny_stops_first_ask_wins) {
    auto ask1 = std::make_unique<FixedPolicy>(Decision::Kind::Ask, "ask1");
    auto ask2 = std::make_unique<FixedPolicy>(Decision::Kind::Ask, "ask2");
    PolicyChain chain;
    REQUIRE(chain.add(std::make_unique<FixedPolicy>(Decision::Kind::Allow, "ok")));
    REQUIRE(chain.add(std::move(ask1)));
    REQUIRE(chain.add(std::move(ask2)));
    CommandRequest req;
    req.program = "git";
    Decision d = chain.evaluate(req);
    CHECK(d.kind == Decision::Kind::Ask);
    CHECK_EQ(d.policy, std::string("ask1"));

    auto deny = std::make_unique<FixedPolicy>(Decision::Kind::Deny, "no");
    auto after = std::make_unique<FixedPolicy>(Decision::Kind::Allow, "after");
    FixedPolicy* after_ptr = after.get();   // still valid: the chain owns it now
    REQUIRE(chain.add(std::move(deny)));
    REQUIRE(chain.add(std::move(after)));
    d = chain.evaluate(req);
    CHECK(d.kind == Decision::Kind::Deny);
    CHECK_EQ(d.policy, std::string("no"));
    CHECK_EQ(after_ptr->calls, 0);     // never evaluated: the chain stopped at the Deny
}

// =========================================================================
// Skills — 2 examples
// =========================================================================

// Example 7 (graph): post-order load order, and a cycle message that lists
// only the nodes still on the DFS path (b is already finished).
TEST(graph_order_and_cycle_message) {
    DepGraph g;
    for (const char* n : {"a", "b", "c", "d"}) g.add_node(n);
    g.add_edge("a", "b");   // a requires b
    g.add_edge("a", "c");
    g.add_edge("b", "d");
    g.add_edge("c", "d");   // diamond: d is reached twice, but it is not a cycle
    std::vector<std::string> order;
    std::string error;
    REQUIRE(g.order_from("a", &order, &error));
    CHECK_EQ(order, (std::vector<std::string>{"d", "b", "c", "a"}));

    g.add_edge("c", "a");   // now a -> c -> a is a cycle
    CHECK(!g.order_from("a", &order, &error));
    CHECK_EQ(error, std::string("cycle: a -> c -> a"));
}

// Example 8 (index): rank by number of distinct query words; ties go to the
// smaller doc id.
TEST(index_ranking_and_ties) {
    SkillIndex ix;
    ix.add(0, "format numbers");
    ix.add(1, "csv report with table and numbers");
    ix.add(2, "table format");
    ix.add(3, "unrelated");
    CHECK_EQ(ix.search("csv table numbers", 10), (std::vector<std::size_t>{1, 0, 2}));
    CHECK_EQ(ix.search("format table", 1), (std::vector<std::size_t>{2}));
    REQUIRE(ix.postings("numbers") != nullptr);
    CHECK_EQ(*ix.postings("numbers"), (std::vector<std::size_t>{0, 1}));
}

// =========================================================================
// Your tests (at least 12 more). Spec §8 lists what they must cover.
// =========================================================================
TEST(ctx_pinned_protection_and_over_budget) {
//has to be pinned
    std::vector<ContextItem> items{
        {Role::System, 30, false},  // 0 protected
        {Role::Tool, 25, true},     // 1 protected (pinned)
        {Role::User, 20, false},    // 2 unprotected -> dropped
        {Role::Assistant, 15, false} 
    }; //60->10 over budget for this test
    //when over budget must be true
    ContextPlan p = select_context(items, 60, 1);

    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 3}));
    CHECK_EQ(p.total_tokens, std::size_t{70});
    CHECK(p.over_budget);
}
TEST(heap_top_k_edge_cases_and_benchmark) {
    //top edfe cases 
MinHeap<int> empty_heap;
    bool threw_top = false;
    try { (void)empty_heap.top(); } catch (const std::out_of_range&) { threw_top = true; }
    CHECK(threw_top);
//top_k edge cases
    bool threw_pop = false;
    try { (void)empty_heap.pop(); } catch (const std::out_of_range&) { threw_pop = true; }
    CHECK(threw_pop);
//clear should make the heap empty
    empty_heap.push(42);//push something to the heap
    empty_heap.clear();
    CHECK(empty_heap.empty());
//pick a number 
    std::vector<int> sample{5, 1, 9, 3, 7};
    CHECK_EQ(top_k(sample, 0), (std::vector<int>{}));
    CHECK_EQ(top_k(sample, 2), (std::vector<int>{9, 7}));
    CHECK_EQ(top_k(sample, 10), (std::vector<int>{9, 7, 5, 3, 1}));

    //follows specs printing time
    const std::size_t N = 100000; //8.1 specs
    const std::size_t K = 10;
    std::vector<int> data(N);
    std::mt19937 rng(42);
    for (std::size_t i = 0; i < N; ++i) data[i] = static_cast<int>(rng());

    auto t0 = std::chrono::steady_clock::now(); //timekeeping
    std::vector<int> res_heap = top_k(data, K);
    auto t1 = std::chrono::steady_clock::now();

    std::vector<int> data_copy = data;
    auto t2 = std::chrono::steady_clock::now();
    std::sort(data_copy.begin(), data_copy.end(), std::greater<int>());
    data_copy.resize(K);
    auto t3 = std::chrono::steady_clock::now();
 double ms_heap = std::chrono::duration<double, std::milli>(t1 - t0).count();
    double ms_sort = std::chrono::duration<double, std::milli>(t3 - t2).count();
    std::cout << "[bench §2] N=" << N << " K=" << K //literally what is that symbol
              << " top_k=" << ms_heap << " ms vs std::sort=" << ms_sort << " ms\n";
    CHECK_EQ(res_heap, data_copy); //test edn case
}
TEST(lru_capacity_0_upsate) {
   
    LruCache<int, std::string> zero(0);
    zero.put(1, "one");
    CHECK_EQ(zero.size(), std::size_t{0});
    CHECK(zero.get(1) == nullptr);
    CHECK_EQ(zero.stats().misses, std::size_t{1});
    CHECK_EQ(zero.stats().evictions, std::size_t{0});

    // every new key evicts the sole entry
    LruCache<int, std::string> one(1);
    one.put(10, "ten");
    CHECK_EQ(one.keys_mru_to_lru(), (std::vector<int>{10}));
    one.put(20, "twenty");
    CHECK_EQ(one.keys_mru_to_lru(), (std::vector<int>{20}));
    CHECK_EQ(one.stats().evictions, std::size_t{1});

    // refreshes recency without evicting
    //call the landlord 
    LruCache<int, std::string> cache(2);
    cache.put(1, "one");
    cache.put(2, "two");
    cache.put(1, "ONE");//HEY!
    CHECK_EQ(cache.stats().evictions, std::size_t{0});
    CHECK_EQ(cache.keys_mru_to_lru(), (std::vector<int>{1, 2}));
    REQUIRE(cache.get(1) != nullptr);
    CHECK_EQ(*cache.get(1), std::string("ONE"));
    CHECK(cache.get(99) == nullptr); //forcing 

    CHECK_EQ(cache.stats().hits, std::size_t{2});
    CHECK_EQ(cache.stats().misses, std::size_t{1});
}
TEST(lru_erase_head_middle_tail) {
    LruCache<std::string, int> c(4);//just a small piece
    //this is what was suggested for ranging 
    c.put("a", 1);
    c.put("b", 2);
    c.put("c", 3);
    c.put("d", 4);
    // i.ed, c, b, a
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"d", "c", "b", "a"}));

    // srub c
    CHECK(c.erase("c"));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"d", "b", "a"}));

    // head d scrub
    CHECK(c.erase("d"));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"b", "a"}));

    // Ecut off the tail
    CHECK(c.erase("a"));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"b"}));

    CHECK(!c.erase("missing")); //fail tafe
    CHECK_EQ(c.size(), std::size_t{1});
}

TEST(bst_shape_height_and_remove_cases) {
    MemoryIndex t;
    CHECK_EQ(t.height(), std::size_t{0});

    // Hand-drawn shape:
    //        20
    //       /  \    .
    //     10    30
    //          /  \   .
    //         25  35


    CHECK(t.insert(MemoryRecord{20, "n20"}));
    CHECK(!t.insert(MemoryRecord{20, "duplicate"}));  //dups
    CHECK(t.insert(MemoryRecord{10, "n10"}));
    CHECK(t.insert(MemoryRecord{30, "n30"}));
    CHECK(t.insert(MemoryRecord{25, "n25"}));
    CHECK(t.insert(MemoryRecord{35, "n35"}));
 CHECK_EQ(t.height(), std::size_t{3});
    CHECK_EQ(t.size(), std::size_t{5});

    //succeddor becomes the root
    CHECK(t.remove(20));
    CHECK(t.find(20) == nullptr);
    CHECK_EQ(t.size(), std::size_t{4});

    // Remove one-child node (30 -> only has right child 35 now)
    CHECK(t.remove(30));
    CHECK_EQ(t.size(), std::size_t{3});

    // Remove leaf 
    CHECK(t.remove(10));
    CHECK(!t.remove(10));
    CHECK_EQ(t.size(), std::size_t{2});

    std::vector<std::uint64_t> remaining;
    t.for_each_in_order([&](const MemoryRecord& r) { remaining.push_back(r.id); });
    CHECK_EQ(remaining, (std::vector<std::uint64_t>{25, 35}));
}

// 5 specs 1->10000
TEST(bst_height_sequential_vs_shuffled) {
    //marioparty.exe
    MemoryIndex seq;
    for (std::uint64_t id = 1; id <= 1000; ++id) {
        REQUIRE(seq.insert(MemoryRecord{id, "rec"}));
    }
    std::size_t h_seq = seq.height();
    CHECK_EQ(h_seq, std::size_t{1000});

    std::vector<std::uint64_t> ids(1000);
    std::iota(ids.begin(), ids.end(), 1);
    std::mt19937 rng(12345); //pick a card
    std::shuffle(ids.begin(), ids.end(), rng);

    MemoryIndex shuf;
    for (std::uint64_t id : ids) {
        REQUIRE(shuf.insert(MemoryRecord{id, "rec"}));
    }
    std::size_t h_shuf = shuf.height();
    std::cout << "[bench §3] BST height (N=1000): sequential=" << h_seq
              << ", done shufflin'!" << h_shuf << "\n";//stole this from spec
    CHECK(h_shuf < 40u);
}

TEST(pol_allowlist_confirm_and_patterns) {
    //i am way too dyslexic to write this myself.
    AllowlistPolicy allow({"ls", "git"});
    CHECK(allow.evaluate({"ls", {"-la"}, ""}).kind == Decision::Kind::Allow);
    CHECK(allow.evaluate({"rm", {"file.txt"}, ""}).kind == Decision::Kind::Deny);
//check terminal syntax, allow / confirm
    ConfirmPolicy confirm({"git", "make"});
    CHECK(confirm.evaluate({"git", {"status"}, ""}).kind == Decision::Kind::Ask);
CHECK(confirm.evaluate({"ls", {}, ""}).kind == Decision::Kind::Allow);

    ArgumentPatternPolicy pat({"", ";", "rm -rf", "$("});
    CHECK(pat.evaluate({"ls", {"-la"}, ""}).kind == Decision::Kind::Allow);
    CHECK(pat.evaluate({"echo", {"hi;", "whoami"}, ""}).kind == Decision::Kind::Deny);
    CHECK(pat.evaluate({"rm", {"-rf", "/"}, ""}).kind == Decision::Kind::Deny);
    CHECK(pat.evaluate({"echo", {"$(pwd)"}, ""}).kind == Decision::Kind::Deny);
}

TEST(graph_chain_self_loop_and_three_cycle) {
    //8.6 instructions
    DepGraph g;
    for (const char* n : {"a", "b", "c"}) g.add_node(n);
g.add_edge("a", "b");
    g.add_edge("b", "c");
    //edge check??
    std::vector<std::string> order;
    std::string err;
    REQUIRE(g.order_from("a", &order, &err));

    CHECK_EQ(order, (std::vector<std::string>{"c", "b", "a"}));

   //three node cycle
    g.add_edge("c", "a");
    CHECK(!g.order_from("a", &order, &err));
    CHECK_EQ(err, std::string("cycle: a -> b -> c -> a"));

    // single cycle
    DepGraph self_g; //whenever it points back to itself
    self_g.add_node("s");
    self_g.add_edge("s", "s");
    CHECK(!self_g.order_from("s", &order, &err));
    CHECK_EQ(err, std::string("cycle: s -> s"));
}
//when the policy with max = 0, deny it all
TEST(pol_rate_limit_zero_max) {
    ManualClock clock(0.0);
    RateLimitPolicy rl(0, 60.0, clock);
    CHECK(rl.evaluate({"ls", {}, ""}).kind == Decision::Kind::Deny);
    //DENIED
    CHECK_EQ(rl.tracked(), std::size_t{0});
}
TEST(pol_nested_chain_and_empty_chain) {
    PolicyChain empty_chain;
    CHECK(!empty_chain.add(nullptr));
    Decision empty_d = empty_chain.evaluate({"ls", {}, ""});
    CHECK(empty_d.kind == Decision::Kind::Deny);
    CHECK_EQ(empty_d.policy, std::string("chain"));

    auto inner = std::make_unique<PolicyChain>();
    inner->add(std::make_unique<ConfirmPolicy>(std::vector<std::string>{"git"}));
    inner->add(std::make_unique<ArgumentPatternPolicy>(std::vector<std::string>{"--force"}));

    PolicyChain outer;
    outer.add(std::make_unique<AllowlistPolicy>(std::vector<std::string>{"git", "ls"}));
    outer.add(std::move(inner));

    Decision ask_d = outer.evaluate({"git", {"status"}, ""});
    CHECK(ask_d.kind == Decision::Kind::Ask);
    CHECK_EQ(ask_d.policy, std::string("confirm"));

    Decision deny_d = outer.evaluate({"git", {"push", "--force"}, ""});
    CHECK(deny_d.kind == Decision::Kind::Deny);
    CHECK_EQ(deny_d.policy, std::string("patterns"));
}

TEST(graph_missing_and_dependents_order) {
    //check for missing defiitions
    DepGraph g;
    for (const char* n : {"base", "mid_b", "mid_a", "top"}) g.add_node(n);
    g.add_edge("mid_b", "base");
    g.add_edge("mid_a", "base");
    g.add_edge("top", "mid_b");
    g.add_edge("top", "missing-lib");

    std::vector<std::string> order;
    std::string err;
    CHECK(!g.order_from("top", &order, &err));
    CHECK_EQ(err, std::string("missing: missing-lib (required by top)"));

    CHECK_EQ(g.dependents("base"), (std::vector<std::string>{"mid_a", "mid_b", "top"}));
}

TEST(index_duplicate_tokens_and_empty_queries) {
    SkillIndex ix;
    ix.add(0, "parse parse json json file");
    ix.add(1, "parse csv");
    REQUIRE(ix.postings("parse") != nullptr);
    CHECK_EQ(*ix.postings("parse"), (std::vector<std::size_t>{0, 1}));
//almost identical to the other check blocks
    CHECK_EQ(ix.search("parse parse parse", 5), (std::vector<std::size_t>{0, 1}));
    CHECK_EQ(ix.search("", 5), (std::vector<std::size_t>{}));
    CHECK_EQ(ix.search("parse", 0), (std::vector<std::size_t>{}));
    CHECK_EQ(ix.search("unindexedword", 5), (std::vector<std::size_t>{}));
}

TEST(index_benchmark_vs_linear) {
    std::mt19937 rng(99); //picka card
    std::vector<std::string> vocab;
    for (int i = 0; i < 500; ++i) vocab.push_back("token" + std::to_string(i));

for (std::size_t doc_count : {std::size_t{100}, std::size_t{1000}, std::size_t{5000}}) {
        SkillIndex ix;
        std::vector<std::string> docs;
    docs.reserve(doc_count); //
// CHECK BOUNDS HERE??
      for (std::size_t d = 0; d < doc_count; ++d) {
            std::string doc;
            for (int w = 0; w < 40; ++w) {
                doc += vocab[rng() % vocab.size()] + " ";
            }
            if (d % 50 == 0) doc += "specialcsvreport "; //
            ix.add(d, doc);
            docs.push_back(std::move(doc));
        }

        const int queries = 50;
        const std::string q = "specialcsvreport token7 token42";

        auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < queries; ++i) {
            auto r1 = ix.search(q, 5);
            CHECK(!r1.empty());
        }
        auto t1 = std::chrono::steady_clock::now();

        auto t2 = std::chrono::steady_clock::now();
        for (int i = 0; i < queries; ++i) {
            auto r2 = linear_search(docs, q, 5);
            CHECK(!r2.empty());
        }
        auto t3 = std::chrono::steady_clock::now();

        double index_ms = std::chrono::duration<double, std::milli>(t1 - t0).count() / queries;
        double linear_ms = std::chrono::duration<double, std::milli>(t3 - t2).count() / queries;
        std::cout << "[bench §5] docs=" << doc_count
                  << " index=" << index_ms << " ms/query"
                  << " linear=" << linear_ms << " ms/query\n";
    }
}

int main(int argc, char** argv) { return mt::run_all(argc, argv); }
//leaving main here at the bottom