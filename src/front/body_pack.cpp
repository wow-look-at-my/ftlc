
#include "front/body_pack.h"
#include "support/coldstore.h"
#if defined(__linux__)
#include <sys/mman.h>
#endif

namespace Ftl {
namespace {

constexpr u8 null_node = 0xFE, seen_node = 0xFF;
enum ExprBits : u8 { EFlags = 1, EValue = 2, EA = 4, EB = 8, EThird = 16, EVar = 32, ESameType = 64, ELoc = 128 };
enum StmtBits : u16 { SDefault = 1, SLikely = 2, SUnroll = 4, SExpr = 8, SInit = 16, SBody = 32, SUnion = 64, SItems = 128, SLoc = 256 };
enum class Union : u8 { Stmt, Expr, Var, Number, None };
Union union_of(StmtKind k) {
    switch (k) {
        case StmtKind::If: return Union::Stmt;
        case StmtKind::For: case StmtKind::Try: return Union::Expr;
        case StmtKind::Decl: case StmtKind::Expr: return Union::Var;
        case StmtKind::Case: case StmtKind::Goto: case StmtKind::Label: return Union::Number;
        default: return Union::None;
    }
}

class Packer {
   public:
    // False: the body holds something that the packed form does not have.
    bool run(const Stmt* s) {
        begin();
        stmt(s);
        return ok_;
    }
    bool run(const Expr* e) {
        begin();
        expr(e);
        return ok_;
    }
    [[nodiscard]] const Vec<u8>& bytes() const { return out_; }
    // Every node and every list object of the last run.
    [[nodiscard]] const Vec<const void*>& objects() const { return objects_; }

   private:
    void begin() {
        out_.clear(), objects_.clear();
        if (++round_ == 0 || slots_.empty()) slots_.assign(max<usize>(slots_.size(), 1024), {}), round_ = 1;
        used_ = nodes_ = pointers_ = 0;
        loc_ = {}, type_ = nullptr, last_ = 0, ok_ = true;
    }
    void num(u64 v) {
        for (; v >= 0x80; v >>= 7) out_.push_back(u8(v) | 0x80);
        out_.push_back(u8(v));
    }
    void snum(i64 v) { num(u64(v) << 1 ^ u64(v >> 63)); }
    u32 find(const void* p, u32 fresh) {
        if (used_ * 2 >= slots_.size()) grow();
        for (usize k = usize(uptr(p) >> 3) * 0x9E3779B97F4A7C15ull >> 20;; ++k) {
            Slot& s = slots_[k & (slots_.size() - 1)];
            if (s.round != round_) {
                s = {p, fresh, round_};
                ++used_;
                return ~0u;
            }
            if (s.p == p) return s.n;
        }
    }
    void grow() {
        Vec<Slot> old = std::exchange(slots_, Vec<Slot>(slots_.size() * 2));
        used_ = 0;
        for (const Slot& s : old)
            if (s.round == round_) find(s.p, s.n);
    }
    bool node(const void* p) {
        if (!p) return out_.push_back(null_node), false;
        if (u32 n = find(p, nodes_); n != ~0u) return out_.push_back(seen_node), num(n), false;
        ++nodes_;
        objects_.push_back(p);
        if (stack_low()) return out_.push_back(null_node), ok_ = false;
        return true;
    }
    void pointer(const void* p) {
        if (u32 n = find(p, pointers_); n != ~0u) return num(n + 1);
        ++pointers_;
        num(0);
        if (uptr(p) & 7) ok_ = false;
        snum(i64(uptr(p) - last_) >> 3);
        last_ = uptr(p);
    }
    void place(SrcLoc at) {
        snum(i64(at.line) - i64(loc_.line)), snum(i64(at.col) - i64(loc_.col));
        loc_ = at;
    }
    bool moved(SrcLoc at) const { return at.line != loc_.line || at.col != loc_.col; }

