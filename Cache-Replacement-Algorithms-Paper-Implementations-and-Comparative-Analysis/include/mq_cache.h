#ifndef MQ_CACHE_H
#define MQ_CACHE_H

#include <list>
#include <vector>
#include <unordered_map>
#include <optional>
#include <chrono>
#include <cmath>
#include <algorithm>
#include <cstddef>

namespace mq {

template<typename Key, typename Value>
class MQCache {
public:
    MQCache(size_t capacity, size_t num_queues = 8, 
            std::chrono::seconds expire = std::chrono::seconds(30))
        : cap(capacity), m(num_queues), expire_time(expire), queues(num_queues) {}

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

    void put(const Key& key, const Value& value) {
        // Already in cache? handled by get, but we still check
        if (pos.find(key) != pos.end()) return;

        // Check Qout (ghost)
        auto qit = qout_map.find(key);
        if (qit != qout_map.end()) {
            int freq = qit->second;
            // Remove from Qout
            // Need to remove from list; we store only map for simplicity
            qout_map.erase(qit);
            freq++;
            size_t q = get_queue_index(freq);
            if (total_size() >= cap) {
                demote_expired();
                evict_lowest();
            }
            Entry e{key, value, freq, std::chrono::steady_clock::now()};
            queues[q].push_front(e);
            pos[key] = {q, queues[q].begin()};
            return;
        }

        // Completely new page
        if (total_size() >= cap) {
            demote_expired();
            evict_lowest();
        }
        Entry e{key, value, 1, std::chrono::steady_clock::now()};
        queues[0].push_front(e);
        pos[key] = {0, queues[0].begin()};
    }

    size_t size() const { return total_size(); }
    size_t capacity() const { return cap; }

private:
    struct Entry {
        Key key;
        Value value;
        int freq;
        std::chrono::steady_clock::time_point last_access;
    };

    size_t cap;
    size_t m;
    std::chrono::seconds expire_time;
    std::vector<std::list<Entry>> queues;
    std::unordered_map<Key, int> qout_map;   // key -> frequency (ghost)
    std::unordered_map<Key, std::pair<size_t, typename std::list<Entry>::iterator>> pos;

    size_t get_queue_index(int freq) const {
        if (freq <= 1) return 0;
        return std::min(m-1, static_cast<size_t>(std::log2(freq)));
    }

    size_t total_size() const {
        size_t sum = 0;
        for (const auto& q : queues) sum += q.size();
        return sum;
    }

    void promote(Entry& e, size_t old_q) {
        e.freq++;
        size_t new_q = get_queue_index(e.freq);
        e.last_access = std::chrono::steady_clock::now();
        queues[new_q].push_front(e);
        pos[e.key] = {new_q, queues[new_q].begin()};
    }

    void demote_expired() {
        auto now = std::chrono::steady_clock::now();
        for (size_t q = 1; q < m; ++q) {
            auto& lst = queues[q];
            for (auto it = lst.begin(); it != lst.end(); ) {
                if (it->last_access + expire_time < now) {
                    Entry e = *it;
                    it = lst.erase(it);
                    pos.erase(e.key);
                    e.freq = std::max(1, e.freq / 2);
                    size_t new_q = get_queue_index(e.freq);
                    queues[new_q].push_front(e);
                    pos[e.key] = {new_q, queues[new_q].begin()};
                } else {
                    ++it;
                }
            }
        }
    }

    void evict_lowest() {
        for (size_t i = 0; i < m; ++i) {
            if (!queues[i].empty()) {
                Entry victim = queues[i].back();
                queues[i].pop_back();
                pos.erase(victim.key);
                // Insert into Qout ghost
                qout_map[victim.key] = victim.freq;
                if (qout_map.size() > cap) {
                    // Simply erase one; real Qout is a list with order
                    // For simplicity, we just remove the oldest by scanning, but here we skip.
                    // Full implementation would maintain a list.
                }
                return;
            }
        }
    }
};

} // namespace mq

#endif // MQ_CACHE_H