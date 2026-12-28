
#include "ir/builder.h"
#include "ir/lower.h"
#include "ir/passes.h"
#include "ir/units.h"
#include "support/hash.h"

// The file of one batch of units: an index of the symbols and the facts, then the function bodies, the data and the
// strings. The parent reads every index first. Then it follows the references from the roots, and it reads a body only
// when something reaches it. Last, it makes the tables of the whole program from the facts of the units.
namespace Ftl::IR {

Function* lowered_function(const Func* f);

namespace {

constexpr u32 fn_id_mark = 0x4f7c5a31, callable_id_mark = 0x8f7c5a31;
constexpr char file_magic[] = "FTLCUNIT1";

void pack_bytes(StringView in, String& out) {
    auto num = [&](u64 v) {
        for (; v >= 128; v >>= 7) out += char(v | 128);
        out += char(v);
    };
    constexpr usize bits = 16, room = usize{1} << 20;
    Vec<u32> at(usize{1} << bits, 0);
    usize i = 0, lit = 0, n = in.size();
    auto word = [&](usize k) {
        u32 w;
        std::memcpy(&w, in.data() + k, 4);
        return w;
    };
    while (i + 8 < n) {
        u32 w = word(i), h = (w * 2654435761u) >> (32 - bits);
        usize m = at[h];
        at[h] = u32(i + 1);
        if (!m-- || i - m > room || word(m) != w) {
            i += 1 + ((i - lit) >> 6);
            continue;
        }
        usize len = 4;
        while (i + len < n && in[m + len] == in[i + len]) ++len;
        num(i - lit), out.append(in.substr(lit, i - lit));
        num(len), num(i - m);
        for (usize k = i + 1; k < i + len && k + 4 < n; k += 3) at[(word(k) * 2654435761u) >> (32 - bits)] = u32(k + 1);
        i += len, lit = i;
    }
    num(n - lit), out.append(in.substr(lit));
    num(0);
}

struct Out {
    String b;
    void u8v(u32 v) { b += char(v); }
    void num(u64 v) {
        for (; v >= 128; v >>= 7) b += char(v | 128);
        b += char(v);
    }
    void sig(i64 v) { num(u64(v) << 1 ^ u64(v >> 63)); }
    void str(StringView s) { num(s.size()), b.append(s); }
    void raw(const void* p, usize n) { b.append(static_cast<const char*>(p), n); }
    void hash(const Hash128& h) { raw(&h, sizeof h); }
};

struct In {
    const char* p = nullptr;
    const char* end = nullptr;
    In() = default;
    explicit In(StringView s, usize at = 0) : p(s.data() + at), end(s.data() + s.size()) {}
    u32 u8v() {
        if (p >= end) fatal("internal: the IR file of a unit is too short");
        return u8(*p++);
    }
    u64 num() {
        u64 v = 0;
        for (u32 s = 0;; s += 7) {
            u32 c = u8v();
            v |= u64(c & 127) << s;
            if (c < 128) return v;
        }
    }
    i64 sig() {
        u64 v = num();
        return i64(v >> 1) ^ -i64(v & 1);
    }
    StringView view(usize n) {
        if (usize(end - p) < n) fatal("internal: the IR file of a unit is too short");
        StringView s(p, n);
        p += n;
        return s;
    }
    StringView str() { return view(num()); }
    void raw(void* to, usize n) { std::memcpy(to, view(n).data(), n); }
    Hash128 hash() {
        Hash128 h;
        raw(&h, sizeof h);
        return h;
    }
};

String unpack_bytes(StringView packed, usize size) {
    String out;
    out.reserve(size + 8);
    In in(packed);
    while (true) {
        out.append(in.view(in.num()));
        usize len = in.num();
        if (!len) break;
        usize back = in.num(), from = out.size() - back;
        if (back > out.size()) fatal("internal: the IR file of a unit is not valid");
        if (back >= len) out.append(StringView(out).substr(from, len));
        else
            for (usize k = 0; k < len; ++k) out += out[from + k];
    }
    if (out.size() != size) fatal("internal: the IR file of a unit has a wrong size");
    return out;
}

#define FTL_UNIT_FLAGS(X)                                                                                            \
    X(is_runtime) X(c_runtime) X(fnptr_thunk) X(fnptr_unchecked) X(may_rem) X(may_div) X(grows) X(vec_alloc)          \
    X(calls_vec_alloc) X(user_body) X(stack_vectors) X(declared_inline) X(in_class) X(tmpl_inst) X(always_inline)     \
    X(raises_isa) X(byte_loop) X(o0_vector) X(calls_setjmp) X(never_entered) X(weak_inline) X(exc_entry_clear)        \
    X(keeps_exc_flag) X(exc_always) X(loops) X(constant_p) X(naked_asm) X(cross_valid) X(float_selects) X(reg_ret)    \
    X(no_popcnt) X(has_call_hi) X(ret_bool) X(profiled) X(avx512_target) X(writes_other)

// The machine code of an asm statement is a string of the module.
bool is_code_text(const Inst& i) {
    return i.op == Op::Syscall && (asm_kind(&i) == AsmOp::Blob || asm_kind(&i) == AsmOp::NakedBlob);
}

enum SymFlag : u8 { SymBind = 3, SymDefined = 4, SymWeakRef = 8, SymId = 16, SymTls = 32 };
enum GlobalFlag : u8 { GlZero = 1, GlTls = 2, GlLazy = 4, GlReadonly = 8 };
enum OpenFlag : u8 { OpSret = 1, OpAnyShape = 2, OpAnyCount = 4, OpData = 8, OpWide = 16 };
enum ArmKind : u8 { ArmFn, ArmVar, ArmCallable };
enum ArmFlag : u8 { ArmTarget = 4, ArmGlobal = 8, ArmSignature = 16, ArmData = 32, ArmMethod = 64 };

class Writer {
   public:
    Writer(Program& prog, Module& mod) : prog_(prog), unit_(*prog.unit), mod_(mod) {}

    String run(UnitWriteStats& stats) {
        for (const Func* f : prog_.funcs)
            if (Function* irf = lowered_function(f)) {
                while (f->link) f = f->link;
                src_.try_emplace(irf, f);
            }
        for (Function* f : mod_.funcs) sym(f);
        usize bodies = mod_.funcs.size();
        Vec<usize> at;
        for (usize k = 0; k < bodies; ++k) at.push_back(body_.b.size()), body(*mod_.funcs[k]);
        facts();
        Out index;
        index.num(fns_.size());
        for (usize k = 0; k < fns_.size(); ++k) {
            const Function* f = fns_[k];
            auto it = src_.find(f);
            const Func* s = it != src_.end() ? it->second : nullptr;
            auto n = s ? unit_.fn_names.find(s) : unit_.fn_names.end();
            bool defined = k < bodies, named = n != unit_.fn_names.end();
            u32 bind = named ? u32(n->second.bind) : 0;
            if (named && defined && !bind) bind = u32(UnitBind::Weak);
            index.u8v(bind | (defined ? SymDefined : 0) | (s && (s->attrs & FnAttr::Weak) ? SymWeakRef : 0));
            if (std::getenv("FTLC_UNIT_KEYS")) std::fprintf(stderr, "K %u %d %s | %s\n", bind, defined, f->name.c_str(), named ? n->second.key.c_str() : "-");
            if (bind) index.hash(hash128(n->second.key));
            if (defined) index.num(at[k]), index.u8v(rank_of(f));
            else {
                index.str(s ? Types::signature(s) : f->name), index.u8v(u8(f->ret_ty));
                bool c = named && !n->second.c_key.empty();
                index.u8v(c);
                if (c) index.hash(hash128(n->second.c_key));
            }
        }
        globals(index);
        index.b += facts_.b;
        strings();
        String file(file_magic, sizeof file_magic);
        for (const String* s : {&index.b, &body_.b, &data_.b, &strings_.b}) {
            String packed;
            pack_bytes(*s, packed);
            Out head;
            head.num(s->size()), head.num(packed.size());
            file += head.b, file += packed;
            stats.raw += s->size();
        }
        stats.packed += file.size();
        return file;
    }

   private:
    u32 sym(Function* f) {
        auto [it, fresh] = at_.try_emplace(f, u32(fns_.size()));
        if (fresh) fns_.push_back(f);
        return it->second;
    }
    u32 sym(const Func* f) {
        Function* irf = lowered_function(f);
        if (!irf) fatal("internal: a unit names a function that it did not lower: {}", interner().name(f->name));
        return sym(irf);
    }
    u8 rank_of(const Function* f) {
        if (ranks_.empty() && !unit_.opens.empty())
            for (const UnitFacts::Open& o : unit_.opens)
                if (Function* irf = lowered_function(o.fn)) ranks_[irf] = o.rank;
        auto it = ranks_.find(f);
        return it != ranks_.end() ? it->second : 0;
    }

