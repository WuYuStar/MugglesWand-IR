#include "ModelHttp.h"
#include "AP_Web.h"
#include "Config.h"
#include "EventBus.h"
#include "GestureBindings.h"
#include "HAL/HAL.h"
#include "Model/GestureStore.h"
#include "Model/ModelStore.h"
#include "Model/gesture_inference.h"
#include <ESPAsyncWebServer.h>
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

constexpr size_t kMaxJsonBodyBytes = 512;

struct BodyBuffer {
    char data[kMaxJsonBodyBytes + 1];
    size_t size;
    bool overflow;
};

void releaseBody(AsyncWebServerRequest *request) {
    auto *buf = static_cast<BodyBuffer *>(request->_tempObject);
    if (!buf) return;
    free(buf);
    request->_tempObject = nullptr;
}

void collectBody(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
    if (index == 0) {
        auto *buf = static_cast<BodyBuffer *>(calloc(1, sizeof(BodyBuffer)));
        if (!buf) return;
        request->_tempObject = buf;
        request->onDisconnect([request]() { releaseBody(request); });
        if (total > kMaxJsonBodyBytes) {
            buf->overflow = true;
            return;
        }
    }
    auto *buf = static_cast<BodyBuffer *>(request->_tempObject);
    if (!buf || buf->overflow) return;
    if (index != buf->size || len > kMaxJsonBodyBytes - buf->size) {
        buf->overflow = true;
        return;
    }
    memcpy(buf->data + buf->size, data, len);
    buf->size += len;
    buf->data[buf->size] = '\0';
}

const char *getBodyText(AsyncWebServerRequest *request, bool &overflow) {
    auto *buf = static_cast<BodyBuffer *>(request->_tempObject);
    overflow = buf ? buf->overflow : false;
    return (buf && !buf->overflow) ? buf->data : "";
}

String jsonString(const char *p) {
    String s = "\"";
    if (p) {
        for (const unsigned char *u = reinterpret_cast<const unsigned char *>(p); *u; ++u) {
            if (*u == '"' || *u == '\\') {
                s += '\\';
                s += static_cast<char>(*u);
            } else if (*u < 0x20) {
                char esc[7];
                snprintf(esc, sizeof(esc), "\\u%04x", *u);
                s += esc;
            } else {
                s += static_cast<char>(*u);
            }
        }
    }
    s += '"';
    return s;
}

void bytesToHex(const uint8_t *src, size_t len, char *out) {
    static const char kHex[] = "0123456789abcdef";
    for (size_t i = 0; i < len; ++i) {
        out[i * 2] = kHex[(src[i] >> 4) & 0x0F];
        out[i * 2 + 1] = kHex[src[i] & 0x0F];
    }
    out[len * 2] = '\0';
}

void replyJson(AsyncWebServerRequest *request, int code, const String &json) {
    releaseBody(request);
    auto *response = request->beginResponse(code, "application/json; charset=utf-8", json);
    response->addHeader("Cache-Control", "no-store");
    request->send(response);
}

void replyError(AsyncWebServerRequest *request, int code, const char *message) {
    replyJson(request, code, String("{\"ok\":false,\"error\":") + jsonString(message) + "}");
}

// Skips a JSON string starting at opening quote; returns pointer past closing quote or nullptr.
const char *skipJsonString(const char *p) {
    if (!p || *p != '"') return nullptr;
    ++p;
    while (*p) {
        if (*p == '\\') {
            if (!p[1]) return nullptr;
            p += 2;
        } else if (*p == '"') {
            return p + 1;
        } else {
            ++p;
        }
    }
    return nullptr;
}

