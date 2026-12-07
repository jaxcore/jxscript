#include "http-fields.h"
#include "esp_check.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "lwip/sockets.h"
#include "nvs_flash.h"
#include <errno.h>
#include <inttypes.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { PORT = 8080, CLIENTS = 16, INITIAL_HEADER = 512, IDLE_US = 5000000, HEADER_US = 10000000 };
static const char *TAG = "http-bench";
extern const char buffer_js[] asm("_binary_buffer_js_start");
extern const char request_js[] asm("_binary_http_request_js_start");
extern const char bench_js[] asm("_binary_http_bench_js_start");

typedef struct {
    int fd;
    char *input;
    size_t capacity, used;
    int64_t deadline;
    jx_http_parser http;
} peer;

static peer clients[CLIENTS];
static llhttp_settings_t settings;

static JSValue make_handler(JSContext *ctx)
{
    JSValue factory = JS_Eval(ctx, bench_js, strlen(bench_js), "http-bench.js", JS_EVAL_TYPE_GLOBAL);
    if (JS_IsException(factory)) return factory;
    JSValue args[] = {
        JS_Eval(ctx, buffer_js, strlen(buffer_js), "buffer.js", JS_EVAL_TYPE_GLOBAL),
        JS_Eval(ctx, request_js, strlen(request_js), "http-request.js", JS_EVAL_TYPE_GLOBAL)
    };
    JSValue handler = JS_EXCEPTION;
    if (!JS_IsException(args[0]) && !JS_IsException(args[1]))
        handler = JS_Call(ctx, factory, JS_UNDEFINED, 2, args);
    JS_FreeValue(ctx, args[0]);
    JS_FreeValue(ctx, args[1]);
    JS_FreeValue(ctx, factory);
    return handler;
}

static bool send_all(int fd, const void *data, size_t size)
{
    const char *bytes = data;
    while (size) {
        ssize_t n = send(fd, bytes, size, 0);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return false;
        bytes += n;
        size -= n;
    }
    return true;
}

static JSValue dispatch_request(jx_http_parser *http, JSContext *ctx, JSValue handler, bool *reuse)
{
    bool persistent = llhttp_should_keep_alive(&http->parser) &&
                      !(http->parser.flags & F_CONNECTION_CLOSE);
    *reuse = false;
    JSValue args[] = {
        JS_NewString(ctx, llhttp_method_name(http->parser.method)),
        JS_NewString(ctx, http->parser.http_minor ? "1.1" : "1.0"),
        jx_http_fields(ctx, http),
        JS_NewBool(ctx, persistent)
    };
    JSValue result = JS_EXCEPTION;
    if (!JS_IsException(args[0]) && !JS_IsException(args[1]) && !JS_IsException(args[2]))
        result = JS_Call(ctx, handler, JS_UNDEFINED, 4, args);
    for (size_t i = 0; i < 4; i++) JS_FreeValue(ctx, args[i]);
    if (JS_IsException(result)) return result;
    JSValue flag = JS_GetPropertyUint32(ctx, result, 1);
    JSValue buffer = JS_IsException(flag) ? JS_EXCEPTION : JS_GetPropertyUint32(ctx, result, 0);
    *reuse = persistent && JS_IsBool(flag) && JS_ToBool(ctx, flag);
    JS_FreeValue(ctx, flag);
    JS_FreeValue(ctx, result);
    return buffer;
}

static bool send_response(peer *c, JSContext *ctx, JSValue handler)
{
    bool reuse;
    JSValue result = dispatch_request(&c->http, ctx, handler, &reuse);
    size_t size;
    uint8_t *bytes = JS_IsException(result) ? NULL : JS_GetArrayBuffer(ctx, &size, result);
    if (bytes) {
        reuse = send_all(c->fd, bytes, size) && reuse;
    } else {
        reuse = false;
        JS_FreeValue(ctx, JS_GetException(ctx));
        const char error[] = "HTTP/1.1 500 Internal Server Error\r\nConnection: close\r\nContent-Length: 0\r\n\r\n";
        send_all(c->fd, error, sizeof(error) - 1);
    }
    JS_FreeValue(ctx, result);
    return reuse;
}

