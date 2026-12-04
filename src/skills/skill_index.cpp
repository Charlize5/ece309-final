// src/skills/skill_index.cpp — YOU IMPLEMENT. Spec §6.3.

#include "skills/skill_index.h"
#include "util/min_heap.h"
#include "util/text.h"

#include <utility>

void SkillIndex::add(std::size_t doc_id, std::string_view text) {
    // Clue: use unique_tokens(text), not tokenize(text): a word that appears
    // twice in one document must post its doc_id only once.
    for (const std::string& word : unique_tokens(text)) {
        postings_[word].push_back(doc_id);
    }
}

const std::vector<std::size_t>* SkillIndex::postings(std::string_view word) const {
    // Clue: the map's keys are std::string, so find(word) with a
    // string_view does not compile in C++17: use find(std::string(word)).
    // Return the address of the vector inside the map (&it->second).
    auto it = postings_.find(std::string(word));
    if (it == postings_.end()) {
        return nullptr;
    }
    return &it->second;
}

std::size_t SkillIndex::word_count() const noexcept {
    return postings_.size();
}

std::vector<std::size_t> SkillIndex::search(std::string_view query, std::size_t k) const {
    // Score documents using only the posting lists of the query's
    // words, then rank with top_k().
    // Clues:
    //  * Count with  std::unordered_map<std::size_t, std::size_t> score;
    //    walking the posting list of each word of unique_tokens(query)
    //    (a repeated query word counts once).
    //  * Put (score, doc_id) pairs in a vector and call top_k with a
    //    comparator meaning "a is WORSE than b": lower score is worse; with
    //    equal scores the LARGER doc_id is worse.
    //  * Don't copy the lambda in skill_index_linear.cpp: that one is a
    //    std::sort order ("a comes first"), the opposite direction.
    if (k == 0) {
        return {};
    }

    std::vector<std::string> q_words = unique_tokens(query);
    if (q_words.empty()) {
        return {};
    }

    std::unordered_map<std::size_t, std::size_t> score;
    for (const std::string& word : q_words) {
        const auto* plist = postings(word);
        if (plist == nullptr) {
            continue;
        }
        for (std::size_t doc_id : *plist) {
            ++score[doc_id];
        }
    }

    if (score.empty()) {
        return {};
    }

    using Entry = std::pair<std::size_t, std::size_t>;
    std::vector<Entry> candidates;
    candidates.reserve(score.size());
    for (const auto& [doc_id, sc] : score) {
        candidates.push_back({sc, doc_id});
    }

    auto worse_than = [](const Entry& a, const Entry& b) {
        if (a.first != b.first) {
            return a.first < b.first;
        }
        return a.second > b.second;
    };

    std::vector<Entry> best = top_k(candidates, k, worse_than);

    std::vector<std::size_t> result;
    result.reserve(best.size());
    for (const Entry& e : best) {
        result.push_back(e.second);
    }
    return result;
}
