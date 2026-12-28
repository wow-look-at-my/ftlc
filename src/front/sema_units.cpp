// MIT License, see LICENSE. Copyright (c) Rysana, Inc.




// sema_units.cpp holds Ftl.

#include "front/parser_impl.h"

// A batched link compiles the units in child processes. A child does not see the whole program, so it makes no table of
// the whole program. It gives each entity a name that is the same in every child, and it records the facts that the
// tables need. The parent process (ir/units.cpp) builds the tables from the facts of all children.
namespace Ftl {
namespace {

static bool unit_local_text(StringView k) {
    for (const char* mark : {"@!", "(anonymous", "(tu", "__lambda"})
        if (k.find(mark) != StringView::npos) return true;
    return false;
}

// A name with a local type is a name of this unit only.
static String unit_salted(const String& k) { return unit_local_text(k) ? k + "\n" + parse_setup.unit_salt : k; }

StringView Parser::instance_key(const Func* f) {
    if (!instance_keys_.contains(f))
        for (const auto& [k, i] : f->inst_of->func_inst)
            if (i) instance_keys_[i] = String(k);
    return instance_keys_[f];
}

// The name of a function in the whole program. It is empty for a function that belongs to its unit.
String Parser::unit_key(Func* f) {
    while (f->link) f = f->link;
    if (auto it = unit_names_.find(f); it != unit_names_.end()) return it->second;
    if (((f->attrs & FnAttr::Internal) && !f->runtime) || f->dispatch_of || f->fp_thunk || unit_made_.contains(f)) return {};
    StringView name = interner().name(f->name);
    bool plain = !f->cls && !f->inst_of;
    if (plain
        && (f->c_runtime || f->extern_c || f->c_linkage == 1 || (!f->runtime && !cxx()) || name == "main"
            || (f->runtime && !f->ns && runtime_func(name) == f)))
        return "C:" + String(f->extern_c ? name.substr(name.rfind(':') + 1) : name);
    if (!f->ty || f->ty->kind != TypeKind::Func) return {};
    if (f->cls && f->cls->is_struct() && f->cls->sd->is_closure) return {};
    if (f->inst_of && !f->inst_of->owner && !f->runtime)
        for (usize k = f->inst_of->pos; k < f->inst_of->pos + 8 && toks_[k].sym != f->inst_of->name && toks_[k].kind != Tok::LParen; ++k)
            if (toks_[k].kind == Tok::KwStatic) return {};
    String k = f->cls ? type_key(f->cls) + "::" : String();
    k += name;
    if (f->inst_of) {
        u64 shape = 0xcbf29ce484222325ull;
        for (char c : f->inst_of->sig_shape) shape = (shape ^ u8(c)) * 0x100000001b3ull;
        k += "<", k += instance_key(f), k += ">#", k += std::to_string(shape);
    }
    k += ' ', k += type_key(f->ty);
    if (f->const_method) k += " const";
    if (f->vol_method) k += " volatile";
    if (f->ref_qual) k += f->ref_qual == 1 ? " &" : " &&";
    if (f->is_static) k += " static";
    if (f->is_ctor) k += " ctor";
    return unit_local_text(k) ? String() : k;
}

String Parser::unit_key(const Var* v) {
    while (v->alias) v = v->alias;
    auto it = unit_var_names_.find(v);
    return it != unit_var_names_.end() ? it->second.key : String();
}

void Parser::name_unit_var(const Var* v, String key, UnitBind bind) {
    if (partial_ && !unit_local_text(key)) unit_var_names_[v] = {std::move(key), bind};
}

UnitBind Parser::unit_bind(const Func* f) const {
    if (f->attrs & FnAttr::Weak) return UnitBind::Weak;
    if (f->user_def) return UnitBind::Strong;
    if (f->runtime || f->declared_inline || f->in_class || f->tmpl_inst || f->implicit || f->defaulted || f->constexpr_kind >= 2
        || f->inline_out_of_class || f->inst_of || f->spec_declared || unit_inline_.contains(f) || unit_names_.contains(const_cast<Func*>(f)))
        return UnitBind::Weak;
    for (const Type* c = f->cls; c && c->is_struct(); c = c->sd->outer)
        if (c->sd->tmpl || c->sd->local_class) return UnitBind::Weak;
    return UnitBind::Strong;
}

// Only the parent knows the value of a class id or an exception id. The child reads it from a constant.
Var* Parser::unit_id_var(const String& key, i64 low) {
    Var*& v = unit_id_vars_[key];
    if (!v) {
        v = new_global("__ftl_id<" + key + ">", int_type);
        std::memcpy(v->data.data(), &low, usize(int_type->size));
        v->has_init = v->ro_image = v->unit_id = v->referenced = true;
        v->const_value = low;
        unit_var_names_[v] = {unit_salted(key), UnitBind::Weak};
    }
    return v;
}
Var* Parser::unit_exc_var(int id) { return unit_id_var("exc:" + type_key(exc_types_[usize(id) - 1]), id); }
Expr* Parser::exc_id_lit(int id, SrcLoc loc) {
    return partial_ ? var_node(unit_exc_var(id), int_type, loc) : int_lit(id, int_type, loc);
}
Var* Parser::unit_class_var(Type* cls, i32 id) {
    String k = "class:" + type_key(Types::unqual(cls));
    for (const SubId& s : sub_ids_)
        if (s.id == id) k += "+" + std::to_string(s.word);
    return unit_id_var(k, id);
}
Expr* Parser::class_id_lit(Type* cls, i32 id) {
    return partial_ ? var_node(unit_class_var(cls, id), int_type, SrcLoc{}) : int_lit(id, int_type);
}

UnitFacts::Open& Parser::unit_open(Func* f, i32 sel, i32 load_off) {
    for (UnitFacts::Open& o : prog_.unit->opens)
        if (o.fn == f) return o;
    UnitFacts::Open& o = prog_.unit->opens.emplace_back();
    o.fn = f, o.sel = sel, o.load_off = load_off;
    return o;
}
UnitFacts::Arm& Parser::unit_arm(String group, Var* id, Func* target) {
    UnitFacts::Arm& a = prog_.unit->arms.emplace_back();
    a.group = std::move(group), a.id = id, a.target = target;
    if (target) use(target);
    return a;
}

// A function with the parameters of an open function. It does the work of one arm.
Func* Parser::unit_thunk(const Func* d, StringView name) {
    Func* t = node_arena().make<Func>();
    t->name = interner().intern(String(name) + ".arm" + std::to_string(unit_thunks_++));
    t->ty = d->ty;
    t->hidden = d->hidden;
    t->va = nullptr;
    for (Var* p : d->params) {
        t->params.push_back(new_var(p->name, p->ty));
        t->locals.push_back(t->params.back());
        if (p == d->va) t->va = t->params.back();
    }
    prog_.funcs.push_back(t);
    unit_made_.insert(t);
    return t;
}

// The unit that defines the first virtual function that is not inline owns the class. Any unit owns another class.
bool Parser::unit_owns_class(Type* c) {
    const StructDef* sd = c->sd;
    bool inst = false;
    for (const StructDef* x = sd; x; x = x->outer && x->outer->is_struct() ? x->outer->sd : nullptr)
        inst |= x->tmpl != nullptr || x->local_class;
    if (!inst && !unit_local_text(type_key(c)))
        for (Func* m : sd->methods.all())
            if (m->is_virtual && !m->is_pure && !m->implicit && !m->defaulted && !m->declared_inline && !m->in_class
                && !m->inline_out_of_class && !unit_inline_.contains(m) && m->constexpr_kind < 2 && !m->runtime)
                return m->body != nullptr;
    return sd->has_objects;
}

Vec<i32> Parser::unit_ids_of(const Type* c) const {
    Vec<i32> ids{c->sd->class_id};
    for (const SubId& sub : sub_ids_)
        if (sub.cls->sd == c->sd) ids.push_back(sub.id);
    return ids;
}

bool Parser::unit_downcast(Type* c, Type* from, Type* target, u32* ot) {
    if (c->sd != target->sd && !is_base_of(target, c, ot)) return false;
    bool down = from->sd != target->sd && is_base_of(from, target, nullptr);
    if (c->sd != target->sd && (base_subobjects(target, c) != 1 || (!down && !public_base(target, c)))) return false;
    return c->sd == from->sd || public_base(from, down ? target : c);
}

String Parser::unit_dispatch_group(Func* f) {
    String k = unit_key(f);
    if (k.empty()) k = "@!" + std::to_string(reinterpret_cast<uptr>(f));
    return "virtual:" + k;
}

bool Parser::unit_class_facts() {
    bool any = false;
    const Entry* te = std_entry(interner().intern("type_info"));
    bool typeids = te && te->kind == EntryKind::Type && static_cast<Type*>(te->p)->sd->complete;
    for (usize i = 0; i < poly_classes_.size(); ++i) {
        Type* c = poly_classes_[i];
        if (unit_classes_done_.contains(c->sd) || !unit_owns_class(c)) continue;
        unit_classes_done_.insert(c->sd);
        any = true;
        bool repeat = c->sd->poly_repeat;
        prog_.unit->classes.push_back(unit_class_var(c, c->sd->class_id));
        for (auto [b, at] : poly_subobjects(c)) {
            Var* own = unit_class_var(c, repeat ? word_class_id(c, at + b->sd->cid_offset) : c->sd->class_id);
            Vec<Func*> fns;
            for (Func* m : b->sd->methods.all())
                if (m->is_virtual) fns.push_back(m);
            for (Func* f : fns) {
                u32 io = 0;
                Func* impl;
                if (repeat) impl = subobject_overrider(c, at, f, &io);
                else if (impl = final_overrider(c, f); c->sd != impl->cls->sd) is_base_of(impl->cls, c, &io);
                if (impl->is_pure) continue;
                Func* d = dispatcher_of(f);
                Func* to = impl;
                TypeKind rk = f->ty->base->kind;
                bool other_ret = (rk == TypeKind::Ptr || rk == TypeKind::Ref) && f->ty->base != impl->ty->base;
                if (io != at || other_ret || !c->sd->vbases.empty()) {
                    to = unit_thunk(d, interner().name(impl->name));
                    Override in_t(fn_, to);
                    to->body = block_of({dispatch_call(f, to, impl, c, at, io)}, f->loc);
                }
                unit_arm(unit_dispatch_group(f), own, to);
            }
            for (auto [t, ot] : poly_subobjects(c)) {
                u32 o = 0;
                if (repeat ? !subobject_downcast(c, b, at, t, &o) : !unit_downcast(c, b, t, &o)) continue;
                unit_arm("dcoff:" + type_key(b) + "|" + type_key(t), own).value = i64(o) - i64(at);
            }
            if (at) unit_arm("dcoff:" + type_key(b) + "|", own).value = -i64(at);
            if (b->size != c->size) unit_arm("dsize:" + type_key(b), own).value = c->size;
            unit_delete_facts(c, b, own);
        }
        if (typeids)
            for (i32 v : unit_ids_of(c)) unit_arm("typeid", unit_class_var(c, v)).global = typeid_object(c, SrcLoc{})->var;
    }
    return any;
}

// The arms of a delete through a base: a destroying delete, or an operator delete of the derived class.
void Parser::unit_delete_facts(Type* c, Type* t, Var* id) {
    static const u32 sym = interner().intern("operator delete");
    SrcLoc loc{};
    Type* tag = nullptr;
    Func* dd = destroying_delete_of(c, &tag);
    Vec<Type*> ps{int_type, ptr(void_type)};
    if (!dd) {
        if (c->sd == t->sd) return;
        Vec<Func*> mt, mc;
        collect_methods(t, sym, mt);
        collect_methods(c, sym, mc);
        bool over_aligned = c->align > 16 && c->align > t->align;
        if (!over_aligned && (mc.empty() || mc == mt)) return;
        if (mc.size() > 1 && c->sd->bases.size() > 1 && ambiguous_method(c, sym, mc).first) return;
        ps.push_back(ulong_type);
    }
    Func* f = class_id_func("__ftl_delete.arm" + std::to_string(unit_thunks_++), int_type, ps);
    Override in_f(fn_, f);
    f->locals = f->params;
    Expr* e;
    if (dd) {
        Type* want = dd->ty->params[0];
        Type* wb = want->is_ptr() && want->base->is_struct() && want->base->sd != c->sd ? want->base : nullptr;
        Expr* obj = cast(var_node(f->params[1], f->params[1]->ty, loc), ptr(c));
        if (wb) obj = upcast(obj, wb);
        e = destroying_call(dd, tag, c, obj, loc);
    } else {
        Expr* top = var_node(f->params[1], f->params[1]->ty, loc);
        e = class_release(c, top, var_node(f->params[2], ulong_type, loc), false, false, loc);
    }
    f->body = block_of({expr_stmt(cast(e, void_type), loc), return_of(int_lit(1, int_type, loc), loc)}, loc);
    unit_arm((dd ? "ddel:" : "mdel:") + type_key(t), id, f);
}

// The functions that select by class. The child gives them the answer for a class that it does not know.
void Parser::unit_polymorphism() {
    SrcLoc loc{};
    while (unit_class_facts()) {}
    auto open = [&](Func* f, const String& group, Expr* r) {
        if (f->body) return;
        f->locals = f->params;
        f->body = block_of({return_of(r, loc)}, loc);
        unit_open(f, 0).groups.push_back(group);
        if (!unit_local_text(group)) unit_names_[f] = "open:" + group;
    };
    for (const DynamicCastOffset& d : dynamic_cast_offsets_)
        open(d.f, "dcoff:" + type_key(d.from) + "|" + (d.target ? type_key(d.target) : String()),
             int_lit(d.target ? LONG_MIN : 0, long_type, loc));
    for (auto& [t, f] : ddel_funcs_) open(f, "ddel:" + type_key(t), int_lit(0, int_type, loc));
    for (auto& [t, f] : mdel_funcs_) open(f, "mdel:" + type_key(t), int_lit(0, int_type, loc));
    for (auto& [t, f] : dsize_funcs_) open(f, "dsize:" + type_key(t), int_lit(t->size, ulong_type, loc));
    if (dyn_typeid_) open(dyn_typeid_, "typeid", int_lit(0, dyn_typeid_->ty->base, loc));
    for (usize i = 0; i < dispatch_order_.size(); ++i) {
        Func *f = dispatch_order_[i], *d = dispatchers_[f];
        if (d->body) continue;
        build_dispatcher(f, d);
        String k = unit_dispatch_group(f);
        unit_open(d, f->hidden - 1, i32(f->cls->sd->cid_offset)).groups.push_back(k);
        if (!unit_local_text(k)) unit_names_[d] = std::move(k);
    }
}

// A pointer to a function reaches every function that takes and returns the same machine words. Two units can give one
// type two names, and a program can cast one pointer type to another.
static String unit_words(Type* ret, const Vec<Type*>& ps, usize from, bool variadic) {
    String k = "sig:";
    auto word = [&](const Type* t) {
        if (t->kind == TypeKind::Void) k += 'v';
        else if (t->kind == TypeKind::Ref || t->is_ptr() || t->mem_of) k += '8';
        else if (t->kind == TypeKind::Float) k += 'f';
        else if (t->kind == TypeKind::Double) k += 'd';
        else if (t->is_scalar() && t->size == 8) k += '8';
        else if (t->is_scalar() && t->size == 4) k += '4';
        else if (t->is_scalar() && t->size < 4) k += t->size == 1 ? (t->is_unsigned() ? 'B' : 'b') : (t->is_unsigned() ? 'H' : 'h');
        else k += '(', k += Types::str(t), k += ')';
    };
    if (ret->is_aggregate()) k += 'S';
    else word(ret);
    for (usize i = from; i < ps.size(); ++i) word(ps[i]);
    if (variadic) k += "...";
    return k;
}
String Parser::unit_sig(Type* fty) { return unit_words(fty->base, fty->params, 0, fty->variadic); }

void Parser::unit_callables() {
    if (callable_mgr_)
        if (UnitFacts::Open& o = unit_open(callable_mgr_, 0); o.groups.empty()) o.groups.push_back("callable");
    for (auto& [key, info] : fp_dispatchers_) {
        UnitFacts::Open& o = unit_open(info.fn, info.fn->fp_id);
        Type t = *info.fty;
        if (info.wrapper) t.fn_const = false, t.mref = 0;
        String sk = info.wrapper ? sig_key(&t) : info.sk.empty() ? sig_key(&t) : info.sk;
        o.groups = {unit_sig(&t)};
        if (info.wrapper) o.groups.push_back("wrap:" + wrap_key(info.fty));
        o.first = u32((info.fty->base->is_aggregate() ? 1 : 0) + (info.wrapper ? 3 : info.fn->fp_id > info.fn->hidden ? 0 : 1));
        o.sret = info.fty->base->is_aggregate();
        o.any_shape = info.noproto || (!info.wrapper && !info.fty->variadic && fp_open_.contains(sk));
        o.any_count = info.noproto;
        if (auto from = fp_cast_from_.find(String()); !info.wrapper && from != fp_cast_from_.end() && from->second.contains(sk))
            o.data = true;
        o.rank = u8(info.built_raw + 2 * (o.any_shape || o.data));
        o.bases.clear();
        Vec<Pair<String, i64>> steps{{sk, 0}};
        StringSet seen{sk};
        bool shifted = false;
        for (usize w = 0; w < steps.size(); ++w)
            if (auto mb = mfp_bases_.find(steps[w].first); mb != mfp_bases_.end())
                for (const MfpBase& b : mb->second) {
                    if (!seen.insert(b.base_sig).second) continue;
                    // The object of the derived class holds its base at an offset.
                    u32 off = 0;
                    bool down = !is_base_of(b.base, b.derived, &off) && is_base_of(b.derived, b.base, &off);
                    i64 total = steps[w].second + (down ? -i64(off) : i64(off));
                    steps.push_back({b.base_sig, total});
                    if (total) shifted = true;
                    o.bases.push_back({"exact:" + b.base_sig, total});
                }
        // Only a pointer to a member of a class with a base at an offset needs the exact type.
        String name = "fnptr:";
        if (shifted) o.groups = {"exact:" + sk}, name += "exact:" + key;
        else {
            o.bases.clear();
            name += info.wrapper ? key : (info.noproto ? "N:" : "P:") + o.groups[0];
        }
        if (!unit_local_text(name)) unit_names_[info.fn] = std::move(name);
    }
    for (int sse = 0; sse < 2; ++sse)
        if (Func* w = fp_wide_[sse]) {
            if (!w->body) {
                w->locals = w->params;
                w->body = block_of({return_of(cast(int_lit(0, int_type), w->ty->base), SrcLoc{})}, SrcLoc{});
            }
            UnitFacts::Open& o = unit_open(w, 0);
            o.groups = {"wide"}, o.wide = true, o.first = 1;
            unit_names_[w] = sse ? "open:wide_f" : "open:wide";
        }
}

// The arm of one callable object in std::function: the copy, the destruction, the address and the type.
Func* Parser::unit_callable_arm(Type* c, Func* d) {
    Func* t = unit_thunk(d, "__ftl_callable");
    Override in_t(fn_, t);
    t->body = block_of({return_of(callable_action(c, t), SrcLoc{})}, SrcLoc{});
    return t;
}

// The address-taken functions and the exception types, after the last body.
void Parser::unit_final_facts() {
    UnitFacts& u = *prog_.unit;
    unit_callables();
    UnorderedSet<const Func*> only(constraint_only_.begin(), constraint_only_.end());
    u.fn_ids.assign(func_by_id_.begin(), func_by_id_.end());
    UnorderedSet<const Func*> data(fp_data_fns_.begin(), fp_data_fns_.end()), wide(fp_wide_fns_.begin(), fp_wide_fns_.end());
    for (usize k = 0; k < func_by_id_.size(); ++k) {
        Func* f = func_by_id_[k];
        if (constraint_ids_.contains(f) || only.contains(f)) u.fn_ids[k] = nullptr;
    }
    StringSet told;
    for (auto& [sig, fs] : addr_taken_)
        for (Func* f : fs) {
            i64 id = func_ids_[f];
            if (!u.fn_ids[usize(id - first_func_id)]) continue;
            UnitFacts::Arm a;
            bool sret = f->ty->base->is_aggregate();
            a.group = unit_words(f->ty->base, f->ty->params, sret, f->ty->variadic);
            a.fn_id = id, a.target = f, a.by_signature = true;
            a.data = data.contains(f), a.method = f->cls && !f->is_static;
            if (told.insert(std::to_string(id)).second) {
                u.arms.push_back(a);
                if (wide.contains(f)) a.group = "wide", u.arms.push_back(a);
            }
            if (a.method) a.group = "exact:" + sig, u.arms.push_back(a);
        }
    for (usize a = 0; exc_active_ && a < exc_types_.size(); ++a) unit_exc_facts(exc_types_[a], int(a) + 1);
}

// What a handler for each other type does with a thrown object of this type.
void Parser::unit_exc_facts(Type* t, int id) {
    UnitFacts::Exc& x = prog_.unit->excs.emplace_back();
    x.id = unit_exc_var(id);
    x.pointer = t->is_ptr() && !t->nullp;
    x.null = t->is_ptr() && t->nullp;
    x.pointer |= t->mem_of != nullptr;
    auto add = [&](Type* c, i64 code) { x.caught.push_back({unit_salted("exc:" + type_key(c)), code}); };
    if (t->is_struct()) {
        auto walk = [&](auto& self, Type* c) -> void {
            for (const BaseSpec& b : c->sd->bases) {
                u32 off = 0;
                if (catchable_base(b.ty, t) && is_base_of(b.ty, t, &off)) add(Types::unqual(b.ty), i64(off) + 1);
                self(self, b.ty);
            }
        };
        if (t->sd) walk(walk, t);
        return;
    }
    if (!t->is_ptr() || t->nullp || t->mem_of) {
        if (t->mem_of)
            for (u8 q = 1; q < 4 && !t->is_ptr(); ++q)
                if (Type* b = t->base; !(b->cv & q)) add(member_ptr_type(t->mem_of, Types::qual(b, b->cv | q)), 1);
        if (t->mem_of && t->is_ptr() && t->base->nx) {
            Type* plain = node_arena().make<Type>(*t);
            Type* f = node_arena().make<Type>(*t->base);
            f->nx = false, plain->base = f;
            add(plain, 1);
        }
        return;
    }
    Type* b = t->base;
    if (b->kind == TypeKind::Func) {
        if (b->nx) {
            Type* f = node_arena().make<Type>(*b);
            f->nx = false;
            f->ptr_cache = nullptr;
            add(ptr(f), 1);
        }
        return;
    }
    u8 cv = (b->cv | t->pcv) & (Type::cv_const | Type::cv_volatile);
    auto levels = [&](Type* target, i64 code) {
        for (u8 q = 0; q < 4; ++q)
            if ((q & cv) == cv) add(ptr(Types::qual(Types::unqual(target), q)), code);
    };
    Type* bare = Types::unqual(b);
    levels(bare, 1);
    levels(void_type, 1);
    if (bare->is_ptr() && !bare->nullp && !bare->mem_of && bare->base->kind != TypeKind::Func) {
        // T** converts to T* const* and, with const at each level, to const T* const*.
        Type* in = bare->base;
        for (u8 q = in->cv; q < 4; ++q)
            if ((q & in->cv) == in->cv && q != in->cv)
                for (u8 o = Type::cv_const; o < 4; o = u8(o + 2))
                    if ((o & cv) == cv) add(ptr(Types::qual(ptr(Types::qual(Types::unqual(in), q)), o)), 1);
    }
    if (bare->is_struct() && bare->sd) {
        auto walk = [&](auto& self, Type* c) -> void {
            for (const BaseSpec& s : c->sd->bases) {
                u32 off = 0;
                if (catchable_base(s.ty, bare) && is_base_of(s.ty, bare, &off)) {
                    i64 code = i64(off) + 1;
                    for (const VBase& v : bare->sd->vbases)
                        if (v.ty->sd == s.ty->sd) code = -1 - i64(v.ptr_offset);
                    levels(s.ty, code);
                }
                self(self, s.ty);
            }
        };
        walk(walk, bare);
    }
}

// The parts of the exception support that need every exception type.
void Parser::unit_exceptions() {
    SrcLoc loc{};
    unit_names_[exc_isa_] = "open:isa";
    unit_names_[throw_point_] = "open:throw";
    unit_names_[exc_end_] = "open:exc_end";
    unit_names_[exc_free_] = "open:exc_free";
    for (Var* v : {exc_active_, exc_obj_, exc_type_, exc_hobj_, exc_htype_, exc_parked_})
        name_unit_var(v, "C:" + String(interner().name(v->name)), UnitBind::Weak);
    exc_isa_->locals = exc_isa_->params;
    exc_isa_->body = block_of({return_of(int_lit(0, int_type, loc), loc)}, loc);
    unit_open(exc_isa_, 0).groups = {"isa"};
    unit_open(exc_free_, 1).groups = {"exc_free"};
}

void Parser::unit_exc_arms() {
    SrcLoc loc{};
    const Entry* te = std_entry(interner().intern("type_info"));
    bool typeids = te && te->kind == EntryKind::Type && static_cast<Type*>(te->p)->sd->complete;
    const Entry* we = hook_entry(HookId::lib_exc_what);
    Type* xt = we && we->kind == EntryKind::Func ? static_cast<Func*>(we->p)->ty->params[0]->base : nullptr;
    for (usize a = unit_exc_done_; a < exc_types_.size(); ++a) {
        Type* t = exc_types_[a];
        Var* id = unit_exc_var(int(a) + 1);
        if (typeids) unit_arm("exc_ti", id).global = typeid_object(t, loc)->var;
        if (exc_current_) {
            Func* f = unit_thunk(exc_current_, "__ftl_exc_current");
            Override in_f(fn_, f);
            Override no_check(no_exc_check_, true);
            Stmt* b = mk_stmt(StmtKind::Block, loc);
            if (u32 off = 0; xt && t->is_struct() && (t->sd == xt->sd || is_base_of(xt, t, &off))) {
                Expr* at = cast(bin(ExprKind::Add, long_type, cast(var_ref(exc_obj_, loc), long_type), int_lit(off, long_type)), ptr(xt));
                b->list().push_back(expr_stmt(assign(deref(var_ref(f->params[1], loc), loc), lib_call(HookId::lib_exc_what, {at}, loc)), loc));
            }
            b->list().push_back(return_of(cast(decay(str_literal(exc_type_name(t), loc)), f->ty->base), loc));
            f->body = b;
            unit_arm("exc_current", id, f);
        }
        u32 hs = exc_header_size(t);
        bool runs = t->is_owning() || (t->is_struct() && full_dtor(t));
        if (!runs && hs == 16) continue;
        Func* f = unit_thunk(exc_free_, "__ftl_exc_free");
        Override in_f(fn_, f);
        Override no_check(no_exc_check_, true);
        Stmt* b = mk_stmt(StmtKind::Block, loc);
        if (runs) b->list().push_back(expr_stmt(destroy_any(deref(cast(var_ref(f->params[0], loc), ptr(t)), loc)), loc));
        Expr* start = bin(ExprKind::Sub, long_type, var_ref(f->params[0], loc), int_lit(hs, long_type));
        b->list().push_back(expr_stmt(rt_call("free", {cast(start, ptr(void_type))}, loc), loc));
        f->body = b;
        unit_arm("exc_free", id, f);
    }
    unit_exc_done_ = exc_types_.size();
}

// std::current_exception and std::terminate ask for the type and the name of the exception.
void Parser::unit_exc_current() {
    SrcLoc loc{};
    auto selects = [&](const char* name, Type* ret, const Vec<Type*>& ps, const char* group) {
        Func* s = class_id_func(name, ret, ps);
        s->locals = s->params;
        s->body = block_of({return_of(cast(int_lit(0, long_type, loc), ret), loc)}, loc);
        unit_open(s, 0).groups = {group};
        unit_names_[s] = String("open:") + group;
        return s;
    };
    if (const Entry* te = std_entry(interner().intern("__ftl_exc_type_info")); exc_active_ && te && te->kind == EntryKind::Func)
        if (Func* f = static_cast<Func*>(te->p); !f->body) {
            Func* s = selects("__ftl_exc_ti", f->ty->base, {int_type}, "exc_ti");
            Override in_f(fn_, f);
            Expr* any = bin(ExprKind::Ne, int_type, cast(var_ref(exc_hobj_, loc), long_type), int_lit(0, long_type));
            f->body = block_of({return_of(cond_of({f->ty->base, any, call(s, {var_ref(exc_htype_, loc)}, loc),
                                                   cast(int_lit(0, long_type, loc), f->ty->base)}, loc), loc)}, loc);
        }
    const Entry* ce = hook_entry(HookId::lib_exc_current);
    if (Func* f = exc_active_ && ce && ce->kind == EntryKind::Func ? static_cast<Func*>(ce->p) : nullptr;
        f && !f->body && f->ty->params.size() == 1) {
        if (f->params.empty()) f->params.push_back(new_var(0, f->ty->params[0])), f->locals = f->params;
        exc_current_ = selects("__ftl_exc_current", f->ty->base, {int_type, f->ty->params[0]}, "exc_current");
        Override in_f(fn_, f);
        Override no_check(no_exc_check_, true);
        Expr* any = bin(ExprKind::Ne, int_type, cast(var_ref(exc_obj_, loc), long_type), int_lit(0, long_type));
        Expr* name = call(exc_current_, {var_ref(exc_type_, loc), var_ref(f->params[0], loc)}, loc);
        f->body = block_of({return_of(cond_of({f->ty->base, any, name, cast(int_lit(0, long_type, loc), f->ty->base)}, loc), loc)}, loc);
    }
    if (exc_active_) unit_exc_arms();
    drain_lazy();
}

void Parser::name_global(Var* g, u32 name, u32 ns, bool is_extern, bool weak) {
    if (!partial_) return;
    if (is_extern && unit_var_names_.contains(g)) return;
    String k = ns ? String() : "C:";
    if (extern_c_vars_.contains(name) && extern_c_vars_[name] == ns) k = "C:";
    if (k.empty()) k = "V:", ns_prefix_to(ns, k);
    k += interner().name(name);
    name_unit_var(g, std::move(k), is_extern ? UnitBind::Tentative : weak ? UnitBind::Weak : UnitBind::Strong);
}

void Parser::unit_init_span(const Func* f, usize from, const Var* g) {
    if (!partial_ || !f || !f->body) return;
    const Vec<Stmt*>& l = f->body->clist();
    for (usize k = from; k < l.size(); ++k) unit_init_of_.push_back({l[k], g});
}

// At the exit, the runtime runs the destructors of the static objects in the reverse order of their construction.
Expr* Parser::unit_note_static(Expr* c, Var* g, Var* guard, SrcLoc loc) {
    Func* f = internal_func(interner().intern(String(interner().name(g->name)) + ".destroy"), void_type, {});
    f->is_noexcept = true;
    unit_statics_.push_back({f, g});
    return comma(c, rt_call(g->tls ? "__ftl_tls_note" : "__ftl_statics_note",
                            {addr_of(var_ref(guard, loc)), func_address(f, loc)}, loc));
}

void Parser::unit_static_dtors() {
    for (; unit_statics_done_ < unit_statics_.size(); ++unit_statics_done_) {
        auto [f, g] = unit_statics_[unit_statics_done_];
        Override in_f(fn_, f);
        f->body = block_of({destroy_var(g)}, g->loc);
    }
}

// The main function of a batched link: it registers the destructors, then it runs the initializers of every unit.
void Parser::unit_main() {
    unit_static_dtors();
    Func* user = prog_.main;
    if (!user) return;
    user->name = interner().intern("main.user");
    Func* w = node_arena().make<Func>();
    w->name = interner().intern("main");
    w->ty = user->ty;
    w->loc = user->loc;
    w->c_linkage = user->c_linkage;
    prog_.funcs.push_back(w);
    SrcLoc loc = user->loc;
    if (!static_seq_) static_seq_ = new_global("__ftl_static_seq", long_type);
    Override in_w(fn_, w);
    Expr* call_main = mk(ExprKind::Call, int_type, loc);
    call_main->fn = user;
    for (Var* p : user->params) {
        Var* v = new_var(p->name, p->ty);
        v->loc = loc;
        w->params.push_back(v);
        w->locals.push_back(v);
        call_main->args().push_back(var_ref(v, loc));
    }
    use(user);
    Func* run = rt("__ftl_statics_run");
    Expr* reg = rt_call(HookId::rt_statics_register, {addr_of(var_ref(static_seq_, loc)), func_address(run, loc)}, loc);
    w->body = block_of({expr_stmt(reg, loc), expr_stmt(call(global_init_func(), {}, loc), loc), return_of(call_main, loc)}, loc);
    prog_.main = w;
}

void Parser::unit_inits_done() {
    do {
        drain_lazy();
        finish_gates();
        unit_static_dtors();
        UnorderedSet<const Func*> only(constraint_only_.begin(), constraint_only_.end());
        for (; unit_ids_used_ < func_by_id_.size(); ++unit_ids_used_)
            if (Func* f = func_by_id_[unit_ids_used_]; !constraint_ids_.contains(f) && !only.contains(f) && !f->on_placeholders) use(f);
        if (exc_active_ && unit_exc_done_ < exc_types_.size()) unit_exc_arms();
    } while (!lazy_queue_.empty() || unit_ids_used_ < func_by_id_.size() || unit_statics_done_ < unit_statics_.size());
    unit_split_init(global_init_, false);
    unit_split_init(tls_lazy_, true);
    if (global_init_) global_init_->body = nullptr, unit_names_[global_init_] = "open:global_init";
    if (tls_lazy_) {
        unit_names_[tls_lazy_] = "open:tls_lazy";
        name_unit_var(tls_flag_, "C:__ftl_tls_inited", UnitBind::Weak);
    }
    if (static_seq_) name_unit_var(static_seq_, "C:__ftl_static_seq", UnitBind::Weak);
    unit_final_facts();
}

void Parser::unit_wrapper_arms(Func* d, Type* fty, const Vec<Type*>& users) {
    String group = "wrap:" + wrap_key(fty);
    for (Type* c : users) {
        if (!unit_wrapped_.insert(group + "|" + std::to_string(reinterpret_cast<uptr>(c->sd))).second) continue;
        bool sret = fty->base->is_aggregate();
        Func* t = unit_thunk(d, "__ftl_function");
        SrcLoc loc{};
        Override in_t(fn_, t);
        Override keep_ret(ret_slot_, ret_slot_);
        usize first = (sret ? 1 : 0) + 3, tm = temps_.size();
        Vec<Expr*> args;
        for (usize i = first; i < t->params.size(); ++i) {
            Expr* a = var_ref(t->params[i], loc);
            Type* pt = t->params[i]->ty;
            args.push_back(pt->kind != TypeKind::Ref || pt->copy_in || pt->rref ? as_xvalue(a) : a);
        }
        Expr* r = wrapper_call(c, fty, t, first, std::move(args));
        Stmt* b = mk_stmt(StmtKind::Block, loc);
        Type* ret = fty->base;
        if (sret) {
            Expr* slot = un(ExprKind::Deref, ret, var_node(t->params[0], t->params[0]->ty, loc));
            Vec<Expr*> from{r};
            Expr* s;
            if (ret->is_class() && !is_rt_scalar(ret) && !(r->ty->is_class() && r->ty->sd == ret->sd))
                s = construct(ret, slot, from, loc, InitKind::Copy);
            else if (into_ret_slot(r, ret)) s = r;
            else s = cast(is_sf(ret) ? assign(slot, to_sf(r, ret)) : ret->is_class() ? copy_into(slot, r, loc, true) : assign(slot, r), void_type);
            b->list().push_back(expr_stmt(s, loc));
            if (Expr* x = temps_.size() > tm ? flush_temps(tm) : nullptr) b->list().push_back(expr_stmt(x, loc));
            b->list().push_back(return_of(nullptr, loc));
        } else if (ret->kind == TypeKind::Void) {
            b->list().push_back(expr_stmt(r, loc));
            if (Expr* x = temps_.size() > tm ? flush_temps(tm) : nullptr) b->list().push_back(expr_stmt(x, loc));
        } else {
            Type* vt = ret->kind == TypeKind::Ref ? ptr(ret->base) : ret;
            Expr* v = ret->kind == TypeKind::Ref ? addr_of(r) : cast(r, vt);
            if (temps_.size() > tm) {
                Var* rv = new_temp(vt, loc);
                b->list().push_back(expr_stmt(assign(var_ref(rv, loc), v), loc));
                if (Expr* x = flush_temps(tm)) b->list().push_back(expr_stmt(x, loc));
                v = var_ref(rv, loc);
            }
            b->list().push_back(return_of(v, loc));
        }
        temps_.resize(tm);
        t->body = b;
        unit_arm(group, nullptr, t).fn_id = unit_callable_ids + 2 * (find(callables_, c) - callables_.begin()) + !inline_callable(c);
    }
}

void Parser::unit_names_done() {
    UnitFacts& u = *prog_.unit;
    u.salt = parse_setup.unit_salt;
    u.roots = prog_.roots;
    if (prog_.memset) u.roots.push_back(prog_.memset);
    if (prog_.uncaught) u.roots.push_back(prog_.uncaught);
    auto ids_in = [&](auto& self, const Var* g, Type* t, u32 at) -> void {
        if (t->kind == TypeKind::Array) {
            if (t->elem()->is_struct() && t->elem()->sd && t->elem()->sd->class_id > 0)
                for (i64 k = 0; k < t->count; ++k) self(self, g, t->base, at + u32(k * t->base->size));
            return;
        }
        if (!t->is_struct() || !t->sd || t->sd->is_union) return;
        if (t->sd->polymorphic) {
            i32 id = 0;
            u32 off = at + t->sd->cid_offset;
            if (off + 4 <= g->data.size()) std::memcpy(&id, g->data.data() + off, 4);
            Type* c = id > 0 && usize(id) <= poly_classes_.size() ? poly_classes_[usize(id) - 1] : nullptr;
            for (const SubId& s : sub_ids_)
                if (s.id == id) c = s.cls;
            if (c && none_of(u.data_ids, [&](const UnitFacts::DataId& d) { return d.var == g && d.off == off; }))
                u.data_ids.push_back({g, off, unit_class_var(c, id)});
        }
        for (const BaseSpec& b : t->sd->bases)
            if (!b.is_virtual) self(self, g, b.ty, at + b.offset);
        for (const VBase& v : t->sd->vbases) self(self, g, v.ty, at + v.offset);
        for (const Field& f : t->sd->fields)
            if (f.ty && !f.bit_width) self(self, g, f.ty, at + f.offset);
    };
    for (usize k = 0, n = prog_.globals.size(); k < n; ++k)
        if (Var* g = prog_.globals[k]; g && !g->undefined && g->ty->elem()->is_struct() && !g->ty->elem()->is_owning()
            && any_of(g->data, [](u8 b) { return b != 0; }))
            ids_in(ids_in, g, Types::unqual(g->ty), 0);
    for (auto [v, s] : prog_.section_vars)
        if (!v->undefined && !v->weak_undef) {
            bool agg = v->ty->kind == TypeKind::Array
                    || (v->ty->is_struct() && !interner().name(v->ty->sd->name).starts_with("__ftl_"));
            usize size = max<usize>(v->ty->size, v->data.size());
            u32 by_size = agg ? (size >= 32 ? 32 : size >= 16 ? 16 : size >= 8 ? 8 : 1) : 1;
            u.sections.push_back({v, String(interner().name(s)), max<u32>(v->ty->align, v->align ? v->align : by_size)});
        }
    for (Type* c : callables_) {
        String k = type_key(c);
        u.callables.push_back({unit_local_text(k) ? String() : "callable:" + k, inline_callable(c)});
    }
    for (Func* f : prog_.funcs) {
        if (!f->body && !f->referenced && !f->link && (f->runtime || f->lazy)) continue;
        Func* t = f;
        while (t->link) t = t->link;
        if (String k = unit_key(t); !k.empty()) {
            UnitFacts::Name& n = u.fn_names[t] = {std::move(k), t->body ? unit_bind(t) : UnitBind::Tentative};
            if (!t->body && !t->cls && !t->ns && !t->inst_of && !n.key.starts_with("C:")) n.c_key = "C:" + String(interner().name(t->name));
        }
    }
    u.var_names = std::move(unit_var_names_);
}

// The variables that a statement names.
static void expr_vars(const Expr* e, UnorderedSet<const Var*>& out);
static void stmt_vars(const Stmt* s, UnorderedSet<const Var*>& out) {
    if (!s) return;
    if (s->kind == StmtKind::Decl) out.insert(s->var);
    expr_vars(s->expr, out), expr_vars(s->step_expr(), out);
    stmt_vars(s->init, out), stmt_vars(s->body, out), stmt_vars(s->else_stmt(), out);
    for (const Stmt* c : s->clist()) stmt_vars(c, out);
}
static void expr_vars(const Expr* e, UnorderedSet<const Var*>& out) {
    for (; e; e = e->a) {
        if (e->kind == ExprKind::Var) {
            for (const Var* v = e->var; v; v = v->alias) out.insert(v);
            return;
        }
        if (e->kind != ExprKind::Call) {
            expr_vars(const_cast<Expr*>(e)->third(), out), expr_vars(e->b, out);
            stmt_vars(const_cast<Expr*>(e)->body_stmt(), out);
        }
        for (const Expr* a : e->cargs()) expr_vars(a, out);
    }
}

// Each dynamic initializer becomes a function of its own when another unit can hold the same variable.
void Parser::unit_split_init(Func* all, bool tls) {
    if (!all || !all->body) return;
    Vec<Stmt*> list = std::move(all->body->list());
    all->body->list().clear();
    UnorderedMap<const Stmt*, const Var*> of;
    for (auto [s, v] : unit_init_of_) of.try_emplace(s, v);
    auto prio = [&](const Stmt* s) {
        auto it = unit_prio_of_.find(s);
        return it == unit_prio_of_.end() ? 65536 : it->second;
    };
    usize from = tls ? 1 : 0;
    if (tls && !list.empty()) all->body->list().push_back(list[0]);
    for (usize k = from; k < list.size();) {
        auto shared = [&](const Stmt* s) -> const Var* {
            auto it = of.find(s);
            if (it == of.end()) return nullptr;
            auto n = unit_var_names_.find(it->second);
            return n != unit_var_names_.end() && n->second.bind == UnitBind::Weak ? it->second : nullptr;
        };
        const Var* v = shared(list[k]);
        usize e = k + 1;
        while (e < list.size() && shared(list[e]) == v && prio(list[e]) == prio(list[k])) ++e;
        Func* f = internal_func(interner().intern(String(interner().name(all->name)) + "." + std::to_string(k)), void_type, {});
        f->is_noexcept = f->strict_noexcept = all->strict_noexcept;
        f->body = mk_stmt(StmtKind::Block, {});
        f->body->list().assign(list.begin() + isize(k), list.begin() + isize(e));
        UnorderedSet<const Var*> used;
        for (const Stmt* s : f->body->list()) stmt_vars(s, used);
        for (Var* l : all->locals)
            if (used.contains(l)) f->locals.push_back(l);
        prog_.unit->inits.push_back({f, v, prio(list[k]), tls});
        k = e;
    }
}

}
}
