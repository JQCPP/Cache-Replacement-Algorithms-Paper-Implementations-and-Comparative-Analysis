#ifndef ARC_CACHE_H
#define ARC_CACHE_H

#include <list>
#include <unordered_map>
#include <optional>
#include <algorithm>
#include <cstddef>


namespace arc{
    template<typename Key, typename Value>
    class ARCCache {
        public:
        explicit ARCCache(size_t capacity) : c(capacity), p(0) {}

        std::optional<Value> get(const Key &k){ 

            auto it_t1 = t1_map.find(k);
            if(it_t1 != t1_map.end()){
                // Move to MRU in T2
                auto node_it = it_t1->second;
                Value val = node_it->second;
                t1.erase(node_it);
                t1_map.erase(it_t1);

                t2.push_front({k, val});
                t2_map[k] = t2.begin();
                return val;
            }

            auto it_t2 = t2_map.find(k);
            if(it_t2 != t2_map.end()){
                // Move to MRU in T2
                auto node_it = it_t2->second;
                Value val = node_it->second;
                t2.erase(node_it);
                t2_map.erase(it_t2);

                t2.push_front({k, val});
                t2_map[k] = t2.begin();
                return val;
            }

            return std::nullopt;
        }

        void put(const Key &k, const Value &v){ 
            if(t1_map.find(k)!=t1_map.end()||t2_map.find(k)!=t2_map.end()){
                return;
            }

            //case1 : in B1 
            auto it_b1 = b1_map.find(k);
            if(it_b1 != b1_map.end()){
                b1.erase(it_b1->second);
                b1_map.erase(it_b1);

                size_t delta = 1;
                if(b1.size()>0&&b2.size()>0){
                    if(b2.size()>=b1.size()){
                        delta = 1;
                    }else{
                        delta = std:max(1u,static_cast<unsigned>(b2.size() / b1.size());

                    }
                }
                p = std::min(p + delta, c);
                replace(false);
            }

            //case2 : in B2
            auto it_b2 = b2_map.find(k);
            if(it_b2 != b2_map.end()){
                b2.erase(it_b2->second);
                b2_map.erase(it_b2);

                size_t delta = 1;
                if(b1.size()>0&&b2.size()>0){
                    if(b2.size()>=b1.size()){
                        delta = 1;
                    }else{
                        delta = std::max(1u,static_cast<unsigned>(b1.size()/b2.size()));
                    }
                }
                p = (p >= delta) ? p - delta : 0;
                replace(true);
                t2.push_front({key, value});
                t2_map[key] = t2.begin();
                return;
            }

            //case3 : not in B1 or B2
            if(t1.size() + t2.size() == c){
                replace(true);
            }
            t1.push_front({key, value});
            t1_map[key] = t1.begin();
        }

        size_t size(){
            return t1.size() + t2.size();
        }
        size_t capacity(){
            return c;
        }


        private:
        using Node = std::pair<Key, Value>;
        using List - std::list<Node>;
        using KeyList = std::list<Key>; 
        size_t c ; // cache capacity
        size_t p ; // target size for T1

        List t1 , t2 ; //actual cache lists(MRU at front)
        KeyList b1 ,b2 ; //ghost lists(only keys)

        std::unordered_map<Key, typename List::iterator> t1_map , t2_map ; //maps for O(1) access to cache items
        std::unordered_map<Key, typename KeyList::iterator> b1_map , b2_map ; //maps for O(1) access to ghost items

        void replace(bool fromB2){
            if(!t1.empty()&&(t1.size()>p||(t1.size()==p&&fromB2))){
                auto victim = t1.back();
                Key k = victim.first;
                t1.pop_back();
                t1_map.erase(k);

                //Move key to B1 MRU
                b1.push_front(k);
                b1_map[k] = b1.begin();
                if(b1.size()>c){
                    auto last = b1.back();
                    b1.pop_back();
                    b1_map.erase(last);
                }
            }else if(!t2.empty()){
                 auto victim = t2.back();
                Key k = victim.first;
                t2.pop_back();
                t2_map.erase(k);

                b2.push_front(k);
                b2_map[k] = b2.begin();
                if (b2.size() > c) {
                    Key old = b2.back();
                    b2.pop_back();
                    b2_map.erase(old);
                }
            }
        }
    };
}




#endif