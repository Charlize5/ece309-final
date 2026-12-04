#!/usr/bin/env bash
# Scans for the forbidden shortcuts in spec section 7.3. Comment lines are ignored.
cd "$(dirname "$0")/.." || exit 1
bad=0
chk() {   # chk <regex> <file...>
  local re=$1; shift
  for f in "$@"; do
    [ -f "$f" ] || continue
    hits=$(grep -nE "$re" "$f" | grep -vE '^[0-9]+:[[:space:]]*(//|\*)')
    if [ -n "$hits" ]; then echo "FORBIDDEN in $f:"; echo "$hits"; bad=1; fi
  done
}
SORTS='std::(sort|stable_sort|partial_sort|nth_element|priority_queue|make_heap|push_heap|pop_heap|sort_heap)\b'
chk "$SORTS|std::(multi)?(set|map)\b|<(set|map)>"                  include/util/min_heap.h
chk "std::(list|deque|forward_list)\b|<(list|deque|forward_list)>" include/util/lru_cache.h
chk "std::(unordered_)?(multi)?(map|set)\b|<(map|set|unordered_map|unordered_set)>" \
    include/memory/memory_index.h src/memory/memory_index.cpp
chk "$SORTS|std::(multi)?(set|map)\b|<(set|map)>"                  src/memory/context_builder.cpp
chk "$SORTS"                                                       src/skills/skill_index.cpp
[ $bad -eq 0 ] && echo "No forbidden shortcuts found." || echo "Fix the lines above."
exit $bad