    void body(Function& f) {
        Out& o = body_;
        o.str(f.name);
        u64 flags = 0, bit = 0;
#define X(n) flags |= u64(f.n) << bit++;
        FTL_UNIT_FLAGS(X)
#undef X
        o.num(flags);
        o.u8v(u8(f.ret_ty)), o.num(f.align), o.num(f.attrs), o.num(f.dispatch_targets), o.sig(f.dispatch_arg);
        o.num(f.sret_size), o.num(f.late_size), o.num(f.ret_align), o.num(f.target_isa), o.num(f.low_isa);
        o.num(f.decl_line), o.num(f.asm_impossible_at);
        o.num(f.params.size());
        for (Ty t : f.params) o.u8v(u8(t));
        auto piece = [&](const Function::RetPiece& p) { o.u8v(p.offset), o.u8v(u8(p.mem) << 1 | p.sign); };
        o.num(f.ret_pieces.size());
        for (const auto& p : f.ret_pieces) piece(p);
        o.num(f.arg_pieces.size());
        for (const auto& a : f.arg_pieces) o.u8v(a.param), o.u8v(a.align), piece(a.p);
        o.str(StringView(reinterpret_cast<const char*>(f.restrict_params.data()), f.restrict_params.size()));
        o.num(f.deref_params.size());
        for (u32 d : f.deref_params) o.num(d);
        o.num(f.local_consts.size());
        for (const Vec<u8>& c : f.local_consts) o.str(StringView(reinterpret_cast<const char*>(c.data()), c.size()));
        o.num(f.switches.size());
        for (const SwitchTable& s : f.switches) o.num(s.begin), o.num(s.end), o.u8v(s.in_range), o.num(s.weights + 1u);
        o.num(f.switch_cases.size());
        for (const SwitchCase& c : f.switch_cases) o.num(c.lo), o.num(c.hi - c.lo), o.num(c.succ);
        o.num(f.switch_weights.size());
        o.raw(f.switch_weights.data(), f.switch_weights.size() * 4);
        const Vec<AsmFix>* fixes = nullptr;
        if (mod_.asm_fixes)
            if (auto it = mod_.asm_fixes->find(&f); it != mod_.asm_fixes->end()) fixes = &it->second;
        o.num(fixes ? fixes->size() : 0);
        if (fixes)
            for (const AsmFix& a : *fixes)
                o.num(a.fn ? sym(a.fn) + 1 : 0), o.sig(a.addend), o.num(a.at), o.num(u64(a.global + 1)), o.u8v(u8(a.kind));
        place_.assign(usize(max(f.next_id, 1)), 0);
        u32 n = 0;
        for (const Block* b : f.blocks)
            for (const Inst* i : b->insts) place_[usize(i->id)] = ++n;
        o.num(f.blocks.size()), o.num(n);
        for (const Block* b : f.blocks) {
            o.u8v(b->cold | b->dispatch << 1 | b->hint_cold << 2 | b->vector_loop << 3 | b->in_handler << 4);
            o.num(b->insts.size()), o.num(b->succs.size()), o.num(b->preds.size());
            for (const Block* s : b->succs) o.num(u32(s->id));
            for (const Block* s : b->preds) o.num(u32(s->id));
        }
        u32 k = 0;
        for (const Block* b : f.blocks)
            for (const Inst* i : b->insts) inst(*i, ++k, f);
    }

    void inst(const Inst& i, u32 k, const Function& f) {
        Out& o = body_;
        bool more = i.dead || i.unpredictable || i.extent || i.crossing || i.int_addr || i.call_copy || i.late || i.fresh
            || i.lifetime || i.boolean || i.align_log || i.mem_signed || i.nsw || i.inbounds;
        bool imm = i.imm != 0;
        o.u8v(u8(i.op) | (more ? 128 : 0));
        o.u8v(u8(i.ty) | (i.tbaa ? 16 : 0) | (i.mem != Ty::None ? 32 : 0) | (imm ? 64 : 0));
        if (i.mem != Ty::None) o.u8v(u8(i.mem));
        if (i.tbaa) o.u8v(i.tbaa);
        if (more) {
            o.u8v(i.dead | i.unpredictable << 1 | i.extent << 2 | i.crossing << 3 | i.int_addr << 4 | i.call_copy << 5
                  | i.late << 6 | i.fresh << 7);
            o.u8v(i.lifetime | i.boolean << 1 | i.mem_signed << 2 | i.nsw << 3 | i.inbounds << 4);
            o.u8v(i.align_log);
        }
        if (imm) {
            if (i.op == Op::Call || i.op == Op::CallHi) o.num(sym(i.callee));
            else if (i.op == Op::FConst) o.raw(&i.fimm, 8);
            else o.sig(i.imm);
            if (is_code_text(i)) mod_.string_used[usize(asm_arg(&i) & ~asm_blob_dual)] = true;
        }
        o.num(i.ops.size());
        for (const Inst* x : i.ops) {
            u32 at = usize(x->id) < place_.size() ? place_[usize(x->id)] : 0;
            if (!at) fatal("internal: '{}' uses a value that is in no block", f.name);
            o.sig(i64(k) - i64(at));
        }
    }

    void globals(Out& index) {
        index.num(mod_.globals.size());
        Vec<const Var*> vars(mod_.globals.size(), nullptr);
        for (const Var* v : prog_.globals)
            if (v->id >= 0) vars[usize(v->id)] = v;
        for (usize k = 0; k < mod_.globals.size(); ++k) {
            const Global& g = mod_.globals[k];
            const Var* v = vars[k];
            auto n = v ? unit_.var_names.find(v) : unit_.var_names.end();
            bool undefined = v && (v->undefined || v->weak_undef);
            u32 bind = n != unit_.var_names.end() ? u32(n->second.bind) : 0;
            index.u8v(bind | (undefined ? 0 : SymDefined) | (v && v->weak_undef ? SymWeakRef : 0) | (v && v->unit_id ? SymId : 0)
                      | (g.tls ? SymTls : 0));
            if (bind) index.hash(hash128(n->second.key));
            if (undefined) {
                index.str(g.name);
                continue;
            }
            index.num(data_.b.size());
            data_.str(g.name);
            data_.u8v((g.zero ? GlZero : 0) | (g.tls ? GlTls : 0) | (g.lazy_guard ? GlLazy : 0) | (g.readonly ? GlReadonly : 0));
            data_.num(g.size), data_.num(g.align);
            data_.str(g.zero ? StringView() : StringView(reinterpret_cast<const char*>(g.data.data()), g.data.size()));
            data_.num(g.relocs.size());
            for (const Global::Reloc& r : g.relocs)
                data_.num(r.offset), data_.num(u64(r.string_index + 1)), data_.num(u64(r.global_index + 1)), data_.sig(r.addend);
            Vec<Pair<u32, i32>> ids;
            if (v)
                for (auto& [var, off, id] : unit_.data_ids)
                    if (var == v) ids.push_back({off, id->id});
            data_.num(ids.size());
            for (auto [off, id] : ids) data_.num(off), data_.num(u64(id));
        }
    }

    void group(StringView g) {
        // A group with a local type belongs to this file only.
        String own;
        if (g.find("@!") != StringView::npos || g.find("(anonymous") != StringView::npos || g.find("__lambda") != StringView::npos
            || g.find("(tu") != StringView::npos)
            own = String(g) + "\n" + unit_.salt, g = own;
        if (std::getenv("FTLC_UNIT_KEYS")) std::fprintf(stderr, "G %.*s\n", int(g.size()), g.data());
        Hash128 h = hash128(g);
        auto [it, fresh] = groups_.try_emplace(h.lo ^ h.hi, u32(groups_.size()));
        if (fresh) group_names_.hash(h);
        facts_.num(it->second);
    }