/* Check the wire response and the compiled encoder before advertising readiness. */
static bool verify_handler(JSContext *ctx, JSValue handler)
{
    static const char *const requests[] = {
        "GET / HTTP/1.1\r\nHost: s31\r\nConnection: close\r\n\r\n",
        "GET / HTTP/1.1\r\nHost: s31\r\n\r\n"
    };
    static const char prefix[] = "HTTP/1.1 200 OK\r\ncontent-type: text/plain\r\n"
                                   "content-length: 12\r\nconnection: ";
    bool ok = true;
    uint64_t entries = 0;
    for (int i = 0; ok && i < 2; i++) {
        jx_http_parser http = {0};
        jx_http_parser_init(&http, &settings);
        const char *request = requests[i];
        ok = jx_http_parse(&http, request, 0, 3) == 0 &&
             jx_http_parse(&http, request, 3, strlen(request) - 3) == 200;
        if (!ok) { jx_http_parser_free(&http); break; }
#ifdef JXSCRIPT_ENABLE_JIT
        uint64_t before = JS_GetJITStats(JS_GetRuntime(ctx)).native_entries;
#endif
        bool reuse;
        JSValue result = dispatch_request(&http, ctx, handler, &reuse);
        jx_http_parser_free(&http);
        size_t length;
        uint8_t *bytes = JS_IsException(result) ? NULL : JS_GetArrayBuffer(ctx, &length, result);
        const char *tail = i ? "keep-alive\r\n\r\nHello World\n" : "close\r\n\r\nHello World\n";
        ok = bytes && reuse == (i == 1) && length == sizeof(prefix) - 1 + strlen(tail) &&
             !memcmp(bytes, prefix, sizeof(prefix) - 1) &&
             !memcmp(bytes + sizeof(prefix) - 1, tail, strlen(tail));
        JS_FreeValue(ctx, result);
#ifdef JXSCRIPT_ENABLE_JIT
        entries = JS_GetJITStats(JS_GetRuntime(ctx)).native_entries - before;
        if (i == 1 && entries == 0) ok = false;
#endif
    }
    if (ok) ESP_LOGI(TAG, "HTTP startup check passed; native entries per warmed response: %" PRIu64, entries);
    return ok;
}

static void drop(peer *c)
{
    close(c->fd);
    jx_http_parser_free(&c->http);
    free(c->input);
    *c = (peer){.fd = -1};
}

static void read_request(peer *c, JSContext *ctx, JSValue handler)
{
    if (c->capacity == c->used) {
        size_t capacity = c->capacity ? 2 * c->capacity : INITIAL_HEADER;
        char *input = realloc(c->input, capacity);
        if (!input) { drop(c); return; }
        c->capacity = capacity;
        c->input = input;
    }
    ssize_t n = recv(c->fd, c->input + c->used, c->capacity - c->used, 0);
    if (n < 0 && errno == EINTR) return;
    if (n <= 0) { drop(c); return; }
    if (!c->used) c->deadline = esp_timer_get_time() + HEADER_US;
    size_t fresh = (size_t)n;
    while (fresh) {
        int status = jx_http_parse(&c->http, c->input, c->used, fresh);
        c->used += fresh;
        if (!status) return;
        if (status != 200) {
            const char *reason = status == 405 ? "Method Not Allowed" :
                                 status == 431 ? "Request Header Fields Too Large" : "Bad Request";
            char message[160];
            int len = snprintf(message, sizeof(message), "HTTP/1.1 %d %s\r\n%sConnection: close\r\nContent-Length: 0\r\n\r\n",
                               status, reason, status == 405 ? "Allow: GET, HEAD\r\n" : "");
            send_all(c->fd, message, len);
            drop(c);
            return;
        }
        if (!send_response(c, ctx, handler)) { drop(c); return; }

        /* llhttp paused at the first byte after this header. Finish writing
           before handing any already-received bytes to a fresh parser. */
        const char *next = llhttp_get_error_pos(&c->http.parser);
        fresh = c->used - (size_t)(next - c->input);
        if (fresh) memmove(c->input, next, fresh);
        c->used = 0;
        jx_http_parser_free(&c->http);
        c->http = (jx_http_parser){0};
        jx_http_parser_init(&c->http, &settings);
        c->deadline = esp_timer_get_time() + (fresh ? HEADER_US : IDLE_US);
    }
}