// Locates the value token for a top-level key in a flat JSON object.
const char *findJsonValue(const char *json, const char *key) {
    if (!json || !key) return nullptr;
    const size_t keyLen = strlen(key);
    const char *p = json;
    while (*p && isspace(static_cast<unsigned char>(*p))) ++p;
    if (*p != '{') return nullptr;
    ++p;

    int depth = 1;
    while (*p && depth > 0) {
        while (*p && isspace(static_cast<unsigned char>(*p))) ++p;
        if (!*p) break;
        if (*p == '}') {
            --depth;
            ++p;
            continue;
        }
        if (*p == ',') {
            ++p;
            continue;
        }
        if (depth == 1 && *p == '"') {
            const char *keyStart = p + 1;
            const char *afterKey = skipJsonString(p);
            if (!afterKey) return nullptr;
            const size_t tokLen = static_cast<size_t>((afterKey - 1) - keyStart);
            const char *q = afterKey;
            while (*q && isspace(static_cast<unsigned char>(*q))) ++q;
            if (*q == ':') {
                ++q;
                while (*q && isspace(static_cast<unsigned char>(*q))) ++q;
                if (tokLen == keyLen && memcmp(keyStart, key, keyLen) == 0) {
                    return q;
                }
                p = q;
                // Skip this value
                if (*p == '"') {
                    p = skipJsonString(p);
                    if (!p) return nullptr;
                } else if (*p == '{' || *p == '[') {
                    ++depth;
                    ++p;
                } else {
                    while (*p && *p != ',' && *p != '}') ++p;
                }
                continue;
            }
            p = afterKey;
            continue;
        }
        if (*p == '"') {
            p = skipJsonString(p);
            if (!p) return nullptr;
        } else if (*p == '{' || *p == '[') {
            ++depth;
            ++p;
        } else if (*p == ']') {
            --depth;
            ++p;
        } else {
            ++p;
        }
    }
    return nullptr;
}

int hexVal(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

bool appendUtf8(uint32_t cp, char *out, size_t cap, size_t &pos) {
    if (cp < 0x80) {
        if (pos + 1 >= cap) return false;
        out[pos++] = static_cast<char>(cp);
        return true;
    }
    if (cp < 0x800) {
        if (pos + 2 >= cap) return false;
        out[pos++] = static_cast<char>(0xC0 | (cp >> 6));
        out[pos++] = static_cast<char>(0x80 | (cp & 0x3F));
        return true;
    }
    if (cp < 0x10000) {
        if (pos + 3 >= cap) return false;
        out[pos++] = static_cast<char>(0xE0 | (cp >> 12));
        out[pos++] = static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out[pos++] = static_cast<char>(0x80 | (cp & 0x3F));
        return true;
    }
    return false;
}

bool parseJsonString(const char *json, const char *key, char *out, size_t cap) {
    if (!out || cap == 0) return false;
    const char *p = findJsonValue(json, key);
    if (!p || *p != '"') return false;
    ++p;
    size_t pos = 0;
    while (*p && *p != '"') {
        if (*p == '\\') {
            ++p;
            if (!*p) return false;
            char decoded = *p;
            if (*p == 'u') {
                int h0 = hexVal(p[1]), h1 = p[1] ? hexVal(p[2]) : -1,
                    h2 = (p[1] && p[2]) ? hexVal(p[3]) : -1,
                    h3 = (p[1] && p[2] && p[3]) ? hexVal(p[4]) : -1;
                if (h0 < 0 || h1 < 0 || h2 < 0 || h3 < 0) return false;
                uint32_t cp = static_cast<uint32_t>((h0 << 12) | (h1 << 8) | (h2 << 4) | h3);
                if (!appendUtf8(cp, out, cap, pos)) return false;
                p += 5;
                continue;
            }
            if (*p == 'n') decoded = '\n';
            else if (*p == 'r') decoded = '\r';
            else if (*p == 't') decoded = '\t';
            else if (*p == 'b') decoded = '\b';
            else if (*p == 'f') decoded = '\f';
            if (pos + 1 >= cap) return false;
            out[pos++] = decoded;
            ++p;
        } else {
            if (pos + 1 >= cap) return false;
            out[pos++] = *p++;
        }
    }
    if (*p != '"') return false;
    out[pos] = '\0';
    return true;
}

bool parseJsonInt(const char *json, const char *key, int &out) {
    const char *p = findJsonValue(json, key);
    if (!p) return false;
    char *end = nullptr;
    const long v = strtol(p, &end, 10);
    if (end == p) return false;
    out = static_cast<int>(v);
    return true;
}

bool parseJsonFloat(const char *json, const char *key, float &out) {
    const char *p = findJsonValue(json, key);
    if (!p) return false;
    char *end = nullptr;
    const float v = strtof(p, &end);
    if (end == p || !isfinite(v)) return false;
    out = v;
    return true;
}

bool parseJsonBool(const char *json, const char *key, bool &out) {
    const char *p = findJsonValue(json, key);
    if (!p) return false;
    if (strncmp(p, "true", 4) == 0) {
        out = true;
        return true;
    }
    if (strncmp(p, "false", 5) == 0) {
        out = false;
        return true;
    }
    if (*p == '1') {
        out = true;
        return true;
    }
    if (*p == '0') {
        out = false;
        return true;
    }
    return false;
}

void trimAscii(char *s) {
    if (!s) return;
    char *start = s;
    while (*start == ' ' || *start == '\t' || *start == '\r' || *start == '\n') ++start;
    if (start != s) memmove(s, start, strlen(start) + 1);
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' || s[len - 1] == '\r' || s[len - 1] == '\n')) {
        s[--len] = '\0';
    }
}