    void facts() {
        Out head = std::move(facts_);
        facts_ = {};
        facts_.num(unit_.opens.size());
        for (const UnitFacts::Open& p : unit_.opens) {
            Function* f = lowered_function(p.fn);
            facts_.num(f ? sym(f) + 1 : 0);
            if (!f) continue;
            facts_.num(u32(p.sel)), facts_.num(u32(p.load_off + 1)), facts_.num(p.first);
            facts_.u8v((p.sret ? OpSret : 0) | (p.any_shape ? OpAnyShape : 0) | (p.any_count ? OpAnyCount : 0)
                       | (p.data ? OpData : 0) | (p.wide ? OpWide : 0));
            facts_.num(p.groups.size());
            for (const String& g : p.groups) group(g);
            facts_.num(p.bases.size());
            for (const auto& [g, off] : p.bases) group(g), facts_.sig(off);
        }
        facts_.num(unit_.arms.size());
        for (const UnitFacts::Arm& a : unit_.arms) {
            u32 kind = a.id ? ArmVar : u32(u64(a.fn_id) >> 32) == callable_id_mark ? ArmCallable : ArmFn;
            facts_.u8v(kind | (a.target ? ArmTarget : 0) | (a.global ? ArmGlobal : 0) | (a.by_signature ? ArmSignature : 0)
                       | (a.data ? ArmData : 0) | (a.method ? ArmMethod : 0));
            group(a.group);
            facts_.num(kind == ArmVar ? u64(a.id->id) : u64(u32(a.fn_id)));
            if (a.target) facts_.num(sym(a.target));
            else if (a.global) facts_.num(u64(a.global->id));
            else facts_.sig(a.value);
            if (a.by_signature) {
                const Function* f = lowered_function(a.target);
                facts_.u8v(u8(f->ret_ty) | (a.target->hidden && a.target->ty->base->is_aggregate() ? 16 : 0)
                           | (a.target->ty->variadic ? 32 : 0));
                facts_.num(f->params.size());
                for (Ty t : f->params) facts_.u8v(u8(t));
            }
        }
        facts_.num(unit_.classes.size());
        for (const Var* v : unit_.classes) facts_.num(u64(v->id));
        facts_.num(unit_.excs.size());
        for (const UnitFacts::Exc& x : unit_.excs) {
            facts_.num(u64(x.id->id)), facts_.u8v(x.pointer | x.null << 1);
            facts_.num(x.caught.size());
            for (const auto& [key, code] : x.caught) facts_.hash(hash128(key)), facts_.sig(code);
        }
        facts_.num(unit_.inits.size());
        for (const UnitFacts::Init& i : unit_.inits)
            facts_.num(sym(i.fn)), facts_.num(i.of ? u64(i.of->id) + 1 : 0), facts_.sig(i.prio), facts_.u8v(i.tls);
        facts_.num(unit_.fn_ids.size());
        for (const Func* f : unit_.fn_ids) facts_.num(f && lowered_function(f) ? sym(f) + 1 : 0);
        facts_.num(unit_.callables.size());
        for (const auto& [key, inl] : unit_.callables) facts_.u8v(inl | !key.empty() << 1), facts_.hash(hash128(key));
        facts_.num(unit_.roots.size());
        for (const Func* f : unit_.roots) facts_.num(sym(f));
        facts_.num(prog_.main ? sym(prog_.main) + 1 : 0);
        facts_.u8v(mod_.coroutines | mod_.gnu_vectors << 1);
        facts_.num(unit_.sections.size());
        for (const auto& [v, name, align] : unit_.sections) facts_.num(u64(v->id)), facts_.str(name), facts_.num(align);
        Out all;
        all.num(groups_.size()), all.b += group_names_.b, all.b += facts_.b;
        facts_ = std::move(all);
    }

    void strings() {
        strings_.num(mod_.strings.size());
        for (usize k = 0; k < mod_.strings.size(); ++k)
            if (mod_.string_used[k]) strings_.u8v(1), strings_.str(mod_.strings[k]);
            else strings_.u8v(0);
    }

    Program& prog_;
    UnitFacts& unit_;
    Module& mod_;
    UnorderedMap<const Function*, const Func*> src_;
    UnorderedMap<const Function*, u32> at_;
    UnorderedMap<const Function*, u8> ranks_;
    Vec<Function*> fns_;
    Vec<u32> place_;
    UnorderedMap<u64, u32> groups_;
    Out body_, data_, strings_, facts_, group_names_;
};

struct FnSym {
    Function* f = nullptr;
    u32 unit = 0;
    u64 at = 0;
    u8 bind = 0, rank = 0;
    bool defined = false, reached = false, weak_ref = false, id_live = false;
    i64 id = 0;
    u32 user = ~0u;
};
struct VarSym {
    i32 index = -1;
    u32 unit = 0;
    u64 at = 0;
    u8 bind = 0;
    bool defined = false, weak_ref = false, is_id = false, tls = false, published = false;
    u32 user = ~0u;
};
struct Arm {
    u32 group = 0, id = 0;
    u8 kind = 0, flags = 0;
    u32 target = 0;
    i64 value = 0;
    u32 shape = ~0u;
};
struct OpenFn {
    u32 fn = 0;
    u32 sel = 0;
    i32 load_off = -1;
    u32 first = 0;
    u8 flags = 0;
    Vec<u32> groups;
    Vec<Pair<u32, i64>> bases;
};
struct Shape {
    Ty ret = Ty::None;
    bool sret = false, variadic = false;
    Vec<Ty> params;
};
struct InitCall {
    u32 fn, of;
    u32 unit;
    i32 prio;
    bool tls;
};
struct UnitFile {
    StringView packed[4];
    usize size[4] = {};
    Vec<u32> fn, var;
    Vec<u32> fn_id;
    Vec<u32> callable;
    Vec<u32> todo_fn, todo_var;
};
struct ExcType {
    u8 flags = 0;
    Vec<Pair<Hash128, i64>> caught;
};
struct HashOf128 {
    usize operator()(const Hash128& h) const { return usize(h.lo); }
};

class Merger {
   public:
    Merger(const Vec<String>& files, const MergeOptions& opts, Merged& out) : files_(files), opts_(opts), out_(out), m_(out.mod) {}

    void run() {
        units_.resize(files_.size());
        fns_.emplace_back(), vars_.emplace_back();
        for (usize k = 0; k < files_.size(); ++k) index(u32(k));
        if (!out_.errors.empty()) return;
        if (!main_) return void(out_.errors.push_back("undefined reference to 'main'"));
        std::stable_sort(inits_.begin(), inits_.end(), [](const InitCall& a, const InitCall& b) { return a.prio < b.prio; });
        for (usize k = 0; k < arms_.size(); ++k) {
            arms_of_group_[arms_[k].group].push_back(u32(k));
            arms_of_id_[id_key(arms_[k])].push_back(u32(k));
            if (arms_[k].flags & ArmSignature) signature_arms_.push_back(u32(k));
        }
        reach_fn(main_, 0);
        for (u32 r : roots_) reach_fn(r, 0);
        for (const InitCall& i : inits_)
            if (!i.tls && chosen(i)) reach_fn(i.fn, 0);
        while (load()) {}
        finish();
    }

   private:
    static u64 id_key(const Arm& a) { return u64(a.kind) << 32 | a.id; }
    bool chosen(const InitCall& i) const { return !i.of || vars_[i.of].unit == i.unit; }

    u32 group_id(const Hash128& h) {
        auto [it, fresh] = group_at_.try_emplace(h, u32(group_at_.size()));
        if (fresh) arms_of_group_.emplace_back(), group_open_.push_back(0);
        return it->second;
    }

    void index(u32 k) {
        UnitFile& u = units_[k];
        StringView d(files_[k]);
        if (!d.starts_with(StringView(file_magic, sizeof file_magic))) fatal("internal: a file of the batched link is not valid");
        In head(d, sizeof file_magic);
        for (int s = 0; s < 4; ++s) u.size[s] = head.num(), u.packed[s] = head.view(head.num());
        String text = unpack_bytes(u.packed[0], u.size[0]);
        In in(text);
        usize n = in.num();
        u.fn.resize(n);
        for (usize i = 0; i < n; ++i) {
            u32 flags = in.u8v();
            u8 bind = flags & SymBind;
            u32 id;
            if (bind) {
                auto [it, fresh] = fn_at_.try_emplace(in.hash(), u32(fns_.size()));
                if (fresh) fns_.emplace_back();
                id = it->second;
            } else id = u32(fns_.size()), fns_.emplace_back();
            u.fn[i] = id;
            FnSym& s = fns_[id];
            if (flags & SymDefined) {
                u64 at = in.num();
                u8 rank = u8(in.u8v());
                if (s.defined && s.bind == u8(UnitBind::Strong) && bind == s.bind) twice(id, k, at);
                if (!s.defined || bind > s.bind || (bind == s.bind && rank > s.rank))
                    s.defined = true, s.bind = bind, s.rank = rank, s.unit = k, s.at = at;
            } else {
                StringView name = in.str();
                Ty ret = static_cast<Ty>(in.u8v());
                if (in.u8v()) {
                    auto [it, fresh] = fn_at_.try_emplace(in.hash(), u32(fns_.size()));
                    if (fresh) fns_.emplace_back();
                    c_name_.try_emplace(id, it->second);
                }
                FnSym& s = fns_[id];
                if (!s.defined) undefined_.try_emplace(id, String(name), ret);
                s.weak_ref |= (flags & SymWeakRef) != 0;
            }
        }
        n = in.num();
        u.var.resize(n);
        for (usize i = 0; i < n; ++i) {
            u32 flags = in.u8v();
            u8 bind = flags & SymBind;
            u32 id;
            if (bind) {
                auto [it, fresh] = var_at_.try_emplace(in.hash(), u32(vars_.size()));
                if (fresh) vars_.emplace_back();
                id = it->second;
                if (flags & SymId) id_hash_.try_emplace(id, it->first);
            } else id = u32(vars_.size()), vars_.emplace_back();
            u.var[i] = id;
            VarSym& s = vars_[id];
            s.is_id |= (flags & SymId) != 0, s.tls |= (flags & SymTls) != 0;
            if (flags & SymDefined) {
                u64 at = in.num();
                if (s.defined && s.bind == u8(UnitBind::Strong) && bind == s.bind) twice_var(id, k, at);
                if (!s.defined || bind > s.bind) s.defined = true, s.bind = bind, s.unit = k, s.at = at;
            } else {
                StringView name = in.str();
                if (!s.defined) undefined_vars_.try_emplace(id, String(name));
                s.weak_ref |= (flags & SymWeakRef) != 0;
            }
        }
        facts(in, k);
    }

