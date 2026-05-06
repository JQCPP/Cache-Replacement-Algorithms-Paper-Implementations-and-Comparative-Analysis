# Cache-Replacement-Algorithms-Paper-Implementations-and-Comparative-Analysis

This project provides complete paper replications and C++ implementations of four classic cache replacement algorithms (ARC, 2Q, LRFU, MQ). Each algorithm is accompanied by detailed paper reading notes, implementation steps, complete code, and a comparison of advantages and disadvantages.

📚 Table of Contents
ARC: Adaptive Replacement Cache

2Q: Two-Queue Cache

LRFU: Least Recently/Frequently Used

MQ: Multi-Queue Second Level Cache

Algorithm Comparison and Summary

1. ARC: Adaptive Replacement Cache
📄 Paper Information
Title: ARC: A Self-Tuning, Low Overhead Replacement Cache

Authors: Nimrod Megiddo, Dharmendra S. Modha (IBM Almaden Research Center)

Conference: 2nd USENIX Conference on File and Storage Technologies (FAST 2003)

Link: USENIX

🎯 Core Idea
ARC maintains two actual cache lists (T1, T2) and two ghost lists (B1, B2), and dynamically adjusts a parameter p to achieve online adaptive balancing between recency and frequency. Ghost lists store only page identifiers (keys), providing historical feedback at a tiny space cost.

📐 Data Structures
cpp
template<typename Key, typename Value>
class ARCCache {
private:
    size_t c;                          // cache capacity (in pages)
    size_t p;                          // target size for T1, in [0, c]
    
    // Actual caches (store data)
    std::list<std::pair<Key, Value>> t1;  // pages seen exactly once (MRU at head)
    std::list<std::pair<Key, Value>> t2;  // pages seen at least twice
    
    // Ghost caches (store only keys)
    std::list<Key> b1;                 // ghosts from T1
    std::list<Key> b2;                 // ghosts from T2
    
    // Fast lookup maps
    std::unordered_map<Key, decltype(t1)::iterator> map_t1;
    std::unordered_map<Key, decltype(t2)::iterator> map_t2;
    std::unordered_map<Key, decltype(b1)::iterator> map_b1;
    std::unordered_map<Key, decltype(b2)::iterator> map_b2;
};
📝 Implementation Steps
Initialization
All queues empty, p = 0.

1. get(key) — Hit Handling
cpp
std::optional<Value> get(const Key& key) {
    auto it_t1 = map_t1.find(key);
    if (it_t1 != map_t1.end()) {
        // Hit in T1 -> promote to MRU of T2
        auto node = *it_t1->second;
        t1.erase(it_t1->second);
        t2.push_front(node);
        map_t2[key] = t2.begin();
        map_t1.erase(it_t1);
        return node.second;
    }
    
    auto it_t2 = map_t2.find(key);
    if (it_t2 != map_t2.end()) {
        // Hit in T2 -> move to MRU of T2
        auto node = *it_t2->second;
        t2.erase(it_t2->second);
        t2.push_front(node);
        map_t2[key] = t2.begin();
        return node.second;
    }
    
    return std::nullopt;
}
2. replace(fromB2) — Eviction Policy
cpp
void replace(bool fromB2) {
    // Condition: T1 not empty and (|T1| > p or (|T1| == p and fromB2))
    if (!t1.empty() && (t1.size() > p || (t1.size() == p && fromB2))) {
        // Evict LRU page from T1 (tail)
        auto victim = t1.back();
        Key k = victim.first;
        t1.pop_back();
        map_t1.erase(k);
        
        // Move key to MRU of B1 (head)
        b1.push_front(k);
        map_b1[k] = b1.begin();
        if (b1.size() > c) {   // limit ghost size
            Key old = b1.back();
            b1.pop_back();
            map_b1.erase(old);
        }
    } else if (!t2.empty()) {
        // Evict LRU page from T2
        auto victim = t2.back();
        Key k = victim.first;
        t2.pop_back();
        map_t2.erase(k);
        
        b2.push_front(k);
        map_b2[k] = b2.begin();
        if (b2.size() > c) {
            Key old = b2.back();
            b2.pop_back();
            map_b2.erase(old);
        }
    }
}
3. put(key, value) — Miss Handling
cpp
void put(const Key& key, const Value& value) {
    // Skip if already in cache (handled by get) – only misses here
    
    // Case 1: in B1 (ghost hit, recency important)
    auto it_b1 = map_b1.find(key);
    if (it_b1 != map_b1.end()) {
        b1.erase(it_b1->second);
        map_b1.erase(it_b1);
        
        // Increase p
        size_t delta = (b2.size() >= b1.size()) ? 1 : std::max(1u, (unsigned)(b2.size() / b1.size()));
        p = std::min(c, p + delta);
        
        replace(false);   // make room in actual cache
        t2.push_front({key, value});  // B1 hit goes to T2
        map_t2[key] = t2.begin();
        return;
    }
    
    // Case 2: in B2 (ghost hit, frequency important)
    auto it_b2 = map_b2.find(key);
    if (it_b2 != map_b2.end()) {
        b2.erase(it_b2->second);
        map_b2.erase(it_b2);
        
        // Decrease p
        size_t delta = (b1.size() >= b2.size()) ? 1 : std::max(1u, (unsigned)(b1.size() / b2.size()));
        p = (p >= delta) ? p - delta : 0;
        
        replace(true);
        t2.push_front({key, value});
        map_t2[key] = t2.begin();
        return;
    }
    
    // Case 3: completely new page
    if (t1.size() + t2.size() == c) {
        replace(false);
    }
    t1.push_front({key, value});
    map_t1[key] = t1.begin();
}
⚙️ Complete Code
See arc_cache.h in the source directory.

