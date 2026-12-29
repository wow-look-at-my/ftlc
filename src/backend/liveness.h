// MIT License, see LICENSE
// Copyright (c) 2026 Rysana, Inc.

#pragma once
#include "ir/ir.h"

namespace Ftl::Backend {

using namespace IR;

inline bool defines_value(const Inst* i) { return i->ty != Ty::None && i->op != Op::Store && !is_terminator(i->op); }

// The values that live at one end of each block, by their number. A bit matrix is the fast form. A function with very
// many blocks and values would need gigabytes for it: there the blocks form groups of 64, and each group has a sorted list
// of its values with one bit for each block.
class LiveRows {
   public:
    struct Entry {
        u32 group, value;
        u64 blocks;
    };
    LiveRows() = default;
    LiveRows(Vec<u64> bits, usize words) : bits_(std::move(bits)), words_(words) {}
    // The entries come in the order of the values.
    LiveRows(const Vec<Entry>& entries, usize blocks) : start_(blocks / 64 + 2, 0), list_(entries.size()) {
        for (const Entry& e : entries) ++start_[e.group + 1];
        for (usize g = 1; g < start_.size(); ++g) start_[g] += start_[g - 1];
        Vec<usize> at = start_;
        for (const Entry& e : entries) list_[at[e.group]++] = e;
    }
    [[nodiscard]] bool has(usize block, usize v) const {
        if (words_) return bits_[block * words_ + v / 64] >> (v & 63) & 1;
        if (start_.empty()) return false;
        const Entry *b = list_.data() + start_[block / 64], *e = list_.data() + start_[block / 64 + 1];
        b = std::lower_bound(b, e, u32(v), [](const Entry& x, u32 value) { return x.value < value; });
        return b != e && b->value == v && (b->blocks >> (block & 63) & 1);
    }
    template <class F>
    [[gnu::always_inline]] void each(usize block, F&& fn) const {
        for (usize w = 0; w < words_; ++w)
            for (u64 m = bits_[block * words_ + w]; m; m &= m - 1) fn(w * 64 + usize(__builtin_ctzll(m)));
        if (!start_.empty())
            for (usize k = start_[block / 64]; k < start_[block / 64 + 1]; ++k)
                if (list_[k].blocks >> (block & 63) & 1) fn(usize{list_[k].value});
    }