bool readStringParam(AsyncWebServerRequest *request, const char *body, const char *key, char *out, size_t cap) {
    if (parseJsonString(body, key, out, cap)) return true;
    if (request->hasArg(key)) {
        String val = request->arg(key);
        if (val.length() >= cap) return false;
        strlcpy(out, val.c_str(), cap);
        return true;
    }
    return false;
}

bool readIntParam(AsyncWebServerRequest *request, const char *body, const char *key, int &out) {
    if (parseJsonInt(body, key, out)) return true;
    if (request->hasArg(key)) {
        String val = request->arg(key);
        char *end = nullptr;
        const long v = strtol(val.c_str(), &end, 10);
        if (end != val.c_str() && *end == '\0') {
            out = static_cast<int>(v);
            return true;
        }
    }
    return false;
}

bool readFloatParam(AsyncWebServerRequest *request, const char *body, const char *key, float &out) {
    if (parseJsonFloat(body, key, out)) return true;
    if (request->hasArg(key)) {
        String val = request->arg(key);
        char *end = nullptr;
        const float v = strtof(val.c_str(), &end);
        if (end != val.c_str() && *end == '\0' && isfinite(v)) {
            out = v;
            return true;
        }
    }
    return false;
}

bool readBoolParam(AsyncWebServerRequest *request, const char *body, const char *key, bool &out) {
    if (parseJsonBool(body, key, out)) return true;
    if (request->hasArg(key)) {
        String val = request->arg(key);
        if (val == "1" || val == "true") {
            out = true;
            return true;
        }
        if (val == "0" || val == "false") {
            out = false;
            return true;
        }
    }
    return false;
}

String formatLearnJson(const GestureLearnState &st) {
    String s;
    s.reserve(384);
    s = "{\"active\":";
    s += st.active ? "true" : "false";
    s += ",\"pending\":";
    s += st.pending ? "true" : "false";
    s += ",\"appendMode\":";
    s += st.appendMode ? "true" : "false";
    s += ",\"gestureIdx\":";
    s += String(st.gestureIdx);
    s += ",\"capturedCount\":";
    s += String(st.capturedCount);
    s += ",\"maxCapture\":";
    s += String(st.maxCapture);
    s += ",\"hasConflict\":";
    s += st.hasConflict ? "true" : "false";
    s += ",\"conflictGesture\":";
    s += String(st.conflictGesture);
    s += ",\"conflictName\":";
    s += jsonString(st.hasConflict ? GestureStore::label(st.conflictGesture) : "");
    s += ",\"conflictScore\":";
    s += String(st.conflictScore, 1);
    s += ",\"remainingMs\":";
    s += String(st.remainingMs);
    s += ",\"lastSig\":";
    if (st.capturedCount > 0) {
        char hex[GestureEngine::kSignatureLen * 2 + 1];
        bytesToHex(st.lastSig, GestureEngine::kSignatureLen, hex);
        s += '"';
        s += hex;
        s += '"';
    } else {
        s += "\"\"";
    }
    s += "}";
    return s;
}