    void twice(u32 id, u32 unit, u64 at) {
        String name(In(stream(fns_[id].unit, 1), fns_[id].at).str());
        (void)at;
        out_.errors.push_back("multiple definition of '" + name + "' (" + opts_.names[fns_[id].unit] + ", " + opts_.names[unit] + ")");
    }
    void twice_var(u32 id, u32 unit, u64 at) {
        String name(In(stream(vars_[id].unit, 2), vars_[id].at).str());
        (void)at;
        out_.errors.push_back("multiple definition of '" + name + "' (" + opts_.names[vars_[id].unit] + ", " + opts_.names[unit] + ")");
    }

    void facts(In& in, u32 k) {
        UnitFile& u = units_[k];
        Vec<u32> groups(in.num());
        for (u32& g : groups) g = group_id(in.hash());
        for (usize n = in.num(); n--;) {
            u32 f = u32(in.num());
            if (!f--) continue;
            OpenFn o;
            o.fn = u.fn[f], o.sel = u32(in.num()), o.load_off = i32(in.num()) - 1, o.first = u32(in.num());
            o.flags = u8(in.u8v());
            for (usize g = in.num(); g--;) o.groups.push_back(groups[in.num()]);
            for (usize g = in.num(); g--;) {
                u32 b = groups[in.num()];
                o.bases.push_back({b, in.sig()});
            }
            auto [it, fresh] = open_at_.try_emplace(o.fn, u32(opens_.size()));
            if (fresh) {
                opens_.push_back(std::move(o));
                continue;
            }
            OpenFn& p = opens_[it->second];
            p.flags |= o.flags;
            for (const auto& b : o.bases)
                if (!contains(p.bases, b)) p.bases.push_back(b);
        }
        struct Raw {
            Arm a;
        };
        Vec<Raw> raw(in.num());
        Vec<Shape> shapes;
        for (Raw& r : raw) {
            Arm& a = r.a;
            u32 f = in.u8v();
            a.kind = f & 3, a.flags = u8(f & ~3u);
            a.group = groups[in.num()];
            a.id = u32(in.num());
            if (f & ArmTarget) a.target = u.fn[in.num()];
            else if (f & ArmGlobal) a.target = u.var[in.num()];
            else a.value = in.sig();
            if (f & ArmSignature) {
                Shape s;
                u32 b = in.u8v();
                s.ret = static_cast<Ty>(b & 15), s.sret = b & 16, s.variadic = b & 32;
                s.params.resize(in.num());
                for (Ty& t : s.params) t = static_cast<Ty>(in.u8v());
                String key(reinterpret_cast<const char*>(s.params.data()), s.params.size());
                key += char(b);
                auto [it, fresh] = shape_at_.try_emplace(std::move(key), u32(shapes_.size()));
                if (fresh) shapes_.push_back(std::move(s));
                a.shape = it->second;
            }
        }
        Vec<u32> classes(in.num());
        for (u32& c : classes) c = u.var[in.num()];
        // The first unit that gives a class gives all of its arms.
        for (usize n = in.num(); n--;) {
            u32 id = u.var[in.num()];
            ExcType x;
            x.flags = u8(in.u8v());
            for (usize c = in.num(); c--;) {
                Hash128 h = in.hash();
                x.caught.push_back({h, in.sig()});
            }
            excs_.try_emplace(id, std::move(x));
        }
        for (usize n = in.num(); n--;) {
            u32 f = u.fn[in.num()], of = u32(in.num());
            i32 prio = i32(in.sig());
            inits_.push_back({f, of ? u.var[of - 1] : 0, k, prio, in.u8v() != 0});
        }
        u.fn_id.resize(in.num());
        for (u32& f : u.fn_id) {
            u32 s = u32(in.num());
            f = s ? u.fn[s - 1] : 0;
        }
        u.callable.resize(in.num());
        for (u32& c : u.callable) {
            u32 f = in.u8v();
            Hash128 h = in.hash();
            if (f & 2) {
                auto [it, fresh] = callable_at_.try_emplace(h, u32(callables_.size()));
                if (fresh) callables_.push_back(f & 1);
                c = it->second;
            } else c = u32(callables_.size()), callables_.push_back(f & 1);
        }
        for (Raw& r : raw) {
            Arm& a = r.a;
            if (a.kind == ArmVar) a.id = u.var[a.id];
            else if (a.kind == ArmCallable) a.id = u.callable[a.id >> 1];
            else a.id = a.id < u.fn_id.size() ? u.fn_id[a.id] : 0;
            if (a.kind == ArmFn && !a.id) continue;
            u64 key = u64(a.group) * 0x9e3779b97f4a7c15ull ^ (u64(a.kind) << 32 | a.id);
            auto [it, fresh] = arm_unit_.try_emplace(key, k);
            if (fresh) arms_.push_back(a);
        }
        for (u32 c : classes) vars_[c].published = true;
        for (usize n = in.num(); n--;) roots_.push_back(u.fn[in.num()]);
        if (u32 m = u32(in.num()); m && !main_) main_ = u.fn[m - 1];
        u32 f = in.u8v();
        m_.coroutines |= (f & 1) != 0, m_.gnu_vectors |= (f & 2) != 0;
        for (usize n = in.num(); n--;) {
            u32 v = u.var[in.num()];
            String name(in.str());
            sections_.push_back({v, std::move(name), u32(in.num())});
        }
    }

    // The unpacked streams of the unit that the loader works on.
    const String& stream(u32 unit, int s) {
        if (open_unit_ != unit) open_unit_ = unit, open_[1].clear(), open_[2].clear(), open_[3].clear(), strings_.clear();
        if (open_[s].empty()) open_[s] = unpack_bytes(units_[unit].packed[s], units_[unit].size[s]);
        return open_[s];
    }

    Function* reach_fn(u32 id, u32 user) {
        if (auto it = c_name_.find(id); it != c_name_.end() && !fns_[id].defined && fns_[it->second].defined)
            return fns_[id].f = reach_fn(it->second, user);
        FnSym& s = fns_[id];
        if (s.f) return s.f;
        s.f = function_arena().make<Function>();
        s.user = user;
        s.reached = true;
        if (s.defined) units_[s.unit].todo_fn.push_back(id), more_ = true;
        else {
            s.f->undefined = true;
            if (auto it = undefined_.find(id); it != undefined_.end()) s.f->name = it->second.first, s.f->ret_ty = it->second.second;
        }
        if (auto it = open_at_.find(id); it != open_at_.end()) open(it->second);
        return s.f;
    }
    i32 reach_var(u32 id, u32 user) {
        VarSym& s = vars_[id];
        if (s.index >= 0) return s.index;
        s.index = i32(m_.globals.size());
        s.user = user;
        Global& g = m_.globals.emplace_back();
        g.tls = s.tls;
        if (s.defined) units_[s.unit].todo_var.push_back(id), more_ = true;
        else {
            auto it = undefined_vars_.find(id);
            String name = it != undefined_vars_.end() ? it->second : String("?");
            g.name = name, g.size = 8;
            bool stop = name.starts_with("__stop_");
            String sec = stop || name.starts_with("__start_") ? name.substr(stop ? 7 : 8) : String();
            bool found = false;
            for (const Section& x : sections_) found |= !sec.empty() && x.name == sec;
            if (found) {
                bounds_.push_back({vars_[id].index, sec, stop});
                if (open_sections_.insert(sec).second)
                    for (usize k = 0; k < sections_.size(); ++k)
                        if (sections_[k].name == sec) reach_var(sections_[k].var, user);
            } else if (s.weak_ref) weak_vars_.insert(s.index);
            else bad_vars_.push_back({name, user});
        }
        if (s.is_id) live(u64(ArmVar) << 32 | id);
        return s.index;
    }

