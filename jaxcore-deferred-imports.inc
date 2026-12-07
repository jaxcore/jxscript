/* Included with JAXCORE_JS_DEFERRED_IMPORTS, after namespace construction. */
typedef struct {
    JSModuleDef **items;
    int count, capacity;
} JSModuleList;

/* Return one for a new entry, zero when already visited, or -1 on failure. */
static int js_module_list_add(JSContext *ctx, JSModuleList *list, JSModuleDef *m)
{
    for (int i = 0; i < list->count; i++) {
        if (list->items[i] == m)
            return 0;
    }
    if (js_resize_array(ctx, (void **)&list->items, sizeof(*list->items),
                        &list->capacity, list->count + 1))
        return -1;
    list->items[list->count++] = m;
    return 1;
}

/* A cycle member can finish its own body while its root is still awaiting. */
static bool js_module_cycle_evaluated(const JSModuleDef *m)
{
    const JSModuleDef *root = m->cycle_root ? m->cycle_root : m;
    return root->status == JS_MODULE_STATUS_EVALUATED;
}

static int js_gather_async_modules(JSContext *ctx, JSModuleDef *m,
                                   JSModuleList *seen, JSModuleList *result)
{
    if (js_check_stack_overflow(ctx->rt, 0)) {
        JS_ThrowStackOverflow(ctx);
        return -1;
    }
    int added = js_module_list_add(ctx, seen, m);
    if (added <= 0)
        return added;
    if (m->status == JS_MODULE_STATUS_EVALUATING || js_module_cycle_evaluated(m))
        return 0;
    if (m->has_tla)
        return js_module_list_add(ctx, result, m) < 0 ? -1 : 0;
    for (int i = 0; i < m->req_module_entries_count; i++) {
        JSReqModuleEntry *req = &m->req_module_entries[i];
        if (!module_request_is_source(req) && js_gather_async_modules(ctx, req->module, seen, result))
            return -1;
    }
    return 0;
}

static int js_module_evaluation_list(JSContext *ctx, JSModuleDef *m, JSModuleList *list)
{
    JSModuleList seen = {0};
    int ret = 0;
    for (int i = 0; i < m->req_module_entries_count; i++) {
        JSReqModuleEntry *req = &m->req_module_entries[i];
        if (module_request_is_source(req))
            continue;
        if (req->phase == JS_IMPORT_DEFER)
            ret = js_gather_async_modules(ctx, req->module, &seen, list);
        else
            ret = js_module_list_add(ctx, list, req->module) < 0 ? -1 : 0;
        if (ret < 0)
            break;
    }
    js_free(ctx, seen.items);
    return ret;
}

static int js_ready_for_sync(JSContext *ctx, JSModuleDef *m, JSModuleList *seen)
{
    if (js_module_cycle_evaluated(m))
        return 1;
    if (m->status == JS_MODULE_STATUS_EVALUATING ||
        m->status == JS_MODULE_STATUS_EVALUATING_ASYNC || m->has_tla)
        return 0;
    if (js_check_stack_overflow(ctx->rt, 0)) {
        JS_ThrowStackOverflow(ctx);
        return -1;
    }
    int added = js_module_list_add(ctx, seen, m);
    if (added <= 0)
        return added < 0 ? -1 : 1;
    for (int i = 0; i < m->req_module_entries_count; i++) {
        JSReqModuleEntry *req = &m->req_module_entries[i];
        if (!module_request_is_source(req)) {
            int ready = js_ready_for_sync(ctx, req->module, seen);
            if (ready <= 0)
                return ready;
        }
    }
    return 1;
}

static JSValue js_evaluate_module(JSContext *ctx, JSModuleDef *m);
static void js_mark_rejection_handled(JSContext *ctx, JSValueConst promise);

/* Return the borrowed backing namespace, evaluating only for string keys
   other than "then". A null atom represents OwnPropertyKeys. */