✅ Advantages
Fully adaptive: No user parameters, online learning of optimal policy.

O(1) time complexity: Same as LRU.

Scan‑resistant: One‑time scans do not pollute T2 hot data.

Empirically universal: Performs close to or better than offline optimal on many workloads.

❌ Disadvantages
Memory overhead: Ghost lists double the memory compared to LRU.

Patent restrictions: IBM holds several patents (US6996676, US7096321, etc.).

Implementation complexity: Much more complex than LRU.

Minor jitter under stable workloads: Might be slightly worse than offline optimal on pure IRM loads.

2. 2Q: Two‑Queue Cache
📄 Paper Information
Title: 2Q: A Low Overhead High Performance Buffer Management Replacement Algorithm

Authors: Theodore Johnson, Dennis Shasha

Conference: 20th International Conference on Very Large Data Bases (VLDB 1994)

Link: VLDB

🎯 Core Idea
2Q uses a probationary period to distinguish one‑time accesses from repeated accesses. New pages first go into a FIFO queue A1in. On a second hit, they are promoted to an LRU queue Am. A ghost FIFO queue A1out remembers evicted pages from A1in to identify pages that deserve promotion.

📐 Data Structures
cpp
template<typename Key, typename Value>
class TwoQCache {
private:
    size_t kin;          // capacity of A1in
    size_t kout;         // capacity of A1out
    size_t am_cap;       // Am capacity = c - kin
    
    std::list<Key> a1in;                     // FIFO probation queue
    std::list<Key> a1out;                    // ghost FIFO queue
    std::list<std::pair<Key, Value>> am;     // LRU hot data queue
    
    std::unordered_map<Key, decltype(a1in)::iterator> pos_a1in;
    std::unordered_map<Key, decltype(a1out)::iterator> pos_a1out;
    std::unordered_map<Key, Value> map_am;   // simplified, actual needs iterator
};
📝 Implementation Steps
Initialization
Typically set kin = c/3, kout = c/2

am_cap = c - kin

Helper Functions
cpp
void move_to_am(const Key& key, const Value& value) {
    if (map_am.size() >= am_cap) {
        auto victim = am.back();
        am.pop_back();
        map_am.erase(victim.first);
    }
    am.push_front({key, value});
    map_am[key] = value;
}