void sendGesturesList(AsyncWebServerRequest *request) {
    auto *response = request->beginResponseStream("application/json; charset=utf-8");
    response->addHeader("Cache-Control", "no-store");

    const size_t count = GestureStore::count();
    const float acceptT = GestureStore::acceptThreshold();
    const float marginT = GestureStore::marginThreshold();
    const GestureLearnState learn = gesture_learn_state();

    response->print("{\"storageReady\":");
    response->print(GestureStore::storageReady() ? "true" : "false");
    response->print(",\"count\":");
    response->print(static_cast<unsigned>(count));
    response->print(",\"maxGestures\":");
    response->print(static_cast<unsigned>(GestureEngine::kMaxGestures));
    response->print(",\"maxSamples\":");
    response->print(static_cast<unsigned>(GestureEngine::kMaxSamplesPerGesture));
    response->print(",\"signatureLen\":");
    response->print(static_cast<unsigned>(GestureEngine::kSignatureLen));
    response->print(",\"acceptThreshold\":");
    response->print(acceptT, 1);
    response->print(",\"marginThreshold\":");
    response->print(marginT, 1);
    response->print(",\"conflictThreshold\":");
    response->print(GestureEngine::kConflictThreshold, 1);
    response->print(",\"learn\":");
    response->print(formatLearnJson(learn));
    response->print(",\"gestures\":[");

    // Iterate using a single 324-byte stack struct to keep AsyncTCP stack usage minimal.
    GestureEngine::GestureEntry entry{};
    char hex[GestureEngine::kSignatureLen * 2 + 1];
    bool first = true;
    for (size_t i = 0; i < count; ++i) {
        if (!GestureStore::getEntry(static_cast<uint8_t>(i), entry)) continue;
        if (!first) response->print(',');
        first = false;
        response->print("{\"id\":");
        response->print(static_cast<unsigned>(i));
        response->print(",\"builtinId\":");
        response->print(static_cast<unsigned>(entry.builtinId));
        response->print(",\"name\":");
        response->print(jsonString(entry.name));
        response->print(",\"sampleCount\":");
        response->print(static_cast<unsigned>(entry.sampleCount));
        response->print(",\"samples\":[");
        for (uint8_t s = 0; s < entry.sampleCount && s < GestureEngine::kMaxSamplesPerGesture; ++s) {
            if (s > 0) response->print(',');
            bytesToHex(entry.samples[s], GestureEngine::kSignatureLen, hex);
            response->print('"');
            response->print(hex);
            response->print('"');
        }
        response->print("]}");
    }

    response->print("]}");
    request->send(response);
}

String legacyModelInfo() {
    String s;
    s.reserve(768);
    s = "{\"firmware\":\"" FIRMWARE_VER "\",\"protocol\":3,\"contract\":3,\"engine\":\"v7-templates\",";
    s += "\"max_classes\":";
    s += String(kMaxGestureClasses);
    s += ",\"max_model_bytes\":0,\"storage_ready\":";
    s += GestureStore::storageReady() ? "true" : "false";
    s += ",\"updating\":";
    s += ModelStore::busy() ? "true" : "false";
    s += ",\"active_hash\":";
    s += jsonString(ModelStore::active_hash());
    s += ",\"source\":\"on-device\",\"gestures\":[";
    for (int i = 0; i < gesture_model_count(); ++i) {
        if (i) s += ',';
        s += jsonString(gesture_model_label(i));
    }
    s += "]}";
    return s;
}

} // namespace

