/* Parse exactly one synchronous function body. Validation on the editor host
   uses this same entry point and drops the compiled function without calling it. */
JSValue JS_CompileDebuggerBody(JSContext *ctx, const char *source, size_t length)
{
#ifdef QJS_DISABLE_PARSER
    return JS_ThrowTypeError(ctx, "JavaScript parser unavailable");
#else
    static const char *const parameters[] = {"bindings", "state", "console"};
    JSParseState parser;
    js_parse_init(ctx, &parser, source, length, "<Interface REPL>", 1);
    JSFunctionDef *fd = js_new_function_def(ctx, NULL, false, true, "<Interface REPL>", 1, 1);
    if (!fd) return JS_EXCEPTION;
    parser.cur_func = fd;
    fd->func_type = JS_PARSE_FUNC_EXPR;
    fd->func_kind = JS_FUNC_NORMAL;
    fd->is_strict_mode = true;
    fd->has_simple_parameter_list = true;
    fd->has_arguments_binding = fd->has_this_binding = fd->arguments_allowed = true;
    fd->in_function_body = true;
    for (size_t i = 0; i < countof(parameters); i++) {
        JSAtom name = JS_NewAtom(ctx, parameters[i]);
        if (!name) goto fail;
        int idx = add_arg(ctx, fd, name);
        JS_FreeAtom(ctx, name);
        if (idx < 0) goto fail;
    }
    fd->defined_arg_count = fd->arg_count;
    if (push_scope(&parser) < 0) goto fail;
    fd->body_scope = fd->scope_level;
    if (next_token(&parser) || js_parse_directives(&parser)) goto fail;
    while (parser.token.val != TOK_EOF)
        if (js_parse_source_element(&parser)) goto fail;
    if (js_is_live_code(&parser)) emit_return(&parser, false);
    JSValue code = js_create_function(ctx, fd);
    if (JS_IsException(code)) return code;
    return js_closure(ctx, code, NULL, NULL);
fail:
    free_token(&parser, &parser.token);
    js_free_function_def(ctx, fd);
    return JS_EXCEPTION;
#endif
}