void insert_a1in(const Key& key, const Value& value) {
    a1in.push_front(key);
    pos_a1in[key] = a1in.begin();
    
    if (a1in.size() > kin) {
        // Evict oldest from A1in (tail)
        Key evicted = a1in.back();
        a1in.pop_back();
        pos_a1in.erase(evicted);
        
        // Move to A1out head
        a1out.push_front(evicted);
        pos_a1out[evicted] = a1out.begin();
        if (a1out.size() > kout) {
            Key old = a1out.back();
            a1out.pop_back();
            pos_a1out.erase(old);
        }
    }
}
get(key)
cpp
std::optional<Value> get(const Key& key) {
    // Check Am
    auto it_am = map_am.find(key);
    if (it_am != map_am.end()) {
        // Move to MRU of Am (simplified)
        return it_am->second;
    }
    
    // Check A1in
    auto it_a1in = pos_a1in.find(key);
    if (it_a1in != pos_a1in.end()) {
        // Promote to Am
        a1in.erase(it_a1in->second);
        pos_a1in.erase(it_a1in);
        // Need value; simplified here
        return Value();
    }
    return std::nullopt;
}
put(key, value)
cpp
void put(const Key& key, const Value& value) {
    // Already in cache: update (handled by get)
    if (map_am.find(key) != map_am.end()) return;
    if (pos_a1in.find(key) != pos_a1in.end()) {
        a1in.erase(pos_a1in[key]);
        pos_a1in.erase(key);
        move_to_am(key, value);
        return;
    }
    
    // Check A1out ghost
    auto it_a1out = pos_a1out.find(key);
    if (it_a1out != pos_a1out.end()) {
        a1out.erase(it_a1out->second);
        pos_a1out.erase(it_a1out);
        move_to_am(key, value);
        return;
    }
    
    // Completely new page
    insert_a1in(key, value);
}
⚙️ Complete Code
See two_q_cache.h.

✅ Advantages
O(1) time complexity: All operations constant time.

Scan‑resistant: One‑time scans never enter Am.

Low memory overhead: Ghost queue smaller than ARC’s.

Relatively simple implementation.

❌ Disadvantages
Needs parameter tuning: kin and kout greatly affect performance; no universal optimum.

Lack of adaptivity: Fixed parameters cannot respond to workload changes.

Ghost queue still consumes extra memory.

Slow response to workload shifts: Needs two accesses to promote a page.

3. LRFU: Least Recently/Frequently Used
📄 Paper Information
Title: LRFU: A Spectrum of Policies that Subsumes the Least Recently Used and Least Frequently Used Policies

Authors: Donghee Lee, Jongmoo Choi, Jong-Hun Kim, Sam H. Noh, Sang Lyul Min, Yookun Cho, Chong-Sang Kim

Journal: IEEE Transactions on Computers, Vol. 50, No. 12, 2001

DOI: 10.1109/TC.2001.970573

🎯 Core Idea
LRFU maintains a weight value C(x) for each page using an exponential smoothing formula that captures both recency and frequency. A parameter λ ∈ [0,1] controls the forgetting rate: λ→0 approximates LRU; λ→1 approximates LFU. On eviction, the page with the smallest C(x) is chosen.

Update formulas (discrete time):

If page x is accessed at time τ: Cτ(x) = 1 + λ·Cτ‑1(x)

Otherwise: Cτ(x) = λ·Cτ‑1(x)

📐 Data Structures
cpp
template<typename Key, typename Value>
class LRFUCache {
private:
    struct Entry {
        Key key;
        Value value;
        double cr;           // current weight
        uint64_t last_time;  // last access timestamp
    };
    
    size_t capacity;
    double lambda;           // decay factor
    uint64_t clock;          // global timestamp
    
    std::unordered_map<Key, Entry> cache;
    std::set<std::pair<double, Key>> cr_order;  // sorted by C value
};
📝 Implementation Steps
Fast update_cr using exponentiation
cpp
void update_cr_fast(Entry& e, bool hit) {
    uint64_t steps = clock - e.last_time;
    if (steps > 0) {
        e.cr = e.cr * pow(lambda, steps);
    }
    if (hit) {
        e.cr = 1.0 + lambda * e.cr;
    }
    e.last_time = clock;
}
get(key)
cpp
std::optional<Value> get(const Key& key) {
    auto it = cache.find(key);
    if (it == cache.end()) return std::nullopt;
    
    clock++;
    Entry e = it->second;
    update_cr_fast(e, true);
    
    cr_order.erase({it->second.cr, key});
    cr_order.insert({e.cr, key});
    it->second = e;
    
    return e.value;
}
evict_one()
cpp
void evict_one() {
    auto it = cr_order.begin();
    Key k = it->second;
    cr_order.erase(it);
    cache.erase(k);
}
put(key, value)
cpp
void put(const Key& key, const Value& value) {
    clock++;
    auto it = cache.find(key);
    if (it != cache.end()) {
        Entry e = it->second;
        update_cr_fast(e, true);
        e.value = value;
        cr_order.erase({it->second.cr, key});
        cr_order.insert({e.cr, key});
        it->second = e;
        return;
    }
    
    if (cache.size() >= capacity) {
        evict_one();
    }
    Entry new_e{key, value, 1.0, clock};
    cache[key] = new_e;
    cr_order.insert({new_e.cr, key});
}
⚙️ Complete Code
See lrfu_cache.h.