void model_http_routes(AsyncWebServer &server) {
    // Specific gesture endpoints registered before /api/gestures.
    server.on("/api/gestures/learn/start", HTTP_POST, [](AsyncWebServerRequest *request) {
        bool overflow = false;
        const char *body = getBodyText(request, overflow);
        if (overflow) { replyError(request, 413, "请求体过大"); return; }
        if (ModelStore::busy()) { replyError(request, 409, "正在保存手势数据，请稍后再试"); return; }

        int idx = -1;
        if (!readIntParam(request, body, "gestureIdx", idx) &&
            !readIntParam(request, body, "id", idx)) {
            replyError(request, 400, "缺少手势编号 gestureIdx");
            return;
        }
        if (idx < 0 || static_cast<size_t>(idx) >= GestureStore::count()) {
            replyError(request, 400, "手势编号无效");
            return;
        }
        bool appendMode = false;
        readBoolParam(request, body, "append", appendMode);

        if (HAL::ICM42670P_getDataMux() != 2) {
            EventBus::publish(EVENT_APP_SET_MODE, 2);
        }
        if (!gesture_learn_start(static_cast<uint8_t>(idx), appendMode)) {
            replyError(request, 400, appendMode ? "该手势样本已满（最多 3 份）" : "无法开始录制，请稍后重试");
            return;
        }
        replyJson(request, 200, String("{\"ok\":true,\"learn\":") + formatLearnJson(gesture_learn_state()) + "}");
    }, nullptr, collectBody).setFilter(ap_web_local);

    server.on("/api/gestures/learn/confirm", HTTP_POST, [](AsyncWebServerRequest *request) {
        if (ModelStore::busy()) { replyError(request, 409, "正在保存手势数据，请稍后再试"); return; }
        if (!gesture_learn_confirm()) {
            replyError(request, 400, "没有待保存的样本或录制已超时，请重新挥杖录制");
            return;
        }
        replyJson(request, 200, "{\"ok\":true}");
    }, nullptr, collectBody).setFilter(ap_web_local);

    server.on("/api/gestures/learn/cancel", HTTP_POST, [](AsyncWebServerRequest *request) {
        gesture_learn_cancel();
        replyJson(request, 200, "{\"ok\":true}");
    }, nullptr, collectBody).setFilter(ap_web_local);

    server.on("/api/gestures/rename", HTTP_POST, [](AsyncWebServerRequest *request) {
        bool overflow = false;
        const char *body = getBodyText(request, overflow);
        if (overflow) { replyError(request, 413, "请求体过大"); return; }
        if (ModelStore::busy()) { replyError(request, 409, "正在保存手势数据，请稍后再试"); return; }

        int idx = -1;
        char name[GestureEngine::kGestureNameMaxBytes + 4] = {};
        if ((!readIntParam(request, body, "id", idx) && !readIntParam(request, body, "gestureIdx", idx)) ||
            !readStringParam(request, body, "name", name, sizeof(name))) {
            replyError(request, 400, "缺少手势编号或名称");
            return;
        }
        trimAscii(name);
        if (idx < 0 || static_cast<size_t>(idx) >= GestureStore::count()) {
            replyError(request, 400, "手势编号无效");
            return;
        }
        if (!GestureEngine::isValidGestureName(name)) {
            replyError(request, 400, "名称无效（需 1~24 字节，约 8 个汉字，不含控制字符）");
            return;
        }
        if (!gesture_rename(static_cast<uint8_t>(idx), name)) {
            replyError(request, 500, "重命名保存失败，请重试");
            return;
        }
        replyJson(request, 200, String("{\"ok\":true,\"id\":") + String(idx) + ",\"name\":" + jsonString(name) + "}");
    }, nullptr, collectBody).setFilter(ap_web_local);

    server.on("/api/gestures/delete", HTTP_POST, [](AsyncWebServerRequest *request) {
        bool overflow = false;
        const char *body = getBodyText(request, overflow);
        if (overflow) { replyError(request, 413, "请求体过大"); return; }
        if (ModelStore::busy()) { replyError(request, 409, "正在保存手势数据，请稍后再试"); return; }

        int idx = -1;
        if (!readIntParam(request, body, "id", idx) && !readIntParam(request, body, "gestureIdx", idx)) {
            replyError(request, 400, "缺少手势编号");
            return;
        }
        if (GestureStore::count() <= 1) {
            replyError(request, 400, "至少需要保留 1 个手势");
            return;
        }
        if (idx < 0 || static_cast<size_t>(idx) >= GestureStore::count()) {
            replyError(request, 400, "手势编号无效");
            return;
        }
        if (!gesture_delete(static_cast<uint8_t>(idx))) {
            replyError(request, 500, "删除失败，请重试");
            return;
        }
        gesture_bindings_on_delete(idx);
        replyJson(request, 200, "{\"ok\":true}");
    }, nullptr, collectBody).setFilter(ap_web_local);

    server.on("/api/gestures/sample-delete", HTTP_POST, [](AsyncWebServerRequest *request) {
        bool overflow = false;
        const char *body = getBodyText(request, overflow);
        if (overflow) { replyError(request, 413, "请求体过大"); return; }
        if (ModelStore::busy()) { replyError(request, 409, "正在保存手势数据，请稍后再试"); return; }

        int idx = -1, sampleIdx = -1;
        if ((!readIntParam(request, body, "id", idx) && !readIntParam(request, body, "gestureIdx", idx)) ||
            (!readIntParam(request, body, "sampleIdx", sampleIdx) && !readIntParam(request, body, "sample", sampleIdx))) {
            replyError(request, 400, "缺少手势编号或样本编号");
            return;
        }
        if (idx < 0 || static_cast<size_t>(idx) >= GestureStore::count() ||
            sampleIdx < 0 || sampleIdx >= static_cast<int>(GestureEngine::kMaxSamplesPerGesture)) {
            replyError(request, 400, "编号超出范围");
            return;
        }
        if (!gesture_delete_sample(static_cast<uint8_t>(idx), static_cast<uint8_t>(sampleIdx))) {
            replyError(request, 400, "删除样本失败");
            return;
        }
        replyJson(request, 200, "{\"ok\":true}");
    }, nullptr, collectBody).setFilter(ap_web_local);

    server.on("/api/gestures/reset", HTTP_POST, [](AsyncWebServerRequest *request) {
        if (ModelStore::busy()) { replyError(request, 409, "正在保存手势数据，请稍后再试"); return; }
        if (!gesture_reset_defaults()) {
            replyError(request, 500, "恢复内置手势失败");
            return;
        }
        gesture_bindings_on_reset();
        replyJson(request, 200, "{\"ok\":true}");
    }, nullptr, collectBody).setFilter(ap_web_local);

    server.on("/api/gestures/thresholds", HTTP_POST, [](AsyncWebServerRequest *request) {
        bool overflow = false;
        const char *body = getBodyText(request, overflow);
        if (overflow) { replyError(request, 413, "请求体过大"); return; }
        if (ModelStore::busy()) { replyError(request, 409, "正在保存手势数据，请稍后再试"); return; }

        float acceptT = gesture_accept_threshold();
        float marginT = gesture_margin_threshold();
        const bool hasAccept = readFloatParam(request, body, "acceptThreshold", acceptT);
        const bool hasMargin = readFloatParam(request, body, "marginThreshold", marginT);
        if (!hasAccept && !hasMargin) {
            replyError(request, 400, "缺少阈值参数");
            return;
        }
        if (!GestureEngine::isValidThresholds(acceptT, marginT)) {
            replyError(request, 400, "阈值超出范围（识别门槛 50~98，分差保护 0~25）");
            return;
        }
        if (!gesture_set_thresholds(acceptT, marginT)) {
            replyError(request, 500, "阈值保存失败");
            return;
        }
        String resp = "{\"ok\":true,\"acceptThreshold\":";
        resp += String(gesture_accept_threshold(), 1);
        resp += ",\"marginThreshold\":";
        resp += String(gesture_margin_threshold(), 1);
        resp += "}";
        replyJson(request, 200, resp);
    }, nullptr, collectBody).setFilter(ap_web_local);

    server.on("/api/gestures", HTTP_GET, [](AsyncWebServerRequest *request) {
        sendGesturesList(request);
    }).setFilter(ap_web_local);

    server.on("/api/gestures", HTTP_POST, [](AsyncWebServerRequest *request) {
        bool overflow = false;
        const char *body = getBodyText(request, overflow);
        if (overflow) { replyError(request, 413, "请求体过大"); return; }
        if (ModelStore::busy()) { replyError(request, 409, "正在保存手势数据，请稍后再试"); return; }

        char name[GestureEngine::kGestureNameMaxBytes + 4] = {};
        if (!readStringParam(request, body, "name", name, sizeof(name))) {
            replyError(request, 400, "请输入手势名称");
            return;
        }
        trimAscii(name);
        if (!GestureEngine::isValidGestureName(name)) {
            replyError(request, 400, "名称无效（需 1~24 字节，约 8 个汉字，不含控制字符）");
            return;
        }
        if (GestureStore::count() >= GestureEngine::kMaxGestures) {
            replyError(request, 400, "手势数量已达上限 32 个");
            return;
        }
        const int idx = gesture_create(name);
        if (idx < 0) {
            replyError(request, 500, "新建手势失败，请重试");
            return;
        }
        gesture_bindings_on_create(idx);
        replyJson(request, 200, String("{\"ok\":true,\"id\":") + String(idx) + ",\"name\":" + jsonString(name) + "}");
    }, nullptr, collectBody).setFilter(ap_web_local);

    // Legacy /api/model routes (TFLite removed in 7.0).
    server.on("/api/model", HTTP_GET, [](AsyncWebServerRequest *request) {
        replyJson(request, 200, legacyModelInfo());
    }).setFilter(ap_web_local);

    server.on("/api/model", HTTP_POST, [](AsyncWebServerRequest *request) {
        replyError(request, 410, "7.0 已升级为板端免训练手势引擎，请在网页「手势录制与管理」直接录制手势");
    }).setFilter(ap_web_local);
}