    void expr(const Expr* e) {
        if (!node(e)) return;
        u8 flags = u8(e->xvalue | e->lv_comma << 1 | e->in_union << 2 | e->moved << 3 | e->vec_elem << 4);
        bool args = Expr::has_args(e->kind);
        if (e->c && !args && e->kind != ExprKind::Cond && e->kind != ExprKind::StmtExpr) ok_ = false;
        u8 bits = u8((flags || e->bit_width || e->bit_offset ? EFlags : 0) | (e->ival ? EValue : 0) | (e->a ? EA : 0)
                     | (e->b ? EB : 0) | (e->c ? EThird : 0) | (e->var ? EVar : 0) | (e->ty == type_ ? ESameType : 0)
                     | (moved(e->loc) ? ELoc : 0));
        out_.push_back(u8(e->kind)), out_.push_back(bits);
        if (bits & EFlags) out_.push_back(flags), out_.push_back(e->bit_width), out_.push_back(e->bit_offset);
        if (bits & ELoc) place(e->loc);
        if (!(bits & ESameType)) {
            type_ = e->ty;
            num(e->ty ? 1 : 0);
            if (e->ty) pointer(e->ty);
        }
        if (bits & EValue) snum(e->ival);
        if (bits & EVar) pointer(e->var);
        if (bits & EA) expr(e->a);
        if (bits & EB) expr(e->b);
        if (!(bits & EThird)) return;
        if (args) {
            objects_.push_back(e->list);
            num(e->list->size());
            for (const Expr* x : *e->list) expr(x);
        } else if (e->kind == ExprKind::StmtExpr) stmt(e->stmt);
        else expr(e->c);
    }

    void stmt(const Stmt* s) {
        if (!node(s)) return;
        Union u = union_of(s->kind);
        // A statement that became empty can still hold its old parts.
        bool part = s->case_value && s->kind != StmtKind::Empty;
        if ((u == Union::None && part) || (s->items && !Stmt::has_list(s->kind))) ok_ = false;
        u16 bits = u16((s->is_default ? SDefault : 0) | (s->likely ? SLikely : 0) | (s->unroll ? SUnroll : 0)
                       | (s->expr ? SExpr : 0) | (s->init ? SInit : 0) | (s->body ? SBody : 0)
                       | (part ? SUnion : 0) | (s->items ? SItems : 0) | (moved(s->loc) ? SLoc : 0));
        out_.push_back(u8(s->kind)), num(bits);
        if (bits & SLikely) out_.push_back(u8(s->likely));
        if (bits & SUnroll) out_.push_back(s->unroll);
        if (bits & SLoc) place(s->loc);
        if (bits & SExpr) expr(s->expr);
        if (bits & SInit) stmt(s->init);
        if (bits & SBody) stmt(s->body);
        if (bits & SUnion) switch (u) {
            case Union::Stmt: stmt(s->els); break;
            case Union::Expr: expr(s->step); break;
            case Union::Var: pointer(s->var); break;
            default: snum(s->case_value);
        }
        if (!(bits & SItems)) return;
        objects_.push_back(s->items);
        num(s->items->size());
        for (const Stmt* x : *s->items) stmt(x);
    }

    struct Slot {
        const void* p = nullptr;
        u32 n = 0, round = 0;
    };
    Vec<Slot> slots_;
    Vec<u8> out_;
    Vec<const void*> objects_;
    u32 round_ = 0, nodes_ = 0, pointers_ = 0;
    usize used_ = 0;
    SrcLoc loc_;
    const Type* type_ = nullptr;
    uptr last_ = 0;
    bool ok_ = true;
};

class Unpacker {
   public:
    Unpacker(const u8* p, AstArena& to) : p_(p), to_(to) {}
    Stmt* stmt() {
        u8 k = *p_++;
        if (k == null_node) return nullptr;
        if (k == seen_node) return static_cast<Stmt*>(nodes_[num()]);
        Stmt* s = make<Stmt>();
        nodes_.push_back(s);
        s->kind = StmtKind(k);
        u16 bits = u16(num());
        s->is_default = bits & SDefault;
        if (bits & SLikely) s->likely = i8(*p_++);
        if (bits & SUnroll) s->unroll = *p_++;
        if (bits & SLoc) place();
        s->loc = loc_;
        if (bits & SExpr) s->expr = expr();
        if (bits & SInit) s->init = stmt();
        if (bits & SBody) s->body = stmt();
        if (bits & SUnion) switch (union_of(s->kind)) {
            case Union::Stmt: s->els = stmt(); break;
            case Union::Expr: s->step = expr(); break;
            case Union::Var: s->var = static_cast<Var*>(pointer()); break;
            default: s->case_value = snum();
        }
        if (bits & SItems) {
            s->items = list<Stmt*>();
            for (Stmt*& x : *s->items) x = stmt();
        }
        return s;
    }