✅ Advantages
Theoretical unification: LRU and LFU are special cases; provides a continuous spectrum.

Tunable: λ allows smooth adaptation to different workloads.

Mathematically elegant: Exponential decay model is well‑grounded.

❌ Disadvantages
O(log c) time complexity: Needs priority queue / ordered set.

Extremely high computational overhead: Floating point and exponentiation, 30–50x slower than LRU.

λ must be tuned offline: No built‑in adaptivity.

Weak scan resistance: Scanning pages also get non‑zero C values, may evict hot data.

Memory overhead: Stores a float and a timestamp per page.

4. MQ: Multi‑Queue Second Level Cache
📄 Paper Information
Title: The Multi-Queue Replacement Algorithm for Second Level Buffer Caches

Authors: Yuanyuan Zhou, James Philbin, Kai Li

Conference: USENIX Annual Technical Conference (USENIX 2001)

Link: USENIX

🎯 Core Idea
MQ is designed specifically for second‑level caches, where the access stream consists of misses from the first‑level cache – inherently lacking temporal locality. MQ maintains m LRU queues (typically m=8) that are frequency‑based: pages are promoted to higher queues as their access frequency increases, obtaining longer lifetimes. A ghost buffer Qout remembers the frequency of evicted pages to avoid complete information loss.

Key features: Frequency‑to‑queue mapping (e.g., Q0: 1 access, Q1: 2‑3, Q2: 4‑7, ...), lifetime controlled by expireTime, and demotion after timeout.

📐 Data Structures
cpp
template<typename Key, typename Value>
class MQCache {
private:
    struct Entry {
        Key key;
        Value value;
        int freq;
        std::chrono::steady_clock::time_point last_access;
    };
    
    struct FreqEntry {
        Key key;
        int freq;
    };
    
    size_t m;                               // number of queues
    std::vector<std::list<Entry>> queues;   // Q0 .. Qm-1
    std::list<FreqEntry> qout;              // ghost buffer
    std::chrono::seconds expire_time;
    
    std::unordered_map<Key, std::pair<size_t, typename std::list<Entry>::iterator>> pos;
    std::unordered_map<Key, int> qout_map;
    
    size_t get_queue_index(int freq) {
        if (freq <= 1) return 0;
        return std::min(m-1, (size_t)std::log2(freq));
    }
};
📝 Implementation Steps
Promotion on hit
cpp
void promote(Entry& e, size_t old_q) {
    e.freq++;
    size_t new_q = get_queue_index(e.freq);
    e.last_access = std::chrono::steady_clock::now();
    
    auto it = pos[e.key];
    queues[old_q].erase(it.second);
    
    queues[new_q].push_front(e);
    pos[e.key] = {new_q, queues[new_q].begin()};
}
Demotion (lazy check)
cpp
void demote_if_expired() {
    auto now = std::chrono::steady_clock::now();
    for (size_t q = 1; q < m; ++q) {
        auto& lst = queues[q];
        for (auto it = lst.begin(); it != lst.end(); ) {
            if (it->last_access + expire_time < now) {
                Entry e = *it;
                it = lst.erase(it);
                pos.erase(e.key);
                e.freq = std::max(1, e.freq / 2);   // halve frequency
                size_t new_q = get_queue_index(e.freq);
                queues[new_q].push_front(e);
                pos[e.key] = {new_q, queues[new_q].begin()};
            } else {
                ++it;
            }
        }
    }
}
get(key)
cpp
std::optional<Value> get(const Key& key) {
    auto it = pos.find(key);
    if (it != pos.end()) {
        size_t q_idx = it->second.first;
        auto& lst = queues[q_idx];
        auto node_it = it->second.second;
        Entry e = *node_it;
        lst.erase(node_it);
        promote(e, q_idx);
        return e.value;
    }
    return std::nullopt;
}
put(key, value)
cpp
void put(const Key& key, const Value& value) {
    // Check if in Qout
    auto qit = qout_map.find(key);
    if (qit != qout_map.end()) {
        int freq = qit->second;
        // Remove from Qout (simplified)
        qout_map.erase(qit);
        freq++;
        size_t q = get_queue_index(freq);
        if (get_total_size() >= capacity) {
            demote_if_expired();
            evict_from_lowest();
        }
        Entry e{key, value, freq, std::chrono::steady_clock::now()};
        queues[q].push_front(e);
        pos[key] = {q, queues[q].begin()};
        return;
    }
    
    // Completely new page
    if (get_total_size() >= capacity) {
        demote_if_expired();
        evict_from_lowest();
    }
    Entry e{key, value, 1, std::chrono::steady_clock::now()};
    queues[0].push_front(e);
    pos[key] = {0, queues[0].begin()};
}
Eviction from the lowest non‑empty queue
cpp
void evict_from_lowest() {
    for (size_t i = 0; i < m; ++i) {
        if (!queues[i].empty()) {
            Entry victim = queues[i].back();
            queues[i].pop_back();
            pos.erase(victim.key);
            // Move to Qout
            qout.push_front({victim.key, victim.freq});
            qout_map[victim.key] = victim.freq;
            if (qout.size() > capacity) {
                FreqEntry old = qout.back();
                qout.pop_back();
                qout_map.erase(old.key);
            }
            return;
        }
    }
}
⚙️ Complete Code
See mq_cache.h.