    void open(u32 k) {
        const OpenFn o = opens_[k];
        opened_.push_back(k);
        for (u32 g : o.groups) open_group(g);
        for (auto [g, off] : o.bases) open_group(g);
        if ((o.flags & (OpAnyShape | OpData)) && !any_open_) {
            any_open_ = true;
            for (u32 a : signature_arms_)
                if (live_.contains(id_key(arms_[a]))) reach_arm(arms_[a]);
        }
    }
    void open_group(u32 g) {
        if (group_open_[g]) return;
        group_open_[g] = 1;
        for (u32 a : arms_of_group_[g])
            if (live_.contains(id_key(arms_[a]))) reach_arm(arms_[a]);
    }
    void live(u64 key) {
        if (!live_.insert(key).second) return;
        auto it = arms_of_id_.find(key);
        if (it == arms_of_id_.end()) return;
        for (u32 a : Vec<u32>(it->second))
            if (group_open_[arms_[a].group] || (any_open_ && (arms_[a].flags & ArmSignature))) reach_arm(arms_[a]);
    }
    void reach_arm(const Arm& a) {
        u32 t = a.target, f = a.flags;
        if (f & ArmTarget) reach_fn(t, 0);
        else if (f & ArmGlobal) reach_var(t, 0);
    }

    // An id of the child: the parent knows the real value after the last body.
    bool marked_id(u32 unit, i64 v, u64& key) {
        u32 hi = u32(u64(v) >> 32), lo = u32(v);
        const UnitFile& u = units_[unit];
        if (hi == fn_id_mark && lo < u.fn_id.size()) {
            if (!u.fn_id[lo]) return false;
            key = u64(ArmFn) << 32 | u.fn_id[lo];
        } else if (hi == callable_id_mark && lo >> 1 < u.callable.size()) key = u64(ArmCallable) << 32 | u.callable[lo >> 1];
        else return false;
        live(key);
        return true;
    }

    bool load() {
        if (!more_) return false;
        more_ = false;
        for (u32 k = 0; k < units_.size(); ++k)
            while (!units_[k].todo_fn.empty() || !units_[k].todo_var.empty()) {
                Vec<u32> fs = std::move(units_[k].todo_fn), vs = std::move(units_[k].todo_var);
                units_[k].todo_fn = {}, units_[k].todo_var = {};
                for (u32 id : fs) load_fn(k, id);
                for (u32 id : vs) load_var(k, id);
            }
        return true;
    }

    i32 code_text(u32 unit, u64 k) {
        string(unit, k, false);
        m_.strings.push_back(String(strings_[usize(k)].first)), m_.string_used.push_back(false);
        return i32(m_.strings.size()) - 1;
    }
    i32 string(u32 unit, u64 k, bool add = true) {
        if (strings_.empty() || open_unit_ != unit) {
            const String& s = stream(unit, 3);
            In in(s);
            strings_.resize(in.num());
            for (auto& [text, index] : strings_) {
                if (in.u8v()) text = in.str();
                index = -1;
            }
        }
        auto& [text, index] = strings_[usize(k)];
        if (index < 0 && add) {
            auto [it, fresh] = string_at_.try_emplace(String(text), i32(m_.strings.size()));
            if (fresh) m_.strings.push_back(String(text)), m_.string_used.push_back(true);
            index = it->second;
        }
        return index;
    }

    void load_var(u32 unit, u32 id) {
        In in(stream(unit, 2), vars_[id].at);
        i32 index = vars_[id].index;
        Global g;
        g.name = String(in.str());
        u32 f = in.u8v();
        g.zero = f & GlZero, g.tls = f & GlTls, g.lazy_guard = f & GlLazy, g.readonly = f & GlReadonly;
        g.size = u32(in.num()), g.align = u32(in.num());
        StringView data = in.str();
        g.data.assign(data.begin(), data.end());
        m_.lazy_guards |= g.lazy_guard;
        const UnitFile& u = units_[unit];
        for (usize n = in.num(); n--;) {
            Global::Reloc r;
            r.offset = u32(in.num());
            u64 s = in.num(), v = in.num();
            r.addend = in.sig();
            r.string_index = s ? string(unit, s - 1) : -1;
            r.global_index = v ? reach_var(u.var[v - 1], 0) : -1;
            g.relocs.push_back(r);
        }
        for (usize n = in.num(); n--;) {
            u32 off = u32(in.num()), v = u.var[in.num()];
            reach_var(v, 0);
            class_words_.push_back({index, off, v});
        }
        if (g.size == 0 && g.data.empty() && vars_[id].bind == u8(UnitBind::Tentative)) g.size = 8;
        for (usize i = 0; i + 8 <= g.data.size(); ++i) {
            if (g.data[i + 4] != 0x31 || g.data[i + 5] != 0x5a || g.data[i + 6] != 0x7c) continue;
            i64 v;
            std::memcpy(&v, g.data.data() + i, 8);
            u64 key;
            if (marked_id(unit, v, key)) id_words_.push_back({index, u32(i), key}), i += 7;
        }
        m_.globals[usize(index)] = std::move(g);
        ++out_.stats.globals;
    }

    void load_fn(u32 unit, u32 id) {
        In in(stream(unit, 1), fns_[id].at);
        Function& f = *fns_[id].f;
        m_.funcs.push_back(&f);
        ++out_.stats.bodies;
        const UnitFile& u = units_[unit];
        f.name = String(in.str());
        u64 flags = in.num(), bit = 0;
#define X(n) f.n = flags >> bit++ & 1;
        FTL_UNIT_FLAGS(X)
#undef X
        f.ret_ty = static_cast<Ty>(in.u8v()), f.align = u32(in.num()), f.attrs = u16(in.num());
        f.dispatch_targets = u16(in.num()), f.dispatch_arg = i8(in.sig());
        f.sret_size = u32(in.num()), f.late_size = u32(in.num()), f.ret_align = u8(in.num());
        f.target_isa = in.num(), f.low_isa = in.num(), f.decl_line = u32(in.num()), f.asm_impossible_at = in.num();
        f.params.resize(in.num());
        for (Ty& t : f.params) t = static_cast<Ty>(in.u8v());
        auto piece = [&] {
            Function::RetPiece p;
            p.offset = u8(in.u8v());
            u32 b = in.u8v();
            p.mem = static_cast<Ty>(b >> 1), p.sign = b & 1;
            return p;
        };
        for (usize n = in.num(); n--;) f.ret_pieces.push_back(piece());
        for (usize n = in.num(); n--;) {
            Function::ArgPiece a;
            a.param = u8(in.u8v()), a.align = u8(in.u8v()), a.p = piece();
            f.arg_pieces.push_back(a);
        }
        StringView r = in.str();
        f.restrict_params.assign(r.begin(), r.end());
        f.deref_params.resize(in.num());
        for (u32& d : f.deref_params) d = u32(in.num());
        f.local_consts.resize(in.num());
        for (Vec<u8>& c : f.local_consts) {
            StringView s = in.str();
            c.assign(s.begin(), s.end());
        }
        f.switches.resize(in.num());
        for (SwitchTable& s : f.switches)
            s.begin = u32(in.num()), s.end = u32(in.num()), s.in_range = in.u8v(), s.weights = u32(in.num()) - 1u;
        f.switch_cases.resize(in.num());
        for (SwitchCase& c : f.switch_cases) c.lo = in.num(), c.hi = c.lo + in.num(), c.succ = u32(in.num());
        f.switch_weights.resize(in.num());
        in.raw(f.switch_weights.data(), f.switch_weights.size() * 4);
        if (usize n = in.num()) {
            Vec<AsmFix> fixes;
            while (n--) {
                AsmFix a;
                u64 fn = in.num();
                a.fn = fn ? reach_fn(u.fn[fn - 1], id) : nullptr;
                a.addend = in.sig(), a.at = u32(in.num());
                u64 g = in.num();
                a.global = g ? reach_var(u.var[g - 1], id) : -1;
                a.kind = char(in.u8v());
                fixes.push_back(a);
            }
            if (!m_.asm_fixes) m_.asm_fixes = std::make_unique<decltype(m_.asm_fixes)::element_type>();
            (*m_.asm_fixes)[&f] = std::move(fixes);
        }
        usize nb = in.num(), ni = in.num();
        for (usize k = 0; k < nb; ++k) f.new_block();
        Vec<u32> count(nb);
        for (usize k = 0; k < nb; ++k) {
            Block* b = f.blocks[k];
            u32 bf = in.u8v();
            b->cold = bf & 1, b->dispatch = bf & 2, b->hint_cold = bf & 4, b->vector_loop = bf & 8, b->in_handler = bf & 16;
            count[k] = u32(in.num());
            usize ns = in.num(), np = in.num();
            while (ns--) b->succs.push_back(f.blocks.at(in.num()));
            while (np--) b->preds.push_back(f.blocks.at(in.num()));
        }
        insts_.resize(ni);
        for (Inst*& i : insts_) i = f.new_inst(Op::Const, Ty::None);
        usize k = 0;
        for (usize b = 0; b < nb; ++b) {
            f.blocks[b]->insts.reserve(count[b]);
            for (u32 c = 0; c < count[b]; ++c, ++k) {
                Inst* i = insts_[k];
                i->block = f.blocks[b];
                f.blocks[b]->insts.push_back(i);
                inst(in, unit, id, *i, k);
            }
        }
    }

