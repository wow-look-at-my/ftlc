// MIT License, see LICENSE. Copyright (c) Rysana, Inc.

// The file-scope types of C units. Units share a type only when the text of its definition is the same and every
// name in that text means the same in both. `struct Dev { struct Priv* p; }` is thus types when the units define
// `struct Priv` differently.

#include "front/parser_impl.h"

namespace Ftl {

namespace {
u64 c_name_key(u32 sym, bool tag) { return u64{sym} << 1 | tag; }
}

bool Parser::c_same_text(usize a, usize b, usize n) const {
    for (usize k = 0; k < n; ++k) {
        const Token &x = toks_[a + k], &y = toks_[b + k];
        if (x.kind != y.kind || x.suffix != y.suffix) return false;
        if (x.kind == Tok::StrLit || x.kind == Tok::PPNumber) {
            if (!same_string(lx_.strings[x.str], lx_.strings[y.str])) return false;
        } else if (x.kind == Tok::Ident || x.kind == Tok::IntLit || x.kind == Tok::FloatLit || x.kind == Tok::CharLit) {
            if (x.ival != y.ival && !same_paste(x, y)) return false;
        }
    }
    return true;
}

// __FILE__ gives another spelling of one path when a unit includes the header as "sub/../h.h".
bool Parser::same_string(const String& a, const String& b) const {
    if (a == b) return true;
    if (a.find("/../") == String::npos && b.find("/../") == String::npos) return false;
    auto plain = [](String s) {
        for (usize k; (k = s.find("/../")) != String::npos && k;) {
            usize from = s.rfind('/', k - 1);
            s.erase(from == String::npos ? 0 : from + 1, k + 4 - (from == String::npos ? 0 : from + 1));
        }
        return s;
    };
    return plain(a) == plain(b);
}

bool Parser::same_but_counter(usize a, usize b) const {
    const Token &x = toks_[a], &y = toks_[b];
    return c_same_text(a, b, 1) || (x.kind == Tok::IntLit && y.kind == Tok::IntLit && x.suffix == SufCounter && y.suffix == SufCounter);
}

// A macro can paste __COUNTER__ into a name: `Event_15` in one unit is `Event_19` in the next.
bool Parser::same_paste(const Token& x, const Token& y) const {
    if (x.kind != Tok::Ident || y.kind != Tok::Ident || !(x.suffix & y.suffix & SufCounter)) return false;
    auto stem = [](StringView s) { return s.substr(0, s.find_last_not_of("0123456789") + 1); };
    StringView a = interner().name(x.sym), b = interner().name(y.sym);
    return stem(a) == stem(b) && stem(a).size() < min(a.size(), b.size());
}

void Parser::c_unit_scan() {
    c_nodes_.clear();
    auto tag_word = [&](usize k) {
        const Token& t = toks_[k];
        return t.kind == Tok::KwStruct || t.kind == Tok::KwEnum || (t.kind == Tok::Ident && t.sym == S_union);
    };
    auto past_markers = [&](usize k) {
        for (;;) {
            if (toks_[k].kind == Tok::Ident && toks_[k].sym == S___ftl_packed) ++k;
            else if (toks_[k].kind == Tok::Ident && toks_[k].sym == sym_ftl_alignas_ && toks_[k + 1].kind == Tok::LParen)
                k = closer(k + 1) + 1;
            else return k;
        }
    };
    auto unit_ends = [&](usize k) {
        return toks_[k].kind == Tok::Eof || (toks_[k].kind == Tok::Ident && toks_[k].sym == sym_tu_end_);
    };
    auto library_tag = [&](u32 sym) {
        need_decl(sym);
        auto t = tags_.find(sym);
        return t != tags_.end() && t->second && t->second->is_struct() && t->second->sd->complete
            && t->second->sd->def_pos < user_start_;
    };
    auto define = [&](u32 sym, bool tag, usize from, usize to, u64 in) {
        u64 key = c_name_key(sym, tag);
        CNode& n = c_nodes_[key];
        if (n.to) return key;
        n.from = from, n.to = to, n.in = in;
        return key;
    };
    // The definitions in the declaration that starts at `from`.
    struct Open {
        usize end;
        u64 key;
    };
    Vec<u64> defined;
    for (usize i = pos_; !unit_ends(i);) {
        usize from = i;
        bool is_typedef = toks_[i].kind == Tok::KwTypedef, assigned = false, body = false, unnamed = false;
        u64 owner = 0;
        int depth = 0;
        Vec<Open> open;
        Vec<u32> names;
        u32 name = 0, inner = 0;
        auto name_ends = [&] {
            if (is_typedef && (name || inner)) names.push_back(inner ? inner : name);
            name = inner = 0;
        };
        for (; !unit_ends(i); ++i) {
            const Token& t = toks_[i];
            while (!open.empty() && i >= open.back().end) open.pop_back();
            if (tag_word(i) && depth == 0) {
                usize k = past_markers(i + 1);
                u32 tag = toks_[k].kind == Tok::Ident ? toks_[k].sym : 0;
                if (tag) k = past_markers(k + 1);
                if (toks_[k].kind == Tok::LBrace) {
                    usize close = closer(k), to = past_markers(close + 1);
                    if (toks_[close].kind != Tok::RBrace) return c_nodes_.clear();
                    u64 in = open.empty() ? 0 : open.back().key;
                    u64 key = in;
                    if (tag) key = define(tag, true, i, to, in), defined.push_back(key);
                    else if (t.kind != Tok::KwEnum && open.empty()) {
                        usize after = is_typedef && i == from + 1 ? typedef_name_after(close) : 0;
                        unnamed |= !after;
                        if (after) key = owner = define(toks_[after].sym, false, from, 0, 0);
                    }
                    if (t.kind == Tok::KwEnum) {
                        int d = 0;
                        for (usize e = k + 1; e < close; ++e) {
                            if (d == 0 && toks_[e].kind == Tok::Ident && (toks_[e - 1].kind == Tok::LBrace || toks_[e - 1].kind == Tok::Comma))
                                defined.push_back(define(toks_[e].sym, false, i, to, key));
                            d += nesting(toks_[e].kind);
                        }
                        i = close;
                    } else {
                        open.push_back({close, key});
                        i = k;
                    }
                } else {
                    i = k - 1;
                }
                continue;
            }
            if (!open.empty()) {
                depth += (t.kind == Tok::LParen || t.kind == Tok::LBrack) - (t.kind == Tok::RParen || t.kind == Tok::RBrack);
                continue;
            }
            if (t.kind == Tok::LParen || t.kind == Tok::LBrack) {
                // The declarator `(*name)`, or `(name)(`.
                if (usize j = i + 1; is_typedef && depth == 0 && t.kind == Tok::LParen && !inner) {
                    while (toks_[j].kind == Tok::Star || toks_[j].kind == Tok::KwConst || toks_[j].kind == Tok::LParen) ++j;
                    if (toks_[j].kind == Tok::Ident
                        && (toks_[j - 1].kind != Tok::LParen
                            || (toks_[j + 1].kind == Tok::RParen && toks_[j + 2].kind == Tok::LParen)))
                        inner = toks_[j].sym;
                }
                ++depth;
                continue;
            }
            if (t.kind == Tok::RParen || t.kind == Tok::RBrack) {
                --depth;
                continue;
            }
            if (depth) continue;
            if (t.kind == Tok::Assign) assigned = true;
            if (t.kind == Tok::LBrace) {
                i = closer(i);
                if (assigned) continue;
                body = true;
                ++i;
                break;
            }
            if (t.kind == Tok::Comma) name_ends();
            if (t.kind == Tok::Semi) {
                name_ends();
                ++i;
                break;
            }
            if (t.kind == Tok::Ident && !interner().name(t.sym).starts_with("__ftl_")) name = t.sym;
        }
        if (body || !is_typedef) continue;
        for (u32 n : names) {
            CNode& node = c_nodes_[c_name_key(n, false)];
            if (node.to) continue;
            node.from = from, node.to = i, node.own = unnamed;
            if (u64 key = c_name_key(n, false); owner && owner != key) node.in = owner;
            defined.push_back(c_name_key(n, false));
        }
    }
    // The names that each definition uses.
    for (u64 key : defined) {
        CNode& n = c_nodes_.find(key)->second;
        if (n.hash) continue;
        u64 h = key * 0x9E3779B97F4A7C15;
        if (n.in) n.uses.push_back(n.in);
        for (usize k = n.from; k < n.to; ++k) {
            const Token& t = toks_[k];
            u64 v = t.kind == Tok::StrLit || t.kind == Tok::PPNumber ? std::hash<StringView>{}(lx_.strings[t.str])
                : t.kind == Tok::Ident || t.kind == Tok::IntLit || t.kind == Tok::FloatLit || t.kind == Tok::CharLit ? u64(t.ival)
                                                                                                                    : 0;
            h = (h ^ (v + u64(t.kind) * 257 + t.suffix)) * 0x100000001B3;
            h ^= h >> 29;
            if (t.kind != Tok::Ident || t.sym == S_union) continue;
            usize kw = k;
            while (kw > n.from + 1 && toks_[kw - 1].kind == Tok::Ident && toks_[kw - 1].sym == S___ftl_packed) --kw;
            bool tag = kw > n.from && tag_word(kw - 1);
            u64 used = c_name_key(t.sym, tag);
            if (used == key || std::ranges::contains(n.uses, used)) continue;
            if (tag) {
                if (!c_nodes_.contains(used) && library_tag(t.sym)) continue;
                n.uses.push_back(used);
            } else if (c_nodes_.contains(used)) {
                Tok a = toks_[k - 1].kind, b = toks_[k + 1].kind;
                bool declares = (b == Tok::Semi || b == Tok::Comma || b == Tok::LBrack || b == Tok::Colon || b == Tok::RParen)
                    && (a == Tok::Ident || a == Tok::Star || a == Tok::RBrace || (a >= Tok::KwInt && a <= Tok::KwNoexcept && a != Tok::KwConst));
                if (!declares) n.uses.push_back(used);
            }
        }
        n.hash = h | 1;
        std::ranges::sort(n.uses);
    }
    c_unit_match(defined);
}

// Finds, for each definition of the unit, an earlier one that it can share: the largest set in which all uses agree.
void Parser::c_unit_match(const Vec<u64>& defined) {
    for (u64 key : defined) {
        CNode& n = c_nodes_.find(key)->second;
        if (!n.choices.empty() || n.own) continue;
        auto v = c_variants_.find(key);
        if (v == c_variants_.end()) continue;
        for (CVariant* c : v->second)
            if (c->to && c->hash == n.hash && c->to - c->from == n.to - n.from && c->uses.size() == n.uses.size()
                && c_same_text(c->from, n.from, n.to - n.from)
                && std::ranges::equal(c->uses, n.uses, {}, &Pair<u64, CVariant*>::first))
                n.choices.push_back(c);
        for (CVariant* c : v->second)
            if (!c->to && !(c->t && c->t->sd->complete)) n.choices.push_back(c);
    }
    auto pick = [](const CNode& n) { return n.at < n.choices.size() ? n.choices[n.at] : nullptr; };
    UnorderedMap<u64, CVariant*> open;
    for (bool changed = true, force = false; changed || force;) {
        changed = false;
        open.clear();
        for (u64 key : defined) {
            CNode& n = c_nodes_.find(key)->second;
            CVariant* c = pick(n);
            if (!c || !c->to) continue;
            bool same = true, can_wait = false;
            for (auto [used, want] : c->uses) {
                auto m = c_nodes_.find(used);
                if (m == c_nodes_.end() || !m->second.to) {
                    auto [o, fresh] = open.try_emplace(used, want);
                    if (o->second == want) continue;
                } else if (pick(m->second) == want) {
                    continue;
                } else {
                    for (usize k = m->second.at + 1; k < m->second.choices.size(); ++k) can_wait |= m->second.choices[k] == want;
                }
                same = false;
                if (!can_wait) break;
            }
            if (same || (can_wait && !force)) continue;
            ++n.at, changed = true;
            if (force) break;
        }
        if (changed) {
            force = false;
            continue;
        }
        if (force) break;
        // Uses that wait for another choice hold up nothing when no choice moves.
        for (u64 key : defined) {
            const CNode& n = c_nodes_.find(key)->second;
            if (CVariant* c = pick(n); c && c->to)
                for (auto [used, want] : c->uses)
                    if (auto m = c_nodes_.find(used); m != c_nodes_.end() && m->second.to && pick(m->second) != want) force = true;
        }
    }
    Vec<u64> made;
    for (u64 key : defined) {
        CNode& n = c_nodes_.find(key)->second;
        if (n.pick) continue;
        n.pick = pick(n);
        if (n.pick && n.pick->to) continue;
        if (!n.pick) n.pick = c_variants_[key].emplace_back(arena().make<CVariant>());
        n.pick->from = n.from, n.pick->to = n.to, n.pick->hash = n.hash;
        made.push_back(key);
    }
    for (auto [used, v] : open) c_nodes_[used].pick = v;
    for (u64 key : made) {
        Vec<u64> uses = c_nodes_.find(key)->second.uses;
        CVariant* v = c_nodes_.find(key)->second.pick;
        for (u64 used : uses) v->uses.push_back({used, c_unit_variant(used)});
    }
}

// Declares the tags that a skipped definition names for the first time in this unit.
void Parser::c_declare_uses(const CVariant* v, SrcLoc loc) {
    for (auto [key, used] : v->uses)
        if (u32 sym = u32(key >> 1); (key & 1) && used->t)
            if (auto [slot, fresh] = tags_.try_emplace(sym, used->t); fresh) tu_tag(sym, used->t, loc);
}

Parser::CVariant* Parser::c_unit_variant(u64 key) {
    CNode& n = c_nodes_[key];
    if (!n.pick) {
        Vec<CVariant*>& all = c_variants_[key];
        if (all.empty()) all.push_back(arena().make<CVariant>());
        n.pick = all.front();
    }
    return n.pick;
}

Parser::CVariant* Parser::c_unit_variant(u32 sym, bool tag) { return c_unit_variant(c_name_key(sym, tag)); }

// True when declarations of one C name use other types for one tag.
bool Parser::c_types_split(const Type* a, const Type* b) const {
    if (a == b || a->kind != b->kind) return false;
    if (a->kind == TypeKind::Struct) return a->sd != b->sd;
    if (a->kind == TypeKind::Func) {
        if (c_types_split(a->base, b->base)) return true;
        for (usize i = 0; i < a->params.size() && i < b->params.size(); ++i)
            if (c_types_split(a->params[i], b->params[i])) return true;
        return false;
    }
    return (a->kind == TypeKind::Ptr || a->kind == TypeKind::Array) && c_types_split(a->base, b->base);
}

// A variable links by its name alone. A unit that declares it with another class sees that class.
void Parser::c_view_type(Var* g, Type* ty) {
    if (!c_types_split(Types::unqual(g->ty), Types::unqual(ty))) return;
    if (g->undefined || !tu_defs_.contains(g)) {
        g->ty = ty;
        if (ty->size > i64(g->data.size())) g->data.resize(ty->size, 0);
        return;
    }
    c_viewed_.push_back({g, g->ty});
    g->ty = ty;
}

void Parser::set_mark(const ReadingMark& m) {
    if (m.what == ReadingMark::Explicit) {
        if (exchange(m.f->is_explicit, m.value != 0) == (m.value != 0)) return;
    } else {
        u8& access = m.f ? m.f->access : m.t->access;
        if (exchange(access, m.value) == m.value) return;
        std::ranges::fill(access_memo_, AccessMemo{});
    }
    ++explicit_epoch_;
    pick_memo_.clear(), probe_memo_.clear(), concept_cache_.clear(), trial_memo_.clear(), literal_mismatch_memo_.clear();
}

// True when two class bodies are the same text apart from `explicit` and the access labels.
bool Parser::same_class_text(usize a, usize b, Vec<ReadingDiff>& diffs) const {
    auto extra = [&](usize k) {
        return toks_[k].kind == Tok::Ident && toks_[k].sym == S_explicit && toks_[k + 1].kind != Tok::LParen;
    };
    auto label = [&](usize k) {
        const Token& t = toks_[k];
        if (t.kind != Tok::Ident || toks_[k + 1].kind != Tok::Colon) return -1;
        return t.sym == S_public ? 0 : t.sym == S_protected ? 1 : t.sym == S_private ? 2 : -1;
    };
    usize i = a, j = b;
    for (usize depth = 0;; ++i, ++j) {
        if (toks_[i].kind == Tok::Eof || toks_[j].kind == Tok::Eof) return false;
        if (extra(i) != extra(j)) {
            bool first = extra(i);
            first ? ++i : ++j;
            diffs.push_back({i, ReadingMark::Explicit, first, !first});
        }
        if (int x = depth == 1 ? label(i) : -1, y = x >= 0 ? label(j) : -1; y >= 0 && x != y)
            diffs.push_back({i, ReadingMark::Access, u8(x), u8(y)});
        else if (!same_but_counter(i, j))
            return false;
        if (toks_[i].kind == Tok::LBrace) ++depth;
        if (toks_[i].kind == Tok::RBrace && --depth == 0) return true;
    }
}

// Two readings of a C++ class that differ only in `explicit` or in access labels give one class. Each unit has its own reading.
bool Parser::explicit_reading(Type* c, usize at) {
    StructDef* sd = c->sd;
    if (!view_filter_ || sd->tmpl || !sd->def_pos || sd->def_pos < user_start_) return false;
    Vec<ReadingDiff> diffs;
    if (!same_class_text(sd->def_pos, at, diffs)) return false;
    if (diffs.empty() && !explicit_readings_.contains(sd)) return false;
    usize end = sd->def_pos;
    while (toks_[end].kind != Tok::LBrace) ++end;
    end = closer(end);
    ExplicitReading own{u32(sd->def_unit), read_of_line(toks_[sd->def_pos].line), {}}, here{u32(tu_count_), read_of_line(toks_[at].line), {}};
    auto add = [&](const ReadingDiff& d, Func* f, TemplateDef* t) {
        own.marks.push_back({f, t, d.what, d.first}), here.marks.push_back({f, t, d.what, d.second});
    };
    for (const ReadingDiff& d : diffs) {
        if (d.what == ReadingMark::Explicit) {
            Func* fn = nullptr;
            for (usize e = d.at, depth = 0; !fn && e < end; ++e) {
                for (Func* m : sd->methods)
                    if (m->loc.line == toks_[e].line && m->loc.col == toks_[e].col && (m->is_ctor || conversion_fn(m))) fn = m;
                Tok t = toks_[e].kind;
                if (depth == 0 && (t == Tok::Semi || t == Tok::LBrace || t == Tok::Colon)) break;
                depth += (t == Tok::LParen) - (t == Tok::RParen);
            }
            if (!fn) return false;
            add(d, fn, nullptr);
            continue;
        }
        // The label holds up to the next one. The unit with the wider access has a true view of the names in it.
        for (usize e = d.at + 2, depth = 0; e < end; ++e) {
            const Token& t = toks_[e];
            if (depth == 0 && t.kind == Tok::Ident && toks_[e + 1].kind == Tok::Colon
                && (t.sym == S_public || t.sym == S_protected || t.sym == S_private))
                break;
            depth += t.kind == Tok::LBrace, depth -= t.kind == Tok::RBrace;
            for (TemplateDef* m : sd->member_templates)
                if (m->pos == e) add(d, nullptr, m);
            for (Func* m : sd->methods)
                if (!m->implicit && m->loc.line == t.line && m->loc.col == t.col) add(d, m, nullptr);
            for (auto& [n, a] : sd->nonpub)
                if (t.kind == Tok::Ident && n == t.sym && a == d.first) a = min(a, d.second);
        }
    }
    for (const ReadingMark& m : here.marks) set_mark(m);
    auto& all = explicit_readings_[sd];
    if (all.empty()) {
        all.push_back(std::move(own));
        own.marks.clear();
        sd->method_index = nullptr, sd->acc_paths = 0;
        for (Func* f : prog_.funcs) {
            if (f->first_class && f->first_class->sd == sd) f->first_class = nullptr;
            if ((f->operand_fit[0] & ~FitTags) == reinterpret_cast<uptr>(sd) || (f->operand_fit[1] & ~FitTags) == reinterpret_cast<uptr>(sd))
                f->operand_fit[0] = f->operand_fit[1] = 0;
        }
    }
    // The first reading lists every member that varies.
    for (const ReadingMark& m : own.marks)
        if (!marked(all[0], m)) all[0].marks.push_back(m);
    // The text is that of the first reading at every other place.
    for (const ReadingMark& m : all[0].marks)
        if (!marked(here, m)) set_mark(m);
    all.push_back(std::move(here));
    forget_all_lookups();
    return true;
}

bool Parser::marked(const ExplicitReading& r, const ReadingMark& m) {
    return any_of(r.marks, [&](const ReadingMark& x) { return x.what == m.what && x.f == m.f && x.t == m.t; });
}

void Parser::explicit_unit_begin() {
    if (explicit_readings_.empty() || !parse_setup.exact_reads || tu_count_ >= parse_setup.exact_reads->size()) return;
    for (auto& [sd, all] : explicit_readings_)
        for (const ExplicitReading& r : all)
            if (r.read && reads_have((*parse_setup.exact_reads)[tu_count_], r.read)) {
                for (const ReadingMark& m : all[0].marks)
                    if (!marked(r, m)) set_mark(m);
                for (const ReadingMark& m : r.marks) set_mark(m);
                break;
            }
}

// True when this unit defines the class with another text further on, so a name of it means a new class.
bool Parser::unit_redefines(u32 key, const Type* t) {
    const StructDef* sd = t->sd;
    if (!unit_classes_ready_) {
        unit_classes_ready_ = true, unit_classes_.clear();
        Vec<Pair<usize, String>> spaces;
        for (usize k = tu_start_; toks_[k].kind != Tok::Eof && !(toks_[k].kind == Tok::Ident && toks_[k].sym == sym_tu_end_); ++k) {
            const Token& t = toks_[k];
            while (!spaces.empty() && k >= spaces.back().first) spaces.pop_back();
            String in = spaces.empty() ? String() : spaces.back().second;
            if (t.kind == Tok::KwNamespace) {
                usize n = k + 1;
                for (; toks_[n].kind == Tok::Ident || toks_[n].kind == Tok::ColonColon; ++n)
                    if (toks_[n].kind == Tok::Ident) in += String(interner().name(toks_[n].sym)) + "::";
                if (toks_[n].kind == Tok::LBrace && n > k + 1) spaces.push_back({closer(n), std::move(in)}), k = n;
            } else if (t.kind == Tok::KwExtern && toks_[k + 1].kind == Tok::StrLit && toks_[k + 2].kind == Tok::LBrace) {
                spaces.push_back({closer(k + 2), std::move(in)}), k += 2;
            } else if (t.kind == Tok::KwStruct || t.kind == Tok::KwClass || (t.kind == Tok::Ident && t.sym == S_union)) {
                usize n = k + 1;
                if (toks_[n].kind != Tok::Ident) continue;
                u32 name = toks_[n++].sym;
                if (toks_[n].kind == Tok::Ident && toks_[n].sym == S_final) ++n;
                if (toks_[n].kind != Tok::LBrace && (toks_[n].kind != Tok::Colon || toks_[n + 1].kind == Tok::Colon)) continue;
                unit_classes_[interner().intern(in + String(interner().name(name)))] = n;
            } else if (t.kind == Tok::LBrace) {
                k = closer(k);
            }
        }
    }
    auto it = unit_classes_.find(key);
    // A unit that sees the class already keeps it.
    Override ahead(names_ahead_, unseen_exact(t));
    if (it == unit_classes_.end() || it->second < pos_ || tu_first_difference(sd->def_pos, it->second) == SIZE_MAX) return false;
    Vec<ReadingDiff> diffs;
    return !same_class_text(sd->def_pos, it->second, diffs) || diffs.empty();
}

void Parser::c_unit_begin() {
    unit_classes_ready_ = false;
    explicit_unit_begin();
    for (usize k = c_viewed_.size(); k-- > 0;)
        if (auto [g, own] = c_viewed_[k]; tu_defs_.contains(g)) g->ty = own;
    c_viewed_.clear();
    c_nodes_.clear();
    if (unit_c_std && (unit_langs_ ? pos_ >= user_start_ && !lang_at(pos_) : !cxx())) c_unit_scan();
}

}