✅ Advantages
Optimised for second‑level caches: Handles the miss‑stream characteristics.

Frequency‑based tiers: Hot pages get longer lifetimes.

History buffer: Qout retains frequency of evicted pages.

O(1) time for most operations.

❌ Disadvantages
Many parameters: Number of queues m, expire_time, per‑queue capacities need tuning.

High memory overhead: ~80‑88 bytes per entry, much more than LRU.

Complex implementation: Demotion and dynamic queue adjustments are intricate.

Limited adaptivity: Fixed parameters do not adapt to workload changes.

5. Algorithm Comparison and Summary
5.1 Core Feature Comparison
Feature	ARC	2Q	LRFU	MQ
Time Complexity	O(1)	O(1)	O(log c)	O(1)
Space Overhead (per page)	2 pointers + ghost	1 pointer + ghost	float + timestamp	80‑88 bytes
Number of Parameters	0	2 (kin,kout)	1 (λ)	many (m, expire, etc.)
Scan Resistance	Excellent	Good	Weak	Good
Adaptivity	Online self‑tuning	None	None	None (fixed)
Implementation Complexity	High	Medium	Medium	Highest
Typical Use Cases	General, variable workloads	Databases, stable workloads	Theoretical models	Second‑level caches, storage controllers
5.2 Hit Ratio Performance (based on paper data)
Workload	Cache Size	LRU	ARC	2Q	MQ	Notes
SPC1-like	4GB	9.19%	20%	17.88%	14.96%	ARC significantly better
Workstation disk	16MB	4.24%	23.82%	—	—	ARC > 5× improvement
OLTP	2000 pages	42.47%	46.08%	46.53%	44.10%	2Q and ARC similar
P12	65536 pages	14.43%	26.09%	27.46%	20.82%	2Q slightly better
Merge(S)	1GB	27.62%	40.44%	35.39%	40.13%	ARC and MQ close
5.3 CPU Overhead (relative to LRU)
Algorithm	Relative CPU Time	Notes
LRU	1.0x	baseline
ARC	1.0x – 1.2x	almost same as LRU
2Q	1.2x – 1.5x	slightly higher
MQ	2.0x – 3.0x	checks multiple queues
LRFU	30x – 50x	floating point + heap operations
5.4 Selection Guidelines
General high‑performance caching: Choose ARC (e.g., ZFS) if patent issues are not a concern.

Databases / stable workloads: 2Q offers good cost‑effectiveness and simplicity.

Second‑level caches / storage controllers: MQ (more specialised) or ARC (more general).

Theoretical research: LRFU provides a unifying framework, but not for production.

5.5 Patent and Legal Considerations
ARC: IBM holds several patents (US6996676, US7096321, US7058766, etc.). Commercial use may require licensing.

2Q: Also has related patents (e.g., US5787473).

LRFU and MQ: Patent status is less restrictive, but still verify for commercial use.

This code is for educational and research purposes only. For production, consult legal counsel.