static void serve(int listener, JSContext *ctx, JSValue handler)
{
    for (size_t i = 0; i < CLIENTS; i++) clients[i].fd = -1;
    for (;;) {
        fd_set readers;
        FD_ZERO(&readers);
        peer *available = NULL;
        int maxfd = listener;
        int64_t now = esp_timer_get_time();
        for (size_t i = 0; i < CLIENTS; i++) {
            peer *c = &clients[i];
            if (c->fd >= 0 && now >= c->deadline) drop(c);
            if (c->fd < 0) { available = c; continue; }
            FD_SET(c->fd, &readers);
            if (c->fd > maxfd) maxfd = c->fd;
        }
        if (available) FD_SET(listener, &readers);
        struct timeval timeout = {.tv_sec = 1};
        int ready = select(maxfd + 1, &readers, NULL, NULL, &timeout);
        if (ready < 0) { if (errno == EINTR) continue; break; }
        if (!ready) continue;
        for (size_t i = 0; i < CLIENTS; i++) {
            peer *c = &clients[i];
            if (c->fd >= 0 && FD_ISSET(c->fd, &readers)) read_request(c, ctx, handler);
        }
        if (available && FD_ISSET(listener, &readers)) {
            int fd = accept(listener, NULL, NULL);
            if (fd < 0) continue;
            struct timeval send_timeout = {.tv_sec = 1};
            setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &send_timeout, sizeof(send_timeout));
            available->fd = fd;
            available->deadline = esp_timer_get_time() + HEADER_US;
            jx_http_parser_init(&available->http, &settings);
        }
    }
    for (size_t i = 0; i < CLIENTS; i++) if (clients[i].fd >= 0) drop(&clients[i]);
}

void app_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_t *ap = esp_netif_create_default_wifi_ap();
    ESP_ERROR_CHECK(ap ? ESP_OK : ESP_ERR_NO_MEM);
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    wifi_config_t wifi = {.ap = {.ssid = "JXScript-S31", .channel = 1, .max_connection = 1,
                                 .authmode = WIFI_AUTH_WPA2_PSK}};
    snprintf((char *)wifi.ap.password, sizeof(wifi.ap.password), "%08lx%08lx",
             (unsigned long)esp_random(), (unsigned long)esp_random());
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi));
    ESP_ERROR_CHECK(esp_wifi_start());

    JSRuntime *rt = JS_NewRuntime();
    ESP_ERROR_CHECK(rt ? ESP_OK : ESP_ERR_NO_MEM);
    JS_SetMaxStackSize(rt, 24 * 1024);
    JSContext *ctx = JS_NewContext(rt);
    ESP_ERROR_CHECK(ctx ? ESP_OK : ESP_ERR_NO_MEM);
    JSValue handler = make_handler(ctx);
    ESP_ERROR_CHECK(JS_IsException(handler) ? ESP_FAIL : ESP_OK);
    jx_http_settings_init(&settings);
    ESP_ERROR_CHECK(verify_handler(ctx, handler) ? ESP_OK : ESP_FAIL);
    int listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    ESP_ERROR_CHECK(listener < 0 ? ESP_FAIL : ESP_OK);
    struct sockaddr_in addr = {.sin_family = AF_INET, .sin_port = htons(PORT),
                               .sin_addr.s_addr = htonl(INADDR_ANY)};
    ESP_ERROR_CHECK(bind(listener, (struct sockaddr *)&addr, sizeof(addr)) < 0 ? ESP_FAIL : ESP_OK);
    ESP_ERROR_CHECK(listen(listener, CLIENTS) < 0 ? ESP_FAIL : ESP_OK);
    esp_netif_ip_info_t ip;
    ESP_ERROR_CHECK(esp_netif_get_ip_info(ap, &ip));
#ifdef JXSCRIPT_ENABLE_JIT
    const char *mode = "on";
#else
    const char *mode = "off";
#endif
    ESP_LOGI(TAG, "JIT %s | Wi-Fi %s | password %s | http://" IPSTR ":%d/",
             mode, (char *)wifi.ap.ssid, (char *)wifi.ap.password, IP2STR(&ip.ip), PORT);
    serve(listener, ctx, handler);
    close(listener);
    JS_FreeValue(ctx, handler);
    JS_FreeContext(ctx);
    JS_FreeRuntime(rt);
}