   private:
    u64 num() {
        u64 v = 0;
        for (int at = 0;; at += 7) {
            u8 b = *p_++;
            v |= u64(b & 0x7F) << at;
            if (b < 0x80) return v;
        }
    }
    i64 snum() {
        u64 v = num();
        return i64(v >> 1 ^ (0 - (v & 1)));
    }
    void* pointer() {
        if (u64 n = num()) return pointers_[n - 1];
        last_ += uptr(snum()) << 3;
        pointers_.push_back(reinterpret_cast<void*>(last_));
        return pointers_.back();
    }
    void place() { loc_.line = u32(i64(loc_.line) + snum()), loc_.col = u32(i64(loc_.col) + snum()); }
    template <class T> T* make() { return new (to_.alloc(sizeof(T), alignof(T))) T(); }
    template <class T> Vec<T>* list() {
        auto* v = make<Vec<T>>();
        to_.lists.push_back(v);
        v->resize(num());
        return v;
    }
    Expr* expr() {
        u8 k = *p_++;
        if (k == null_node) return nullptr;
        if (k == seen_node) return static_cast<Expr*>(nodes_[num()]);
        Expr* e = make<Expr>();
        nodes_.push_back(e);
        e->kind = ExprKind(k);
        u8 bits = *p_++;
        if (bits & EFlags) {
            u8 f = *p_++;
            e->xvalue = f & 1, e->lv_comma = f & 2, e->in_union = f & 4, e->moved = f & 8, e->vec_elem = f & 16;
            e->bit_width = *p_++, e->bit_offset = *p_++;
        }
        if (bits & ELoc) place();
        e->loc = loc_;
        if (!(bits & ESameType)) type_ = num() ? static_cast<Type*>(pointer()) : nullptr;
        e->ty = type_;
        if (bits & EValue) e->ival = snum();
        if (bits & EVar) e->var = static_cast<Var*>(pointer());
        if (bits & EA) e->a = expr();
        if (bits & EB) e->b = expr();
        if (!(bits & EThird)) return e;
        if (Expr::has_args(e->kind)) {
            e->list = list<Expr*>();
            for (Expr*& x : *e->list) x = expr();
        } else if (e->kind == ExprKind::StmtExpr) e->stmt = stmt();
        else e->c = expr();
        return e;
    }

    const u8* p_;
    AstArena& to_;
    Vec<void*> nodes_, pointers_;
    SrcLoc loc_;
    Type* type_ = nullptr;
    uptr last_ = 0;
};

Vec<FuncBody*> made_bodies;
constinit Arena packed_bodies(Arena::Nodes);

Func* owner_of(FuncBody* b) { return reinterpret_cast<Func*>(reinterpret_cast<char*>(b) - offsetof(Func, body)); }

constexpr usize page = 4096;
// The pages of the body arena that a node with a longer life uses.
class LivePages {
   public:
    LivePages() {
        for (auto [m, n] : body_ast.chunks) chunks_.push_back({uptr(m), uptr(m) + n});
        std::sort(chunks_.begin(), chunks_.end());
        usize pages = 0;
        for (const Pair<uptr, uptr>& c : chunks_) first_.push_back(pages), pages += (c.second - c.first) / page + 2;
        live_.assign(pages, 0);
    }
    void keep(const Vec<const void*>& objects) {
        for (const void* p : objects)
            if (u8* at = flag(uptr(p))) at[0] = 1, at[(uptr(p) % page + sizeof(Expr) - 1) / page] = 1;
    }
    [[nodiscard]] u8* flag(uptr p) {
        usize k = usize(std::upper_bound(chunks_.begin(), chunks_.end(), Pair<uptr, uptr>{p, ~uptr{0}}) - chunks_.begin());
        if (k == 0 || p >= chunks_[k - 1].second) return nullptr;
        return &live_[first_[k - 1] + (p / page - chunks_[k - 1].first / page)];
    }