------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
Detailed Analysis of Memory Page Replacement Algorithms in Modern Databases
This document explains the cache replacement algorithms used by major database systems, including their design rationale, advantages, and trade-offs.

Overview
Database System	Core Algorithm	Key Features	Memory Footprint	Scan Resistance
PostgreSQL	Clock Sweep	Almost LRU performance, low CPU overhead	~shared_buffers + 25 MB	Excellent (Buffer Ring isolation)
MySQL InnoDB	Midpoint Insertion LRU	Cold-hot partition, default 3/8 old sublist	Default pool 128 MB	Good (midpoint insertion)
Oracle	Touch Count (TCH)	Access frequency based retention	Major part of SGA	Average (aging threshold adjustable)
SQL Server	LRU-K / LRU with Disfavoring	Recognizes large scans, auto‑demotion	Controlled by max server memory	Good (disfavoring large scans)
MongoDB	ReadGen / Midpoint Insertion	Read generation mechanism, approximates midpoint insertion	WT Cache + FS Cache	Good (midpoint insertion)
Redis	Approximate LRU / LFU (sampling)	Lightweight, performance sensitive	maxmemory	Not applicable
DuckDB	mClock	Multi‑dimensional (frequency, recency, size) for analytical workloads	On‑demand buffering	Excellent
LeanStore	LIRS / ARC (pluggable)	Highly adaptive, research oriented	High	Excellent
Elasticsearch	Multi‑Queue	Tiered caching for search access patterns	JVM heap + off‑heap	Good
ClickHouse	No built‑in algorithm	Relies on OS page cache, performs full table scans efficiently	No separate buffer pool	N/A
In‑Depth Explanations
1. PostgreSQL: Clock Sweep for Simplicity and Efficiency
Idea: Instead of maintaining a strict LRU list, PostgreSQL uses a Clock Sweep algorithm. All buffer slots form a circular array with a global hand (clock hand) that moves sequentially. Each buffer header has a usage_count that is incremented on access and decremented when the hand passes over it. A page with usage_count == 0 becomes the victim.

Advantages: No global LRU list means less lock contention and lower CPU overhead. Large sequential scans (e.g., VACUUM) are isolated using Buffer Ring – a dedicated small ring that prevents them from polluting the main buffer pool.

2. MySQL InnoDB: Midpoint Insertion LRU for Scan Resistance
Idea: InnoDB splits the LRU list into new (young) and old sublists. Newly read pages are not added to the MRU (most recent used) end, but inserted at the midpoint (the boundary between young and old). By default, 3/8 (≈37.5%) of the buffer pool is reserved for the old sublist.

Promotion rule: A page is moved to the head of the young sublist only when it is accessed for the second time while residing in the old sublist (or after a configurable innodb_old_blocks_time). This ensures that pages touched by a full table scan quickly age out from the old sublist without contaminating the hot (young) area.

3. Oracle: Touch Count (TCH) Based on Access Heat
Idea: Oracle abandoned strict LRU for Touch Count. Each buffer header maintains a TCH counter that is incremented on each access. New pages are placed at the cold end of the LRU chain. During memory pressure, Oracle scans from the cold end; victims are those with TCH below a threshold (_db_percent_hot_default). Pages with high TCH are promoted to the hot end and their TCH is reset.

Effect: Frequently accessed pages are retained for a long time, while the hot region size is capped to prevent overflow.

4. SQL Server: LRU-K with Disfavoring of Large Scans
Idea: SQL Server implements a variant of LRU-K (considering the last K references). It separates the buffer into hot and cold clocks and uses Disfavoring to protect against large scans. When a scan (e.g., table scan) exceeds 10% of the buffer pool, all pages brought in by that scan are marked as "disfavored". These pages are eligible for immediate eviction once the scan finishes.

Additional features: Buffer Pool Extension (BPE) allows SSD as a second‑level cache, operated by a simple LRU.

5. MongoDB (WiredTiger): Read Generation – Midpoint Insertion Approximation
Idea: WiredTiger stores a read generation number with each page. New pages are assigned a generation slightly older than the current generation but newer than the eviction threshold. On a hit, the page’s generation is updated to the latest value. Eviction prefers pages with the oldest generation. This approximates midpoint insertion without a global LRU list. The read_once configuration can mark pages as single‑use, making them eligible for fast eviction.

