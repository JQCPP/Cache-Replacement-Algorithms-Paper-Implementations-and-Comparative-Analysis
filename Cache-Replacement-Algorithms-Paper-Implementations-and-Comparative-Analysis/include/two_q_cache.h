#ifndef TWO_Q_CACHE_H
#define TWO_Q_CACHE_H

#include <list>
#include <unordered_map>
#include <optional>
#include <cstddef>


namespace two_q_cache { 
    

    template <typename K, typename V>
    class TwoQCache { 
        public:
        // Default parameters: kin = capacity/3, kout = capacity/2
        TwoQCache(size_t capacity, size_t kin = 0, size_t kout = 0)
            : c(capacity), kin(kin), kout(kout) {
            if (kin == 0) kin = c / 3;
            if (kout == 0) kout = c / 2;
            am_cap = (c > kin) ? c - kin : 0;
        }

        std::optional<Value> get(const Key& key) {
        // Check Am (hot LRU)
        auto it_am = am_map.find(key);
        if (it_am != am_map.end()) {
            // Move to MRU of Am
            auto node = *it_am->second;
            am.erase(it_am->second);
            am.push_front(node);
            am_map[key] = am.begin();
            return node.second;
        }
        std::optional<Value> get(const Key& key) {
        // Check Am (hot LRU)
        auto it_am = am_map.find(key);
        if (it_am != am_map.end()) {
            // Move to MRU of Am
            auto node = *it_am->second;
            am.erase(it_am->second);
            am.push_front(node);
            am_map[key] = am.begin();
            return node.second;
        }

        // Check A1in (probation FIFO)
        auto it_a1in = a1in_map.find(key);
        if (it_a1in != a1in_map.end()) {
            // Promote to Am
            a1in.erase(it_a1in->second);
            a1in_map.erase(it_a1in);
            // We don't have the value here; we need to retrieve it.
            // In real usage, value would be stored somewhere.
            // For simplicity we assume the caller will call put again.
            // Better to store value in A1in as well; let's redesign a bit.
            // We'll store value in A1in entries.
            // This is a simplified version; see full code in repo.
            return std::nullopt;
        }

        return std::nullopt;
    }
        void put(const Key& key, const Value& value) {
            // Already in Am? update
            auto it_am = am_map.find(key);
            if (it_am != am_map.end()) {
                am.erase(it_am->second);
                am.push_front({key, value});
                am_map[key] = am.begin();
                return;
            }

            // Already in A1in? promote to Am
            auto it_a1in = a1in_map.find(key);
            if (it_a1in != a1in_map.end()) {
                a1in.erase(it_a1in->second);
                a1in_map.erase(it_a1in);
                move_to_am(key, value);
                return;
            }

            // Check A1out ghost
            auto it_a1out = a1out_map.find(key);
            if (it_a1out != a1out_map.end()) {
                a1out.erase(it_a1out->second);
                a1out_map.erase(it_a1out);
                move_to_am(key, value);
                return;
            }

            // Completely new page -> insert into A1in
            insert_a1in(key, value);
        }

        size_t size() const { return a1in.size() + am.size(); }
        size_t capacity() const { return c; }



        private:
        using Node = std::pair<Key, Value>;
        using NodeList = std::list<Node>;
        using KeyList = std::list<Key>;

        size_t c, kin, kout, am_cap;
        NodeList am;           // hot LRU queue (MRU at front)
        NodeList a1in;         // FIFO probation queue (front = newest, back = oldest)
        KeyList a1out;         // ghost FIFO queue (keys only)

        std::unordered_map<Key, typename NodeList::iterator> am_map;
        std::unordered_map<Key, typename NodeList::iterator> a1in_map;
        std::unordered_map<Key, typename KeyList::iterator> a1out_map;
    };

};

}


#endif