static JSValue js_deferred_target(JSContext *ctx, JSValueConst obj, JSAtom key)
{
    JSObject *p = JS_VALUE_GET_OBJ(obj);
    JSModuleDef *m = p->u.deferred.module;
    JSContext *realm = p->u.deferred.realm;
    if (key == JS_ATOM_NULL ||
        (key != JS_ATOM_then && JS_AtomGetKind(ctx, key) == JS_ATOM_KIND_STRING)) {
        if (!js_module_cycle_evaluated(m)) {
            JSModuleList seen = {0};
            int ready = js_ready_for_sync(ctx, m, &seen);
            js_free(ctx, seen.items);
            if (ready < 0)
                return JS_EXCEPTION;
            if (!ready)
                return JS_ThrowTypeError(ctx, "module cannot be evaluated synchronously");
            JSValue promise = js_evaluate_module(realm, m);
            if (JS_IsException(promise))
                return promise;
            if (JS_PromiseState(ctx, promise) == JS_PROMISE_REJECTED) {
                JSValue error = JS_PromiseResult(ctx, promise);
                js_mark_rejection_handled(ctx, promise);
                JS_FreeValue(ctx, promise);
                return JS_Throw(ctx, error);
            }
            JS_FreeValue(ctx, promise);
        }
        if (m->cycle_root && m->cycle_root->eval_has_exception)
            return JS_Throw(ctx, js_dup(m->cycle_root->eval_exception));
    }
    if (JS_IsUndefined(m->deferred_target)) {
        JSValue target = js_build_module_ns(realm, m, true);
        if (JS_IsException(target))
            return target;
        m->deferred_target = target;
    }
    return m->deferred_target;
}

static int js_deferred_get_own(JSContext *ctx, JSPropertyDescriptor *desc,
                               JSValueConst obj, JSAtom key)
{
    JSValue target = js_deferred_target(ctx, obj, key);
    return JS_IsException(target) ? -1 : JS_GetOwnProperty(ctx, desc, target, key);
}

static int js_deferred_keys(JSContext *ctx, JSPropertyEnum **keys, uint32_t *len,
                            JSValueConst obj)
{
    JSValue target = js_deferred_target(ctx, obj, JS_ATOM_NULL);
    if (JS_IsException(target))
        return -1;
    /* The backing shape was built in export-name order. Ordinary ownKeys
       would move integer-looking names ahead of other strings. */
    JSShape *shape = JS_VALUE_GET_OBJ(target)->shape;
    JSPropertyEnum *tab = js_malloc(ctx, sizeof(*tab) * shape->prop_count);
    if (!tab)
        return -1;
    for (int i = 0; i < shape->prop_count; i++) {
        tab[i].atom = JS_DupAtom(ctx, shape->prop[i].atom);
        tab[i].is_enumerable = !!(shape->prop[i].flags & JS_PROP_ENUMERABLE);
    }
    *keys = tab;
    *len = shape->prop_count;
    return 0;
}

static int js_deferred_delete(JSContext *ctx, JSValueConst obj, JSAtom key)
{
    JSValue target = js_deferred_target(ctx, obj, key);
    return JS_IsException(target) ? -1 : JS_DeleteProperty(ctx, target, key, 0);
}

static int js_deferred_define(JSContext *ctx, JSValueConst obj, JSAtom key,
                              JSValueConst val, JSValueConst get, JSValueConst set, int flags)
{
    JSValue target = js_deferred_target(ctx, obj, key);
    return JS_IsException(target) ? -1 : JS_DefineProperty(ctx, target, key, val, get, set, flags);
}

static int js_deferred_has(JSContext *ctx, JSValueConst obj, JSAtom key)
{
    JSValue target = js_deferred_target(ctx, obj, key);
    return JS_IsException(target) ? -1 : JS_HasProperty(ctx, target, key);
}

static JSValue js_deferred_get(JSContext *ctx, JSValueConst obj, JSAtom key, JSValueConst receiver)
{
    JSValue target = js_deferred_target(ctx, obj, key);
    return JS_IsException(target) ? target : JS_GetProperty(ctx, target, key);
}

static int js_deferred_set(JSContext *ctx, JSValueConst obj, JSAtom key,
                           JSValueConst val, JSValueConst receiver, int flags)
{
    return JS_ThrowTypeErrorReadOnly(ctx, flags, key);
}

static void js_deferred_finalize(JSRuntime *rt, JSValueConst obj)
{
    JS_FreeContext(JS_VALUE_GET_OBJ(obj)->u.deferred.realm);
}