6. Redis: Approximate LRU / LFU via Sampling
Idea: To avoid the overhead of a global LRU, Redis samples a small number of keys (default 5) from the pool of candidates (all keys or only volatile keys, depending on maxmemory-policy). It then evicts the least recently used (approx‑LRU) or least frequently used (approx‑LFU) among the sampled set.

Approx‑LRU: Each key stores a last‑access time. The sample is compared and the oldest is evicted.

Approx‑LFU: Uses a counter with logarithmic decay. The sample is evicted based on the counter (frequency).

The sampling size maxmemory-samples offers a trade‑off between precision and speed.

7. DuckDB: mClock – Multi‑dimensional Decision
Idea: DuckDB adopts mClock, originally designed for storage systems, which considers multiple Page/Block attributes: frequency, recency, and size. Each page is assigned a weight that combines these factors. When the buffer is full, the page with the lowest weight is evicted. mClock handles analytical workloads (large scans, mixed access patterns) very well and automatically adjusts to avoid pollution.

8. Elasticsearch (Lucene): Multi‑Queue Tiered Filtering
Idea: Elasticsearch builds on Lucene’s Multi‑Queue caching. Files are split into multiple tiers (queues) based on access frequency. A page must survive eviction from lower tiers to move upwards. When memory is tight, pages are evicted from the lowest non‑empty tier. This layered approach ensures cold entries are quickly discarded, while hot segments stay in memory.

9. ClickHouse: No Built‑in Buffer Pool
Idea: ClickHouse intentionally does not implement a database‑managed buffer pool. Instead, it relies entirely on the operating system’s page cache. Each query reads data directly from files (or compressed blocks), and the OS decides what to cache. ClickHouse optimizes for full‑table scans and columnar compression, making a separate buffer pool unnecessary and often counterproductive.

Scan Resistance and Adaptivity Comparison
DBMS	Scan Protection Mechanism	Adaptivity
PostgreSQL	Buffer Ring isolates maintenance operations	Fixed Clock sweep
MySQL/InnoDB	Midpoint insertion, old sublist threshold	Static partition; tunable innodb_old_blocks_time
Oracle	Touch count aging threshold	Dynamic via TCH promotion/demotion
SQL Server	Disfavoring for large scans; also uses LRU‑K	Adaptive demotion
MongoDB	Midpoint insertion, read_once hint	Some static; configurable
Redis	Sampling only – not needed for scans	Static sampling size
DuckDB	mClock intrinsic weight	Adaptive (multi‑dim weight)
Elasticsearch	Tiered queues	Fixed tiers
ClickHouse	N/A – relies on OS	OS page cache policy
Latest Research & Future Trends (as of 2025)
Based on a 2025 survey (arXiv, "Evolution of Buffer Management in Database Systems"):

Machine Learning Integration: Traditional heuristics cannot adapt to dynamic workloads. Recent works use ML models to predict future access patterns and adjust replacement policy on‑the‑fly, achieving 8–19% higher hit rates over ARC/LRU.

Persistence Memory (PM) Aware Management: New memory technologies (e.g., Intel Optane) blur the line between DRAM and storage. Hybrid policies place write‑intensive data in DRAM and cold data in PM, with persistence aware eviction.

Disaggregated Memory: In RDMA‑connected memory pools, caching must coordinate across remote nodes. Hierarchical replacement algorithms are emerging.

eBPF‑Driven Extensions: The Linux kernel eBPF allows dynamic injection of custom eviction logic without recompiling, enabling real‑time policy changes.

Research Databases: LeanStore and Umbra implement pluggable policies (LIRS, ARC, Clock) for experimental validation in production‑like settings.

How to Choose an Algorithm?
Workload Type	Recommended Algorithms	Reason
Traditional OLTP (many small transactions)	MySQL Midpoint LRU, Oracle TCH, PostgreSQL Clock	Low overhead, good hit ratio for repeated accesses
Analytical / OLAP (large scans, aggregations)	DuckDB mClock, LeanStore LIRS/ARC, PostgreSQL with ring buffers	Strong scan resistance, multi‑attribute decision
In‑memory / Caching (Redis, Memcached)	Approximate LRU/LFU (sampling)	Extreme performance, acceptable precision
Search / Logging (Elasticsearch)	Multi‑Queue, LRU	Tiered eviction, handles mixed read/write
Multi‑tenant / Mixed	SQL Server Disfavoring, Oracle TCH	Protection against noisy neighbors