    void inst(In& in, u32 unit, u32 user, Inst& i, usize k) {
        const UnitFile& u = units_[unit];
        u32 op = in.u8v(), b = in.u8v();
        i.op = static_cast<Op>(op & 127), i.ty = static_cast<Ty>(b & 15);
        if (b & 32) i.mem = static_cast<Ty>(in.u8v());
        if (b & 16) i.tbaa = u8(in.u8v());
        if (op & 128) {
            u32 a = in.u8v(), c = in.u8v();
            i.dead = a & 1, i.unpredictable = a >> 1 & 1, i.extent = a >> 2 & 1, i.crossing = a >> 3 & 1, i.int_addr = a >> 4 & 1;
            i.call_copy = a >> 5 & 1, i.late = a >> 6 & 1, i.fresh = a >> 7;
            i.lifetime = c & 1, i.boolean = c >> 1 & 1, i.mem_signed = c >> 2 & 1, i.nsw = c >> 3 & 1, i.inbounds = c >> 4 & 1;
            i.align_log = u8(in.u8v());
        }
        if (b & 64) {
            if (i.op == Op::Call || i.op == Op::CallHi) {
                u32 to = u.fn[in.num()];
                i.callee = reach_fn(to, user);
                if (fns_[to].weak_ref && !fns_[to].defined) weak_calls_.push_back(&i);
            } else if (i.op == Op::FConst) in.raw(&i.fimm, 8);
            else {
                i.imm = in.sig();
                if (i.op == Op::GlobalAddr) i.imm = reach_var(u.var[usize(i.imm)], user);
                else if (i.op == Op::StrAddr) i.imm = string(unit, u64(i.imm));
                else if (is_code_text(i)) {
                    i64 a = asm_arg(&i);
                    i.imm = asm_imm(asm_kind(&i), code_text(unit, u64(a & ~asm_blob_dual)) | (a & asm_blob_dual));
                }
                else if (i.op == Op::Const && i.ty == Ty::I64)
                    if (u64 key; marked_id(unit, i.imm, key)) id_consts_.push_back({&i, key});
            }
        } else if (i.op == Op::GlobalAddr) i.imm = reach_var(u.var[0], user);
        else if (i.op == Op::StrAddr) i.imm = string(unit, 0);
        else if (i.op == Op::Call || i.op == Op::CallHi) fatal("internal: a call without a function");
        usize n = in.num();
        for (usize o = 0; o < n; ++o) i.ops.push_back(insts_.at(usize(i64(k) - in.sig())));
    }