   private:
    Vec<u64> bits_;
    usize words_ = 0;
    Vec<usize> start_;
    Vec<Entry> list_;
};

struct LivenessSets {
    Vec<i32>& idx;
    Vec<i32>& val;
    LiveRows& live_in;
    [[nodiscard]] bool live_in_at(i32 v, const Block* b) const {
        i32 g = idx[v];
        return g >= 0 && live_in.has(usize(b->id), usize(g));
    }
};

template <class Skip, class ForEachUse>
[[gnu::always_inline]] inline void cross_block_uses(const Function& f, Skip&& skip, ForEachUse&& for_each_use,
                                                    Vec<Pair<u32, i32>>& uses, Vec<Pair<u32, i32>>& phi_uses) {
    Vec<u32> def_stamp(usize(f.next_id), 0);
    for (Block* b : f.blocks) {
        u32 stamp = u32(b->id) + 1;
        for (Inst* i : b->insts) {
            if (i->op == Op::Phi) {
                def_stamp[i->id] = stamp;
                for (usize k = 0; k < i->ops.size(); ++k)
                    if (!skip(i->ops[k]->id)) phi_uses.push_back({u32(b->preds[k]->id), i->ops[k]->id});
                continue;
            }
            if (skip(i->id)) continue;
            for_each_use(i, [&](Inst* o) {
                if (def_stamp[o->id] != stamp) uses.push_back({u32(b->id), o->id});
            });
            if (defines_value(i)) def_stamp[i->id] = stamp;
        }
    }
}

// Walks from the uses of one value to its definition, then does the next value. An event is a value with twice a block,
// plus one for a use at the end of the block.
inline void live_by_value(const Function& f, Vec<Pair<u32, u32>>& events, const Vec<u32>& def_block, LiveRows& live_in,
                          LiveRows& live_out) {
    const usize nb = f.blocks.size();
    sort(events);
    struct Side {
        Vec<u64> blocks;
        Vec<u32> groups;
        Vec<LiveRows::Entry> entries;
        bool add(u32 b) {
            u64& m = blocks[b / 64];
            if (m >> (b & 63) & 1) return false;
            if (!m) groups.push_back(b / 64);
            m |= u64{1} << (b & 63);
            return true;
        }
        void flush(u32 v) {
            for (u32 g : groups) entries.push_back({g, v, std::exchange(blocks[g], 0)});
            groups.clear();
        }
    } in{Vec<u64>(nb / 64 + 1, 0), {}, {}}, out{Vec<u64>(nb / 64 + 1, 0), {}, {}};
    Vec<u32> work;
    for (usize k = 0; k < events.size();) {
        const u32 v = events[k].first;
        auto enter = [&](u32 b) {
            if (in.add(b)) work.push_back(b);
        };
        auto leave = [&](u32 b) {
            if (out.add(b) && def_block[v] != b) enter(b);
        };
        for (; k < events.size() && events[k].first == v; ++k)
            if (events[k].second & 1) leave(events[k].second >> 1);
            else enter(events[k].second >> 1);
        while (!work.empty())
            for (const Block* p : f.blocks[take_back(work)]->preds) leave(u32(p->id));
        in.flush(v), out.flush(v);
    }
    live_in = LiveRows(in.entries, nb), live_out = LiveRows(out.entries, nb);
}

template <class Defines>
[[gnu::always_inline]] inline LiveRows solve_liveness(const Function& f, const Vec<Pair<u32, i32>>& uses,
                                                     const Vec<Pair<u32, i32>>& phi_uses, const Vec<Inst*>* used,
                                                     Defines&& defines, LivenessSets s) {
    usize n = usize(f.next_id), nb = f.blocks.size();
    s.idx.assign(n, -1);
    s.val.clear();
    auto mark = [&](i32 v) {
        if (s.idx[v] < 0) s.idx[v] = 0, s.val.push_back(v);
    };
    for (auto& [blk, v] : uses) mark(v);
    for (auto& [blk, v] : phi_uses) mark(v);
    sort(s.val);
    for (usize k = 0; k < s.val.size(); ++k) s.idx[s.val[k]] = i32(k);
    const usize words = (s.val.size() + 63) / 64;
    if (!words) {
        s.live_in = {};
        return {};
    }
    auto each_def = [&](auto&& fn) {
        if (used) {
            for (const Inst* i : *used)
                if (defines(i)) fn(usize(i->block->id), i->id);
        } else {
            for (Block* b : f.blocks)
                for (Inst* i : b->insts)
                    if (s.idx[i->id] >= 0 && defines(i)) fn(usize(b->id), i->id);
        }
    };
    auto by_value = [&](LiveRows& in, LiveRows& out) {
        Vec<Pair<u32, u32>> events;
        for (auto& [blk, v] : uses) events.push_back({u32(s.idx[v]), 2 * blk});
        for (auto& [blk, v] : phi_uses) events.push_back({u32(s.idx[v]), 2 * blk + 1});
        Vec<u32> def_block(s.val.size(), ~u32{0});
        each_def([&](usize blk, i32 id) { def_block[usize(s.idx[id])] = u32(blk); });
        live_by_value(f, events, def_block, in, out);
    };
    constexpr usize many = usize{1} << 22;
    if (nb * words > many) {
        LiveRows out;
        by_value(s.live_in, out);
        return out;
    }
    Vec<u64> live_in(nb * words, 0), live_out(nb * words, 0), use(nb * words, 0), def(nb * words, 0);
    auto bit = [&](Vec<u64>& v, usize blk, i32 id) {
        i32 g = s.idx[id];
        v[blk * words + usize(g) / 64] |= 1ull << (g & 63);
    };
    for (auto& [blk, v] : uses) bit(use, blk, v);
    for (auto& [blk, v] : phi_uses) bit(live_out, blk, v);
    each_def([&](usize blk, i32 id) { bit(def, blk, id); });
    Vec<u32> work(nb);
    for (usize bi = 0; bi < nb; ++bi) work[bi] = u32(bi);
    Vec<u8> queued(nb, 1);
    while (!work.empty()) {
        usize bi = take_back(work);
        queued[bi] = 0;
        Block* b = f.blocks[bi];
        u64* out = live_out.data() + bi * words;
        for (Block* x : b->succs) {
            const u64* in = live_in.data() + x->id * words;
            for (usize w = 0; w < words; ++w) out[w] |= in[w];
        }
        u64* in = live_in.data() + bi * words;
        bool grew = false;
        for (usize w = 0; w < words; ++w) {
            u64 nv = use[bi * words + w] | (out[w] & ~def[bi * words + w]);
            if (nv != in[w]) {
                in[w] = nv;
                grew = true;
            }
        }
        if (grew)
            for (Block* p : b->preds)
                if (!queued[p->id]) {
                    queued[p->id] = 1;
                    work.push_back(u32(p->id));
                }
    }
    LiveRows in(std::move(live_in), words), out(std::move(live_out), words);
    if (verify_memo_on) [[unlikely]] {
        LiveRows a, b;
        by_value(a, b);
        for (usize blk = 0; blk < nb; ++blk)
            for (usize g = 0; g < s.val.size(); ++g)
                if (a.has(blk, g) != in.has(blk, g) || b.has(blk, g) != out.has(blk, g))
                    fatal("internal: liveness: {}: the two forms differ", f.name);
    }
    s.live_in = std::move(in);
    return out;
}

}
