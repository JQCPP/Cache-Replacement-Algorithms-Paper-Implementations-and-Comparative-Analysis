#ifndef LRFU_CACHE_H
#define LRFU_CACHE_H

#include <unordered_map>
#include <set>
#include <optional>
#include <cmath>
#include <cstdint>

namespace lrfu { 
template <typename K, typename V>
class LRFUCache {
    public:
    LRFUCache(size_t cap, double lambda) : cap(cap), lambda(lambda), clock(0) {}

    std::optional<V> get(const K& key) {
        clock++;
        auto it = cache.find(key);
        if (it == cache.end()) {
            return std::nullopt;
        }

        update_cr(it->second, true);
        cr_order.erase(std::make_pair(it->second.cr, it->first));
        cr_order.insert(std::make_pair(it->second.cr, it->first));
        return it->second.value;
    }

    void put(const K& key, const V& value) { 
        clock++;
        auto it = cache.find(key);
        if (it != cache.end()) {
            update_cr(it->second, true);
            cr_order.erase(std::make_pair(it->second.cr, key));
            cr_order.insert(std::make_pair(it->second.cr, key));
            return;
        }

        if (cache.size() == cap) {
            evict_one();
        }

        Entry e{key, value, 1.0, clock};
        cache[key] = e;
        cr_order.insert(std::make_pair(e.cr, key));
    }
    size_t size() const { return cache.size(); }
    size_t capacity() const { return cap; }
    private:
    struct Entry{
        K key;
        V value;
        double cr ;
        uint64_t last_time;
    };
    size_t cap ;
    double lambda;
    uint64_t clock ;

    std::unordered_map<K , Entry> cache ;
    std::set<std::pair<double , K>> cr_order ;
    void update_cr(Entry& e, bool hit) {
        uint64_t steps = clock - e.last_time;
        if (steps > 0) {
            e.cr = e.cr * std::pow(lambda, static_cast<double>(steps));
        }
        if (hit) {
            e.cr = 1.0 + lambda * e.cr;
        }
        e.last_time = clock;
    }

    void evict_one() {
        auto it = cr_order.begin();
        K k = it->second;
        cr_order.erase(it);
        cache.erase(k);
    }
};

}; // namespace lrfu


#endif // LRFU_CACHE_H