    // The value of each id that something reached.
    void number() {
        Vec<Pair<u32, u32>> order;
        for (u32 a : signature_arms_)
            if (live_.contains(id_key(arms_[a])) && !fns_[arms_[a].id].id_live) {
                fns_[arms_[a].id].id_live = true;
                order.push_back({arms_[a].group, arms_[a].id});
            }
        std::stable_sort(order.begin(), order.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
        i64 next = 16;
        for (auto [g, f] : order) fns_[f].id = next++;
        Vec<u64> rest(live_.begin(), live_.end());
        sort(rest);
        for (u64 key : rest)
            if (key >> 32 == ArmFn && !fns_[u32(key)].id) fns_[u32(key)].id = next++;
        m_.fn_ids = next - 1;
        i32 class_id = 0, exc_id = 0;
        for (u64 key : rest) {
            if (key >> 32 != ArmVar) continue;
            u32 v = u32(key);
            Global& g = m_.globals[usize(vars_[v].index)];
            i32 id = excs_.contains(v) ? ++exc_id : ++class_id;
            g.data.resize(4), g.size = 4, g.zero = false, g.readonly = true;
            std::memcpy(g.data.data(), &id, 4);
            if (excs_.contains(v)) exc_order_.push_back(v);
        }
    }
    i64 id_value(u64 key) {
        u32 k = u32(key);
        switch (key >> 32) {
        case ArmFn: return !fns_[k].defined && fns_[k].weak_ref ? 0 : fns_[k].id;
        case ArmCallable: return -(2 * i64(k + 8) + !callables_[k]);
        default: {
            i32 id = 0;
            if (vars_[k].index >= 0) std::memcpy(&id, m_.globals[usize(vars_[k].index)].data.data(), 4);
            return id;
        }
        }
    }

    // A function with the name and the type of f. It takes the place of f, and f keeps its body under another name.
    Function* wrap(u32 id) {
        Function* old = function_arena().make<Function>();
        Function* f = fns_[id].f;
        Vec<Inst*> none;
        old->name = f->name + ".default";
        old->ret_ty = f->ret_ty, old->params = f->params, old->attrs = f->attrs, old->ret_bool = f->ret_bool;
#define X(n) old->n = f->n;
        FTL_UNIT_FLAGS(X)
#undef X
        old->sret_size = f->sret_size, old->ret_align = f->ret_align, old->ret_pieces = f->ret_pieces;
        old->local_consts = std::move(f->local_consts);
        old->pages = exchange(f->pages, {});
        old->blocks = std::move(f->blocks);
        old->next_id = exchange(f->next_id, 0);
        old->switches = std::move(f->switches), old->switch_cases = std::move(f->switch_cases);
        for (Block* b : old->blocks) b->fn = old;
        old->cfg_changed(), f->cfg_changed();
        f->blocks.clear(), f->switches.clear(), f->switch_cases.clear();
        m_.funcs.push_back(old);
        return old;
    }

    struct Case {
        u64 value;
        const Arm* arm;
        i64 adjust;
        bool by_shape;
    };
    static void add_switch(Function& f, Block* at, Inst* v, const Vec<Pair<u64, Block*>>& cases, Block* other) {
        Inst* t = f.new_inst(Op::Switch, Ty::None);
        t->ops.push_back(v);
        t->imm = i64(f.switches.size());
        at->append(t);
        u32 begin = u32(f.switch_cases.size());
        at->succs.push_back(other), other->preds.push_back(at);
        UnorderedMap<Block*, u32> slot;
        slot[other] = 0;
        for (auto [val, b] : cases) {
            auto [it, fresh] = slot.try_emplace(b, u32(at->succs.size()));
            if (fresh) at->succs.push_back(b), b->preds.push_back(at);
            if (f.switch_cases.size() > begin && f.switch_cases.back().hi + 1 == val && f.switch_cases.back().succ == it->second)
                f.switch_cases.back().hi = val;
            else f.switch_cases.push_back({val, val, it->second});
        }
        f.switches.push_back({begin, u32(f.switch_cases.size()), false, ~0u});
    }

    static bool is_fp(Ty t) { return t == Ty::F32 || t == Ty::F64; }
    static bool same_shape(const Shape& s, Ty ret, bool sret, const Vec<Ty>& params, usize first, usize end, bool any_count) {
        if (s.variadic || s.sret != sret) return false;
        if (is_fp(s.ret) != is_fp(ret)) return false;
        usize n = s.params.size() - s.sret, m = end - first;
        if (!any_count && n != m) return false;
        for (usize i = 0; i < n && i < m; ++i)
            if (is_fp(s.params[i + s.sret]) != is_fp(params[first + i])) return false;
        return true;
    }
    static Inst* fit(IRBuilder& b, Inst* v, Ty to) {
        if (v->ty == to || to == Ty::None || v->ty == Ty::None) return v;
        if (to == Ty::I32) return v->ty == Ty::I64 ? b.make(Op::Trunc, to, {v}) : b.make(Op::FToSI, to, {v});
        if (to == Ty::I64) return v->ty == Ty::I32 ? b.make(Op::SExt, to, {v}) : b.make(Op::FToSI, to, {v});
        if (to == Ty::F64) return v->ty == Ty::F32 ? b.make(Op::FExt, to, {v}) : b.make(Op::SIToF, to, {v});
        if (to == Ty::F32) return v->ty == Ty::F64 ? b.make(Op::FTrunc, to, {v}) : v;
        return v;
    }
    static Inst* zero(IRBuilder& b, Ty t) {
        if (!is_fp(t)) return b.constant(t, 0);
        Inst* c = b.make(Op::FConst, t);
        c->fimm = 0;
        return c;
    }

    void dispatcher(const OpenFn& o) {
        Function* f = fns_[o.fn].f;
        if (fns_[o.fn].defined == false) return;
        Vec<Case> cases;
        UnorderedSet<u64> have;
        auto take = [&](u32 k, i64 adjust, bool by_shape) {
            const Arm& a = arms_[k];
            u64 key = id_key(a);
            if (!live_.contains(key)) return;
            if (a.kind == ArmFn && !fns_[a.id].defined && fns_[a.id].weak_ref) return;
            u64 v = u64(id_value(key));
            if (have.insert(v).second) cases.push_back({v, &a, adjust, by_shape});
        };
        for (u32 g : o.groups)
            for (u32 k : arms_of_group_[g]) take(k, 0, (o.flags & OpWide) != 0);
        for (auto [g, off] : o.bases)
            for (u32 k : arms_of_group_[g]) take(k, off, false);
        bool selects_fn = o.load_off < 0 && f->params.size() > o.sel && f->params[o.sel] == Ty::I64 && !(o.flags & OpWide);
        usize end = o.sel >= o.first && o.sel ? o.sel : f->params.size();
        if (selects_fn && (o.flags & (OpAnyShape | OpData)))
            for (u32 k : signature_arms_) {
                const Arm& a = arms_[k];
                if (a.flags & ArmMethod) continue;
                if (!(o.flags & OpAnyShape) && !(a.flags & ArmData)) continue;
                if (same_shape(shapes_[a.shape], f->ret_ty, (o.flags & OpSret) != 0, f->params, o.first, end, (o.flags & OpAnyCount) != 0))
                    take(k, 0, true);
            }
        if (cases.empty()) return;
        std::stable_sort(cases.begin(), cases.end(), [](const Case& x, const Case& y) { return x.value < y.value; });
        Function* other = wrap(o.fn);
        Block* entry = f->new_block();
        IRBuilder b(*f, entry);
        Vec<Inst*> args;
        for (usize k = 0; k < f->params.size(); ++k) {
            Inst* a = b.make(Op::Arg, f->params[k]);
            a->imm = i64(k);
            args.push_back(a);
        }
        Inst* sel = args[o.sel];
        if (o.load_off >= 0) sel = b.load(Ty::I32, Ty::I32, b.offset(sel, o.load_off), true);
        u64 mask = sel->ty == Ty::I64 ? ~u64{0} : 0xffffffffu;
        Vec<Pair<u64, Block*>> to;
        UnorderedMap<String, Block*> same;
        auto give = [&](IRBuilder& at, Inst* v) {
            Inst* r = at.make(Op::Ret, Ty::None);
            if (v && f->ret_ty != Ty::None) r->ops.push_back(v);
        };
        Block* rest = f->new_block();
        {
            IRBuilder d(*f, rest);
            Inst* c = d.make(Op::Call, other->ret_ty);
            c->callee = other;
            for (Inst* a : args) c->ops.push_back(a);
            give(d, c);
        }
        for (const Case& c : cases) {
            const Arm& a = *c.arm;
            String key = std::to_string(a.flags & (ArmTarget | ArmGlobal)) + ":" + std::to_string(a.target) + ":"
                + std::to_string(a.value) + ":" + std::to_string(c.adjust);
            Block*& block = same[key];
            if (!block) {
                block = f->new_block();
                IRBuilder d(*f, block);
                if (a.flags & ArmTarget) {
                    Function* t = fns_[a.target].f;
                    Inst* call = f->new_inst(Op::Call, t->ret_ty);
                    call->callee = t;
                    arm_args(d, o, c, t, args, end, call->ops);
                    d.put(call);
                    give(d, f->ret_ty == Ty::None ? nullptr : t->ret_ty == Ty::None ? zero(d, f->ret_ty) : fit(d, call, f->ret_ty));
                } else if (a.flags & ArmGlobal) {
                    Inst* g = d.make(Op::GlobalAddr, ptr_ty);
                    g->imm = vars_[a.target].index;
                    give(d, g);
                } else {
                    give(d, d.constant(f->ret_ty, a.value));
                }
            }
            to.push_back({c.value & mask, block});
        }
        std::stable_sort(to.begin(), to.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
        add_switch(*f, entry, sel, to, rest);
        f->dispatch_targets = u16(std::min<usize>(0xffff, to.size()));
    }

    void arm_args(IRBuilder& d, const OpenFn& o, const Case& c, Function* t, const Vec<Inst*>& args, usize end, OpList& ops) {
        if (!(c.arm->flags & ArmSignature)) {
            for (Inst* a : args) ops.push_back(a);
            return;
        }
        const Vec<Ty>& ps = t->params;
        if (o.flags & OpWide) {
            usize next[2] = {1, 7};
            for (Ty p : ps) {
                usize& k = next[is_fp(p)];
                usize limit = is_fp(p) ? args.size() : 7;
                ops.push_back(k < limit ? fit(d, args[k++], p) : zero(d, p));
            }
            return;
        }
        if (o.flags & OpSret) ops.push_back(args[0]);
        for (usize k = o.first; k < end && (ops.size() < ps.size() || !c.by_shape); ++k) {
            Inst* v = args[k];
            if (k == o.first && c.adjust) v = d.offset(v, c.adjust);
            ops.push_back(c.by_shape || ops.size() < ps.size() ? fit(d, v, ps[ops.size()]) : v);
        }
        while (ops.size() < ps.size()) ops.push_back(zero(d, ps[ops.size()]));
        if (end != args.size())
            for (usize k = end + 1; k < args.size(); ++k) ops.push_back(args[k]);
    }

    // Does the handler of type c catch an object of type t?
    void exception_match() {
        auto it = open_named_.find("isa");
        if (it == open_named_.end() || !fns_[it->second].f || exc_order_.empty()) return;
        Function* f = fns_[it->second].f;
        Function* other = wrap(it->second);
        Block* entry = f->new_block();
        IRBuilder b(*f, entry);
        Inst* args[2];
        for (int k = 0; k < 2; ++k) args[k] = b.make(Op::Arg, Ty::I32), args[k]->imm = k;
        Block* rest = f->new_block();
        {
            IRBuilder d(*f, rest);
            Inst* c = d.make(Op::Call, other->ret_ty, {args[0], args[1]});
            c->callee = other;
            d.make(Op::Ret, Ty::None, {c});
        }
        UnorderedMap<i64, Block*> answers;
        auto answer = [&](i64 code) {
            Block*& r = answers[code];
            if (!r) {
                r = f->new_block();
                IRBuilder d(*f, r);
                d.make(Op::Ret, Ty::None, {d.constant(Ty::I32, code)});
            }
            return r;
        };
        UnorderedMap<Hash128, u32, HashOf128> by_key;
        for (u32 v : exc_order_) by_key[id_hash_[v]] = v;
        Vec<Pair<u64, Block*>> types;
        for (u32 t : exc_order_) {
            const ExcType& x = excs_[t];
            Vec<Pair<u64, Block*>> codes{{u64(id_value(u64(ArmVar) << 32 | t)), answer(1)}};
            UnorderedSet<u64> have{codes[0].first};
            auto add = [&](u32 c, i64 code) {
                u64 v = u64(id_value(u64(ArmVar) << 32 | c));
                if (have.insert(v).second) codes.push_back({v, answer(code)});
            };
            for (const auto& [h, code] : x.caught)
                if (auto c = by_key.find(h); c != by_key.end()) add(c->second, code);
            if (x.flags & 2)
                for (u32 c : exc_order_)
                    if (excs_[c].flags & 1) add(c, 1);
            std::stable_sort(codes.begin(), codes.end(), [](const auto& p, const auto& q) { return p.first < q.first; });
            Block* test = f->new_block();
            add_switch(*f, test, args[1], codes, rest);
            types.push_back({codes.empty() ? 0 : u64(id_value(u64(ArmVar) << 32 | t)), test});
        }
        std::stable_sort(types.begin(), types.end(), [](const auto& p, const auto& q) { return p.first < q.first; });
        add_switch(*f, entry, args[0], types, rest);
    }

    void initializers(const char* name, bool tls) {
        auto it = open_named_.find(name);
        if (it == open_named_.end() || !fns_[it->second].f) return;
        u32 id = it->second;
        Function* f = fns_[id].f;
        Function* first = fns_[id].defined ? wrap(id) : nullptr;
        if (!first) {
            fns_[id].defined = true, f->undefined = false;
            f->name = "__ftl_global_init", f->ret_ty = Ty::None;
            m_.funcs.push_back(f);
        }
        IRBuilder b(*f, f->new_block());
        if (first) b.make(Op::Call, Ty::None)->callee = first;
        for (const InitCall& i : inits_)
            if (i.tls == tls && chosen(i)) b.make(Op::Call, Ty::None)->callee = fns_[i.fn].f;
        b.make(Op::Ret, Ty::None);
    }

    void finish() {
        for (const char* n : {"isa", "global_init", "tls_lazy"})
            if (auto it = fn_at_.find(hash128(String("open:") + n)); it != fn_at_.end()) open_named_[n] = it->second;
        // The initializers of the thread-local objects run at the first use in each thread.
        if (auto it = open_named_.find("tls_lazy"); it != open_named_.end() && fns_[it->second].f) {
            for (const InitCall& i : inits_)
                if (i.tls && chosen(i)) reach_fn(i.fn, 0);
            while (load()) {}
        }
        number();
        for (auto& [i, key] : id_consts_) i->imm = id_value(key);
        for (auto& [g, off, key] : id_words_) {
            i64 v = id_value(key);
            std::memcpy(m_.globals[usize(g)].data.data() + off, &v, 8);
        }
        for (auto& [g, off, v] : class_words_) {
            i32 id = i32(id_value(u64(ArmVar) << 32 | v));
            std::memcpy(m_.globals[usize(g)].data.data() + off, &id, 4);
        }
        for (Inst* i : weak_calls_) {
            bool fp = is_fp(i->ty);
            i->op = fp ? Op::FConst : Op::Const, i->callee = nullptr, i->imm = 0;
            if (i->ty == Ty::None) i->ty = Ty::I64;
            i->mem = Ty::None;
            i->ops.clear();
        }
        for (usize k = 0; k < opened_.size(); ++k) dispatcher(opens_[opened_[k]]);
        exception_match();
        initializers("global_init", false);
        initializers("tls_lazy", true);
        place_sections();
        if (auto it = var_at_.find(hash128("C:__ftl_exc_active")); it != var_at_.end() && vars_[it->second].index >= 0)
            m_.exc_flag = vars_[it->second].index;
        m_.main = fns_[main_].f;
        for (auto& [name, user] : bad_vars_)
            out_.errors.push_back("'" + name + "' is declared but never defined" + used_in(user));
        for (u32 k = 1; k < fns_.size(); ++k)
            if (fns_[k].f && fns_[k].f->undefined)
                out_.undefined.push_back({fns_[k].f, fns_[k].f->name, fns_[k].user && fns_[fns_[k].user].f ? fns_[fns_[k].user].f->name : String()});
        for (u64 key : live_)
            if (key >> 32 == ArmVar && !vars_[u32(key)].published && !excs_.contains(u32(key)))
                lost_class(u32(key));
        out_.stats.functions = m_.funcs.size();
        out_.stats.loaded = m_.globals.size();
        m_.global_uses_ready = true;
        usize n = m_.globals.size();
        parallel_for(iota_order(m_.funcs.size()), m_.funcs.size() * 20000, [&](u32 k) {
            Function& f = *m_.funcs[k];
            f.global_uses = scan_global_uses(f, n);
            if (opts_.call_scan) {
                u8 vec = 0, s = scan_calls(f, f.lowered_callees, vec);
                f.lowered_scan = s & scan_mem_size_load ? 0 : s | (vec ? scan_vector_insts : 0) | scan_taken;
            }
        });
    }
    String used_in(u32 user) { return user && fns_[user].f ? " (used in '" + fns_[user].f->name + "')" : String(); }
    void lost_class(u32 v) {
        if (m_.globals[usize(vars_[v].index)].name.find('+') != String::npos) return;
        out_.errors.push_back("undefined reference to the virtual functions of '" + m_.globals[usize(vars_[v].index)].name + "'"
                              + used_in(vars_[v].user));
    }

    // The objects of one named section stand side by side, and __start_ and __stop_ are its ends.
    void place_sections() {
        if (open_sections_.empty()) return;
        UnorderedMap<String, i32> object;
        UnorderedMap<i32, Pair<i32, i64>> moved;
        for (const Section& s : sections_) {
            i32 v = vars_[s.var].index;
            if (v < 0 || !open_sections_.contains(s.name) || moved.contains(v)) continue;
            auto [it, first] = object.try_emplace(s.name, v);
            Global &g = m_.globals[usize(v)], &obj = m_.globals[usize(it->second)];
            if (first) {
                obj.name = "__start_" + s.name, obj.align = s.align;
                obj.data.resize(obj.size, 0);
                moved[v] = {v, 0};
                continue;
            }
            u32 at = (obj.size + s.align - 1) / s.align * s.align;
            obj.data.resize(at, 0);
            obj.data.insert(obj.data.end(), g.data.begin(), g.data.end());
            obj.size = at + g.size;
            obj.data.resize(obj.size, 0);
            obj.align = max(obj.align, s.align);
            obj.zero &= g.zero, obj.readonly &= g.readonly;
            for (const Global::Reloc& r : g.relocs) obj.relocs.push_back({r.offset + at, r.string_index, r.global_index, r.addend});
            g.relocs.clear();
            moved[v] = {it->second, at};
        }
        for (const auto& [v, name, stop] : bounds_)
            if (auto it = object.find(name); it != object.end())
                moved[v] = {it->second, stop ? i64(m_.globals[usize(it->second)].size) : 0};
        for (Global& g : m_.globals)
            for (Global::Reloc& r : g.relocs)
                if (auto it = moved.find(r.global_index); it != moved.end()) r.addend += it->second.second, r.global_index = it->second.first;
        for (Function* f : m_.funcs)
            for (Block* b : f->blocks)
                for (usize k = 0; k < b->insts.size(); ++k) {
                    Inst* i = b->insts[k];
                    auto it = i->op == Op::GlobalAddr ? moved.find(i32(i->imm)) : moved.end();
                    if (it == moved.end()) continue;
                    i->imm = it->second.first;
                    if (!it->second.second) continue;
                    IRBuilder at = IRBuilder(*f, b).at(b, k);
                    Inst* base = at.make(Op::GlobalAddr, ptr_ty);
                    base->imm = i->imm;
                    Inst* off = at.constant(ptr_ty, it->second.second);
                    i->op = Op::Add, i->imm = 0, i->ops = {base, off};
                }
    }

    const Vec<String>& files_;
    const MergeOptions& opts_;
    Merged& out_;
    Module& m_;
    Vec<UnitFile> units_;
    Vec<FnSym> fns_;
    Vec<VarSym> vars_;
    UnorderedMap<Hash128, u32, HashOf128> fn_at_, var_at_, group_at_, callable_at_;
    UnorderedMap<u32, Hash128> id_hash_;
    UnorderedMap<u32, Pair<String, Ty>> undefined_;
    UnorderedMap<u32, String> undefined_vars_;
    UnorderedMap<u32, u32> c_name_;
    Vec<Vec<u32>> arms_of_group_;
    Vec<u8> group_open_;
    UnorderedMap<u64, Vec<u32>> arms_of_id_;
    UnorderedMap<u64, u32> arm_unit_;
    Vec<Arm> arms_;
    Vec<u32> signature_arms_;
    Vec<OpenFn> opens_;
    UnorderedMap<u32, u32> open_at_;
    Vec<u32> opened_;
    UnorderedMap<String, u32> open_named_;
    bool any_open_ = false, more_ = false;
    Vec<Shape> shapes_;
    UnorderedMap<String, u32> shape_at_;
    Vec<bool> callables_;
    UnorderedMap<u32, ExcType> excs_;
    Vec<u32> exc_order_;
    Vec<InitCall> inits_;
    Vec<u32> roots_;
    struct Section {
        u32 var;
        String name;
        u32 align;
    };
    Vec<Section> sections_;
    struct Bound {
        i32 var;
        String name;
        bool stop;
    };
    Vec<Bound> bounds_;
    StringSet open_sections_;
    u32 main_ = 0;
    UnorderedSet<u64> live_;
    u32 open_unit_ = ~0u;
    String open_[4];
    Vec<Pair<StringView, i32>> strings_;
    UnorderedMap<String, i32> string_at_;
    Vec<Inst*> insts_;
    Vec<Pair<Inst*, u64>> id_consts_;
    struct IdWord {
        i32 global;
        u32 off;
        u64 key;
    };
    Vec<IdWord> id_words_;
    struct ClassWord {
        i32 global;
        u32 off;
        u32 var;
    };
    Vec<ClassWord> class_words_;
    Vec<Inst*> weak_calls_;
    UnorderedSet<i32> weak_vars_;
    Vec<Pair<String, u32>> bad_vars_;
};

}

String write_units(Program& prog, Module& mod, UnitWriteStats& stats) { return Writer(prog, mod).run(stats); }

Merged merge_units(const Vec<String>& files, const MergeOptions& opts) {
    Merged out;
    Merger(files, opts, out).run();
    return out;
}

}