static void js_deferred_mark(JSRuntime *rt, JSValueConst obj, JS_MarkFunc *mark)
{
    mark(rt, &JS_VALUE_GET_OBJ(obj)->u.deferred.realm->header);
}

static JSValue js_deferred_namespace(JSContext *ctx, JSModuleDef *m)
{
    if (JS_IsUndefined(m->deferred_ns)) {
        static JSClassExoticMethods methods = {
            .get_own_property = js_deferred_get_own,
            .get_own_property_names = js_deferred_keys,
            .delete_property = js_deferred_delete,
            .define_own_property = js_deferred_define,
            .has_property = js_deferred_has,
            .get_property = js_deferred_get,
            .set_property = js_deferred_set,
        };
        static const JSClassDef cls = {
            .class_name = "Deferred Module", .exotic = &methods,
            .finalizer = js_deferred_finalize, .gc_mark = js_deferred_mark,
        };
        if (!JS_IsRegisteredClass(ctx->rt, JS_CLASS_DEFERRED_NS) &&
            JS_NewClass1(ctx->rt, JS_CLASS_DEFERRED_NS, &cls, JS_ATOM_Module) < 0)
            return JS_EXCEPTION;
        JSValue ns = JS_NewObjectProtoClass(ctx, JS_NULL, JS_CLASS_DEFERRED_NS);
        if (JS_IsException(ns))
            return ns;
        JSObject *p = JS_VALUE_GET_OBJ(ns);
        p->u.deferred.module = m;
        p->u.deferred.realm = JS_DupContext(ctx);
        p->extensible = false;
        m->deferred_ns = ns;
    }
    return js_dup(m->deferred_ns);
}

static JSValue js_deferred_dependency_done(JSContext *ctx, JSValueConst self,
                                           int argc, JSValueConst *argv, int magic,
                                           JSValueConst *data)
{
    JSValue count = JS_GetProperty(ctx, data[0], JS_ATOM_length);
    int remaining = JS_VALUE_GET_INT(count) - 1;
    if (JS_SetProperty(ctx, data[0], JS_ATOM_length, js_int32(remaining)) < 0)
        return JS_EXCEPTION;
    if (remaining == 0)
        return JS_Call(ctx, data[1], JS_UNDEFINED, 1, &data[2]);
    return JS_UNDEFINED;
}

static int js_start_deferred_import(JSContext *ctx, JSModuleDef *m, JSValueConst *resolve)
{
    JSModuleList seen = {0}, deps = {0};
    int ret = js_gather_async_modules(ctx, m, &seen, &deps);
    js_free(ctx, seen.items);
    if (ret < 0)
        goto done;
    JSValue ns = js_deferred_namespace(ctx, m);
    if (JS_IsException(ns)) {
        ret = -1;
        goto done;
    }
    if (!deps.count) {
        JSValue value = JS_Call(ctx, resolve[0], JS_UNDEFINED, 1, vc(&ns));
        ret = JS_IsException(value) ? -1 : 0;
        JS_FreeValue(ctx, value);
    } else {
        JSValue state = JS_NewObjectProto(ctx, JS_NULL);
        JSValueConst data[] = {state, resolve[0], ns};
        JSValue callback = JS_UNDEFINED;
        if (JS_IsException(state) ||
            JS_SetProperty(ctx, state, JS_ATOM_length, js_int32(deps.count)) < 0 ||
            JS_IsException(callback = JS_NewCFunctionData(ctx, js_deferred_dependency_done, 1, 0, 3, data))) {
            ret = -1;
        } else {
            JSValueConst handlers[] = {callback, resolve[1]};
            JSValueConst unused[] = {JS_UNDEFINED, JS_UNDEFINED};
            for (int i = 0; i < deps.count; i++) {
                JSValue promise = js_evaluate_module(ctx, deps.items[i]);
                ret = JS_IsException(promise) ? -1 : perform_promise_then(ctx, promise, handlers, unused);
                JS_FreeValue(ctx, promise);
                if (ret < 0)
                    break;
            }
        }
        JS_FreeValue(ctx, callback);
        JS_FreeValue(ctx, state);
    }
    JS_FreeValue(ctx, ns);
done:
    js_free(ctx, deps.items);
    return ret;
}