   private:
    Vec<Pair<uptr, uptr>> chunks_;
    Vec<usize> first_;
    Vec<u8> live_;
};

void drop_pages(uptr at, usize bytes) {
    void* p = reinterpret_cast<void*>(at);
    // A stale pointer into a body reads this pattern in the self-check mode.
    if (debug_env().verify_memo) [[unlikely]] {
        std::memset(p, 0xDB, bytes);
        return;
    }
#if defined(__linux__)
    madvise(p, bytes, MADV_DONTNEED);
#endif
}

// Without 'all' some live nodes are unknown, and every page stays.
void free_body_arena(LivePages& live, bool all) {
    auto is_live = [&](const void* p) {
        const u8* f = live.flag(uptr(p));
        return !all || f[0] || f[(uptr(p) % page + sizeof(Vec<Expr*>) - 1) / page];
    };
    for (void* v : body_ast.lists) {
        if (is_live(v)) ast_arena.lists.push_back(v);
        else static_cast<Vec<Expr*>*>(v)->~Vec<Expr*>();
    }
    // No later allocation gets the address of a dead node: tables of the front end can still have it as a key.
    for (auto [m, n] : body_ast.chunks) {
        bool any = false;
        for (uptr at = uptr(m), end = uptr(m) + n / page * page; at < end;) {
            uptr from = at;
            while (at < end && all && !*live.flag(at)) at += page;
            if (at > from && n == arena_chunk_size) drop_pages(from, at - from);
            while (at < end && (!all || *live.flag(at))) at += page, any = true;
        }
        ast_arena.chunks.push_back({m, n});
        if (any && n == arena_chunk_size) Cold::add(m, Cold::Phase::Front);
    }
    body_ast.chunks.clear(), body_ast.lists.clear();
    body_ast.cur = body_ast.end = 0;
}
}

void begin_bodies(bool on) {
    body_packing = on, ast_at = &ast_arena;
    Types::share(on);
    made_bodies.clear();
    packed_bodies.forget();
}

void note_body(FuncBody* b) { made_bodies.push_back(b); }

void FuncBody::unpack() const {
    Stmt* s = Unpacker(reinterpret_cast<const u8*>(v_ & ~uptr{1}), body_ast).stmt();
    auto* self = const_cast<FuncBody*>(this);
    self->v_ = uptr(s);
    note_body(self);
}

void pack_unit_bodies(const BodyKeep& keep) {
    static Packer pk, again;
    LivePages live;
    bool all = true;
    UnorderedSet<const void*> kept;
    auto keep_run = [&](bool ok) {
        all &= ok;
        live.keep(pk.objects());
    };
    for (const Expr* e : keep.exprs) keep_run(pk.run(e)), kept.insert(pk.objects().begin(), pk.objects().end());
    for (const Stmt* s : keep.stmts) keep_run(pk.run(s)), kept.insert(pk.objects().begin(), pk.objects().end());
    Vec<FuncBody*> made = std::exchange(made_bodies, {});
    for (FuncBody* b : made) {
        if (!*b || b->packed()) continue;
        const Func* f = owner_of(b);
        bool ok = pk.run(b->nodes());
        if (!ok || f->runtime || f->dispatcher || f->fp_thunk
            || (!kept.empty() && any_of(pk.objects(), [&](const void* p) { return kept.contains(p); }))) {
            keep_run(ok);
            continue;
        }
        const Vec<u8>& bytes = pk.bytes();
        auto* at = static_cast<u8*>(packed_bodies.alloc(bytes.size(), 2));
        std::memcpy(at, bytes.data(), bytes.size());
        b->set_packed(at);
        if (debug_env().verify_memo)
            if (BodyView copy(*b); !again.run(copy.get()) || again.bytes() != bytes) fatal("internal error: a packed body changed");
    }
    free_body_arena(live, all);
    ast_at = &body_ast;
}

BodyView::BodyView(const FuncBody& b) : body_(b.packed() ? nullptr : b.nodes()) {
    if (!b.packed()) return;
    Vec<AstArena*>& spare = spare_containers<AstArena*>();
    own_ = spare.empty() ? new AstArena : take_back(spare);
    body_ = Unpacker(b.bytes(), *own_).stmt();
}

BodyView::~BodyView() {
    if (!own_) return;
    for (void* v : own_->lists) static_cast<Vec<Expr*>*>(v)->~Vec<Expr*>();
    own_->lists.clear();
    // The first chunk stays for the next view of this thread.
    while (own_->chunks.size() > 1) {
        auto [m, n] = take_back(own_->chunks);
        release_arena_chunk(m, n);
    }
    own_->cur = own_->chunks.empty() ? 0 : reinterpret_cast<usize>(own_->chunks[0].first);
    own_->end = own_->chunks.empty() ? 0 : own_->cur + own_->chunks[0].second;
    spare_containers<AstArena*>().push_back(own_);
}

}
