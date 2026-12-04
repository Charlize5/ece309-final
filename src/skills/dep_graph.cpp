// src/skills/dep_graph.cpp — YOU IMPLEMENT. Spec §6.2.
//^^ :( 
#include "skills/dep_graph.h"



#include <algorithm>
#include <unordered_set>//? 

bool DepGraph::add_node(const std::string& name) {
    return requires_.emplace(name, std::vector<std::string>{}).second;
}

bool DepGraph::add_edge(const std::string& from, const std::string& to) {
    auto it = requires_.find(from);
    if (it == requires_.end()) {
        return false;//aligns with spec: "Returns false (and adds nothing) if `from` is not a node"
    }
    auto& deps = it->second;
    if (std::find(deps.begin(), deps.end(), to) != deps.end()) {
        return false;
    }
    deps.push_back(to);
    required_by_[to].push_back(from);
    return true;
}

bool DepGraph::has_node(const std::string& name) const {
    return requires_.find(name) != requires_.end();
}

std::size_t DepGraph::node_count() const noexcept {
    return requires_.size();
}

const std::vector<std::string>& DepGraph::requirements(const std::string& name) const {
    // Return the stored list; for an unknown name return a reference
    // to an empty vector that outlives the call (e.g. a function-local
    // static const).
    auto it = requires_.find(name);//thank god for auto
    if (it == requires_.end()) {
        static const std::vector<std::string> kNone;
        return kNone;
    }
    return it->second;
}

bool DepGraph::dfs(const std::string& node, std::unordered_map<std::string, int>& color,
                   std::vector<std::string>& path, std::vector<std::string>* out,
                   std::string* error) const {
    // 0 = white (unvisited), 1 = gray (on current path), 2 = black (finished)
    color[node] = 1;
    path.push_back(node);

    for (const std::string& next : requirements(node)) {
        if (!has_node(next)) {
            if (error != nullptr) {
                *error = "missing: " + next + " (required by " + node + ")";
            }
            return false; //error 404
        }
        int c = color[next]; //NEXT
        if (c == 1) {
            if (error != nullptr) {
                auto start = std::find(path.begin(), path.end(), next);
                std::string msg = "cycle: ";
                for (auto it = start; it != path.end(); ++it) {
                    msg += *it + " -> "; //point literally
                }
                msg += next;
                *error = std::move(msg);
            }
            return false;
        }
        if (c == 0) {
            if (!dfs(next, color, path, out, error)) {
                return false;
            }
        }
    }

    path.pop_back();
    color[node] = 2;
    out->push_back(node);
    return true;
}

bool DepGraph::order_from(const std::string& root, std::vector<std::string>* out,
                          std::string* error) const {
    // DFS with three colors (white / gray = on the current path /
    // black = finished). Spec §6.2 gives the exact error strings, and
    // Appendix D traces the diamond.
    // Clues:
    //  * Keep a vector<string> path of the gray nodes: push_back when a node
    //    turns gray, pop_back when it turns black. When an edge reaches a
    //    gray node x, the cycle is the part of path from x to the end, then
    //    x again. Check yourself with a>b, a>c, c>a: the answer is
    //    "cycle: a -> c -> a" (b is already finished and must not appear).
    //  * Append a node to *out when it turns BLACK (after its requirements),
    //    never when it turns gray.
    //  * Order of checks for each edge: missing node, then gray (cycle),
    //    then white (visit). Black: skip, that is not a cycle.
    //  * Separators are exactly " -> " (space, dash, greater-than, space).
    if (!has_node(root)) { //check != logic
        if (error != nullptr) {
            *error = "unknown: " + root;
        }
        return false;
    }

    std::vector<std::string> order; //order of operations
    std::unordered_map<std::string, int> color;
    std::vector<std::string> path; //node path for cycle detection

    if (!dfs(root, color, path, &order, error)) { //df succuess??
        return false;
    }

if (out != nullptr) { //check null
        *out = std::move(order);
    }
    return true;
}

std::vector<std::string> DepGraph::dependents(const std::string& name) const {
    // BFS over the reversed edges.
    // Clues:
    //  * Mark `name` itself as seen before you start, so a cycle can't add
    //    it to the result.
    //  * The order is by (distance, name). Easiest: sort each BFS level
    //    alphabetically before appending it. Sorting the whole result by
    //    name alone loses the nearest-first order.
    //  * std::queue<std::pair<std::string, int>> (node, distance) works, or
    //    process one level (a vector) at
    
    
    //a time.
    std::vector<std::string> result;


    std::unordered_set<std::string> visited;
    visited.insert(name);

    std::vector<std::string> current_level = {name};

    while (!current_level.empty()) {
        std::vector<std::string> next_level;
        for (const std::string& u : current_level) {
            auto it = required_by_.find(u);
            if (it == required_by_.end()) {
                continue;
            }
            for (const std::string& dep : it->second) {
                if (visited.insert(dep).second) {
                    next_level.push_back(dep);
                }
            }
        }
        std::sort(next_level.begin(), next_level.end());
        for (const std::string& dep : next_level) {
            result.push_back(dep);
        }
        current_level = std::move(next_level);
    }

    return result; //
}
