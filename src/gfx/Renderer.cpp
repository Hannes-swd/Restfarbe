#include "gfx/Renderer.h"
#include <glad/glad.h>
#include <cstddef>
#include <cstring>
#include <numeric>

struct FrameUbo {
    mat4 vp; vec4 cam, screen, ambTop, ambBot, sunDir, sunCol, fog, paper; vec4 zone[16]; vec4 lpos[32], lcol[32], ldir[32]; glm::ivec4 count;
};
static constexpr int STRIP = 16;   // 2 * (7 Abschnitte + 1)

static std::string loadShader(const std::string& name) {
    std::string src = readText(dataPath("shaders/" + name));
    const std::string inc = "#include \"common.glsl\"";
    if (size_t p = src.find(inc); p != std::string::npos) src.replace(p, inc.size(), readText(dataPath("shaders/common.glsl")));
    return src;
}

unsigned Renderer::link(const std::string& vs, const std::string& fs, std::string& err) {
    auto comp = [&](GLenum t, const std::string& name) {
        std::string s = loadShader(name); const char* c = s.c_str();
        GLuint o = glCreateShader(t); glShaderSource(o, 1, &c, nullptr); glCompileShader(o);
        GLint ok = 0; glGetShaderiv(o, GL_COMPILE_STATUS, &ok);
        if (!ok) { char log[4096]; glGetShaderInfoLog(o, 4096, nullptr, log); err += name + ":\n" + log + "\n"; }
        return o;
    };
    GLuint v = comp(GL_VERTEX_SHADER, vs), f = comp(GL_FRAGMENT_SHADER, fs), p = glCreateProgram();
    glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p);
    GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { char log[4096]; glGetProgramInfoLog(p, 4096, nullptr, log); err += vs + "+" + fs + ":\n" + log + "\n"; }
    glDeleteShader(v); glDeleteShader(f);
    return p;
}

// Papier: Korn wie bei echtem Pastellpapier (unregelmaessige Noppen), Schlieren und Flecken. Kachelbar.
void Renderer::buildGrain() {
    const int N = 1024;
    std::vector<float> h(size_t(N) * N), s(size_t(N) * N), b(size_t(N) * N);
    auto wrapNoise = [&](float x, float y, int per, uint32_t seed) {
        float fx = std::floor(x), fy = std::floor(y), tx = x - fx, ty = y - fy; int ix = int(fx), iy = int(fy);
        auto H = [&](int a, int c) { a = ((a % per) + per) % per; c = ((c % per) + per) % per; return hashF(uint32_t(a) * 73856093u ^ uint32_t(c) * 19349663u ^ seed * 83492791u); };
        tx = tx * tx * (3 - 2 * tx); ty = ty * ty * (3 - 2 * ty);
        return lerp(lerp(H(ix, iy), H(ix + 1, iy), tx), lerp(H(ix, iy + 1), H(ix + 1, iy + 1), tx), ty);
    };
    const int cells = 216; const float cs = float(N) / cells;
    std::vector<vec2> jit(size_t(cells) * cells);
    for (int y = 0; y < cells; y++) for (int x = 0; x < cells; x++) {
        uint32_t k = uint32_t(y * cells + x);
        jit[k] = vec2(x + 0.5f + (y & 1) * 0.5f, y + 0.5f) + vec2(hashF(k * 3 + 1) - 0.5f, hashF(k * 3 + 2) - 0.5f) * 0.75f;
    }
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        vec2 p(x / cs, y / cs); int cx = int(p.x), cy = int(p.y); float d = 9;
        for (int j = -1; j <= 1; j++) for (int i = -2; i <= 1; i++) {
            int gx = cx + i, gy = cy + j, wx = (gx + cells) % cells, wy = (gy + cells) % cells;
            vec2 q = jit[size_t(wy) * cells + wx] + vec2(gx - wx, gy - wy) - p; d = std::min(d, glm::dot(q, q));
        }
        size_t k = size_t(y) * N + x; float fx = float(x), fy = float(y);
        h[k] = std::sqrt(d) * 0.9f + wrapNoise(fx / 2, fy / 2, 512, 1) * 0.55f + wrapNoise(fx / 8, fy / 8, 128, 2) * 0.40f + wrapNoise(fx / 32, fy / 32, 32, 3) * 0.35f;
        s[k] = wrapNoise(fx / 32, fy / 4, 256, 4) * 0.6f + wrapNoise(fx / 8, fy / 2, 512, 5) * 0.4f;
        b[k] = wrapNoise(fx / 64, fy / 64, 16, 6) * 0.55f + wrapNoise(fx / 16, fy / 16, 64, 7) * 0.45f;
    }
    // Gleichverteilen: dann bedeutet Druck 0.6 genau 60 Prozent bedecktes Papier
    auto equal = [&](std::vector<float>& v) {
        float lo = *std::min_element(v.begin(), v.end()), hi = *std::max_element(v.begin(), v.end());
        std::vector<uint32_t> hist(4096, 0);
        for (float f : v) hist[size_t((f - lo) / (hi - lo) * 4095)]++;
        std::partial_sum(hist.begin(), hist.end(), hist.begin());
        for (float& f : v) f = float(hist[size_t((f - lo) / (hi - lo) * 4095)]) / float(v.size());
    };
    equal(h); equal(s); equal(b);
    std::vector<uint8_t> px(size_t(N) * N * 4);
    for (size_t i = 0; i < h.size(); i++) { px[i * 4] = uint8_t(h[i] * 255); px[i * 4 + 1] = uint8_t(s[i] * 255); px[i * 4 + 2] = uint8_t(b[i] * 255); px[i * 4 + 3] = 255; }
    grain_ = makeTexture(N, N, px.data());
    glBindTexture(GL_TEXTURE_2D, grain_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
}

void Renderer::attribStroke() {
    const GLsizei S = sizeof(Stroke);
    auto a = [&](int i, int n, size_t off) { glEnableVertexAttribArray(i); glVertexAttribPointer(i, n, GL_FLOAT, GL_FALSE, S, (void*)off); glVertexAttribDivisor(i, 1); };
    a(0, 4, 0); a(1, 4, 16); a(2, 4, 32); a(3, 3, 48);
    glEnableVertexAttribArray(4); glVertexAttribPointer(4, 4, GL_UNSIGNED_BYTE, GL_TRUE, S, (void*)60); glVertexAttribDivisor(4, 1);
    glEnableVertexAttribArray(5); glVertexAttribIPointer(5, 4, GL_UNSIGNED_BYTE, S, (void*)64); glVertexAttribDivisor(5, 1);
}
void Renderer::attribSolid() {
    const GLsizei S = sizeof(SolidVertex);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, S, (void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, S, (void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, S, (void*)24);
    glEnableVertexAttribArray(3); glVertexAttribIPointer(3, 4, GL_UNSIGNED_BYTE, S, (void*)28);
}

bool Renderer::init(std::string& err) {
    pStroke_ = link("stroke.vert", "stroke.frag", err);
    pSolid_ = link("solid.vert", "solid.frag", err);
    pPaper_ = link("screen.vert", "paper.frag", err);
    pPost_ = link("screen.vert", "post.frag", err);
    pPic_ = link("picture.vert", "picture.frag", err);
    if (!err.empty()) return false;
    glGenBuffers(1, &uboFrame_); glBindBuffer(GL_UNIFORM_BUFFER, uboFrame_); glBufferData(GL_UNIFORM_BUFFER, sizeof(FrameUbo), nullptr, GL_DYNAMIC_DRAW);
    glGenBuffers(1, &uboBones_); glBindBuffer(GL_UNIFORM_BUFFER, uboBones_); glBufferData(GL_UNIFORM_BUFFER, sizeof(mat4) * 48, nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, uboFrame_); glBindBufferBase(GL_UNIFORM_BUFFER, 1, uboBones_);
    glGenVertexArrays(1, &emptyVao_);
    glGenVertexArrays(1, &dynVaoS_); glGenBuffers(1, &dynVboS_); glBindVertexArray(dynVaoS_); glBindBuffer(GL_ARRAY_BUFFER, dynVboS_); attribStroke();
    glGenVertexArrays(1, &dynVaoV_); glGenBuffers(1, &dynVboV_); glBindVertexArray(dynVaoV_); glBindBuffer(GL_ARRAY_BUFFER, dynVboV_); attribSolid();
    glGenVertexArrays(1, &picVao_); glGenBuffers(1, &picVbo_); glBindVertexArray(picVao_); glBindBuffer(GL_ARRAY_BUFFER, picVbo_);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 20, (void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 20, (void*)12);
    buildGrain();
    return true;
}

void Renderer::resize(int w, int h, float scale) {
    if (w < 16 || h < 16) return;
    if (w == w_ && h == h_ && scale == scale_ && fboMs_) return;
    w_ = w; h_ = h; scale_ = scale; rw_ = int(w * scale); rh_ = int(h * scale);
    if (!fboMs_) {
        glGenFramebuffers(1, &fboMs_); glGenFramebuffers(1, &fboRes_); glGenFramebuffers(1, &fboFin_);
        glGenRenderbuffers(1, &rbCol_); glGenRenderbuffers(1, &rbDepth_); glGenTextures(1, &texRes_); glGenTextures(1, &texFin_);
    }
    GLint maxS = 4; glGetIntegerv(GL_MAX_SAMPLES, &maxS); int samples = std::min(8, int(maxS));
    glBindRenderbuffer(GL_RENDERBUFFER, rbCol_); glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_RGBA8, rw_, rh_);
    glBindRenderbuffer(GL_RENDERBUFFER, rbDepth_); glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_DEPTH_COMPONENT32F, rw_, rh_);
    glBindFramebuffer(GL_FRAMEBUFFER, fboMs_);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rbCol_); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rbDepth_);
    auto tex = [&](GLuint t, GLuint f, int tw, int th) {
        glBindTexture(GL_TEXTURE_2D, t); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, tw, th, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindFramebuffer(GL_FRAMEBUFFER, f); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t, 0);
    };
    tex(texRes_, fboRes_, rw_, rh_); tex(texFin_, fboFin_, w_, h_);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

GpuGeo Renderer::upload(const Geo& g) {
    GpuGeo r; r.strokes = int(g.strokes.size()); r.solids = int(g.solids.size());
    glGenVertexArrays(1, &r.vaoStroke); glGenBuffers(1, &r.vboStroke); glBindVertexArray(r.vaoStroke); glBindBuffer(GL_ARRAY_BUFFER, r.vboStroke);
    glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(g.strokes.size() * sizeof(Stroke)), g.strokes.data(), GL_STATIC_DRAW); attribStroke();
    glGenVertexArrays(1, &r.vaoSolid); glGenBuffers(1, &r.vboSolid); glBindVertexArray(r.vaoSolid); glBindBuffer(GL_ARRAY_BUFFER, r.vboSolid);
    glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(g.solids.size() * sizeof(SolidVertex)), g.solids.data(), GL_STATIC_DRAW); attribSolid();
    if (!g.strokes.empty() || !g.solids.empty()) {
        r.minX = 1e9f; r.maxX = -1e9f;
        for (auto& s : g.strokes) { r.minX = std::min({ r.minX, s.a.x, s.c.x }); r.maxX = std::max({ r.maxX, s.a.x, s.c.x }); }
        for (auto& s : g.solids) { r.minX = std::min(r.minX, s.p.x); r.maxX = std::max(r.maxX, s.p.x); }
    }
    return r;
}
void Renderer::release(GpuGeo& g) {
    glDeleteVertexArrays(1, &g.vaoStroke); glDeleteVertexArrays(1, &g.vaoSolid); glDeleteBuffers(1, &g.vboStroke); glDeleteBuffers(1, &g.vboSolid); g = {};
}

unsigned Renderer::makeTexture(int w, int h, const uint8_t* rgba, bool mip) {
    GLuint t; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mip ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (mip) glGenerateMipmap(GL_TEXTURE_2D);
    return t;
}
void Renderer::updateTexture(unsigned tex, int w, int h, const uint8_t* rgba, int x0, int y0, int x1, int y1, bool mip) {
    x0 = std::max(0, x0); y0 = std::max(0, y0); x1 = std::min(w, x1); y1 = std::min(h, y1);
    if (x1 <= x0 || y1 <= y0) return;
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, w);
    glTexSubImage2D(GL_TEXTURE_2D, 0, x0, y0, x1 - x0, y1 - y0, GL_RGBA, GL_UNSIGNED_BYTE, rgba + (size_t(y0) * w + x0) * 4);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    if (mip) glGenerateMipmap(GL_TEXTURE_2D);
}
void Renderer::dropTexture(unsigned& t) { if (t) glDeleteTextures(1, &t); t = 0; }

void Renderer::setFrame(const FrameInfo& f, int w, int h, bool ui) {
    static FrameUbo u; std::memset(&u, 0, sizeof u);
    u.vp = f.viewProj; u.cam = vec4(f.cam, f.jitter); u.screen = vec4(w, h, f.paperScroll);
    float grainScale = std::max(0.6f, float(h) / 1080.f);
    u.ambTop = vec4(f.ambTop, f.time); u.ambBot = vec4(f.ambBottom, grainScale);
    u.sunDir = vec4(glm::normalize(f.sunDir), 0); u.sunCol = vec4(f.sunCol, 0); u.fog = vec4(f.fogCol, f.fogDensity); u.paper = vec4(f.paper, ui ? 1.f : 0.f);
    for (int i = 0; i < 16; i++) u.zone[i] = vec4(f.zoneFill[i], 0, 0, 0);
    int n = std::min<int>(32, int(f.lights.size())); u.count.x = n;
    for (int i = 0; i < n; i++) { const Light& l = f.lights[size_t(i)]; u.lpos[i] = vec4(l.pos, l.radius); u.lcol[i] = vec4(l.col, l.cosCone); u.ldir[i] = vec4(glm::normalize(l.dir), 0); }
    glBindBuffer(GL_UNIFORM_BUFFER, uboFrame_); glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof u, &u);
}
void Renderer::setBones(const mat4* b, int n) {
    glBindBuffer(GL_UNIFORM_BUFFER, uboBones_); glBufferSubData(GL_UNIFORM_BUFFER, 0, GLsizeiptr(sizeof(mat4)) * std::min(n, 48), b);
}

void Renderer::begin(const FrameInfo& f) {
    drawnStrokes = 0;
    glBindFramebuffer(GL_FRAMEBUFFER, fboMs_); glViewport(0, 0, rw_, rh_);
    glEnable(GL_MULTISAMPLE); glDepthMask(GL_TRUE); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDisable(GL_CULL_FACE); glDisable(GL_BLEND); glDisable(GL_SCISSOR_TEST);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    setFrame(f, rw_, rh_, false);
    mat4 one(1); setBones(&one, 1);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, grain_);
    glDepthMask(GL_FALSE); glUseProgram(pPaper_); glBindVertexArray(emptyVao_); glDrawArrays(GL_TRIANGLES, 0, 3); glDepthMask(GL_TRUE);
}

void Renderer::drawStatic(const GpuGeo& g) {
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, grain_);
    if (g.solids) { glUseProgram(pSolid_); glBindVertexArray(g.vaoSolid); glDrawArrays(GL_TRIANGLES, 0, g.solids); }
    if (g.strokes) {
        glUseProgram(pStroke_); glBindVertexArray(g.vaoStroke); glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, STRIP, g.strokes); glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE); drawnStrokes += g.strokes;
    }
}
void Renderer::drawModel(const GpuGeo& g, const mat4* bones, int n) {
    setBones(bones, n); drawStatic(g); mat4 one(1); setBones(&one, 1);
}
void Renderer::drawDynamic(const std::vector<Stroke>& s, const std::vector<SolidVertex>& v) {
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, grain_);
    if (!v.empty()) {
        glBindBuffer(GL_ARRAY_BUFFER, dynVboV_); glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(v.size() * sizeof(SolidVertex)), v.data(), GL_STREAM_DRAW);
        glUseProgram(pSolid_); glBindVertexArray(dynVaoV_); glDrawArrays(GL_TRIANGLES, 0, GLsizei(v.size()));
    }
    if (!s.empty()) {
        glBindBuffer(GL_ARRAY_BUFFER, dynVboS_); glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(s.size() * sizeof(Stroke)), s.data(), GL_STREAM_DRAW);
        glUseProgram(pStroke_); glBindVertexArray(dynVaoS_); glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, STRIP, GLsizei(s.size())); glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE); drawnStrokes += int(s.size());
    }
}
void Renderer::drawPicture(unsigned tex, const vec3 c[4], vec3 normal) {
    struct V { vec3 p; vec2 t; } v[6] = { {c[0],{0,0}}, {c[1],{1,0}}, {c[2],{1,1}}, {c[0],{0,0}}, {c[2],{1,1}}, {c[3],{0,1}} };
    glBindBuffer(GL_ARRAY_BUFFER, picVbo_); glBufferData(GL_ARRAY_BUFFER, sizeof v, v, GL_STREAM_DRAW);
    glUseProgram(pPic_); glUniform3fv(glGetUniformLocation(pPic_, "uNormal"), 1, &normal.x); glUniform1f(glGetUniformLocation(pPic_, "uAlpha"), 1.f);
    glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, tex); glBindVertexArray(picVao_); glDrawArrays(GL_TRIANGLES, 0, 6); glActiveTexture(GL_TEXTURE0);
}

void Renderer::end(float dim, const Blick& b) {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fboMs_); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fboRes_);
    glBlitFramebuffer(0, 0, rw_, rh_, 0, 0, rw_, rh_, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, fboFin_); glViewport(0, 0, w_, h_); glDisable(GL_DEPTH_TEST);
    glUseProgram(pPost_); glUniform1f(glGetUniformLocation(pPost_, "uDim"), dim); glUniform4f(glGetUniformLocation(pPost_, "uBlick"), b.satt, b.hell, b.rand, b.licht); glUniform3f(glGetUniformLocation(pPost_, "uTon"), b.ton.x, b.ton.y, b.ton.z);
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, texRes_); glBindVertexArray(emptyVao_); glDrawArrays(GL_TRIANGLES, 0, 3); glActiveTexture(GL_TEXTURE0);
}

void Renderer::drawUi(const UiList& ui, float time, float jitter) {
    if (ui.cmds.empty()) return;
    FrameInfo f; f.viewProj = glm::ortho(0.f, float(w_), float(h_), 0.f, -10.f, 10.f); f.time = time; f.jitter = jitter;
    glBindFramebuffer(GL_FRAMEBUFFER, fboFin_); glViewport(0, 0, w_, h_); glDisable(GL_DEPTH_TEST);
    setFrame(f, w_, h_, true); mat4 one(1); setBones(&one, 1);
    glEnable(GL_BLEND); glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    if (!ui.solids.empty()) { glBindBuffer(GL_ARRAY_BUFFER, dynVboV_); glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(ui.solids.size() * sizeof(SolidVertex)), ui.solids.data(), GL_STREAM_DRAW); }
    if (!ui.strokes.empty()) { glBindBuffer(GL_ARRAY_BUFFER, dynVboS_); glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(ui.strokes.size() * sizeof(Stroke)), ui.strokes.data(), GL_STREAM_DRAW); }
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, grain_);
    for (const UiCmd& c : ui.cmds) {
        if (c.clip.z > 0) { glEnable(GL_SCISSOR_TEST); glScissor(int(c.clip.x), h_ - int(c.clip.y + c.clip.w), int(c.clip.z), int(c.clip.w)); } else glDisable(GL_SCISSOR_TEST);
        if (c.type == UiCmd::Solid) { glUseProgram(pSolid_); glBindVertexArray(dynVaoV_); glDrawArrays(GL_TRIANGLES, c.first, c.count); }
        else if (c.type == UiCmd::Strokes) { glUseProgram(pStroke_); glBindVertexArray(dynVaoS_); glDrawArraysInstancedBaseInstance(GL_TRIANGLE_STRIP, 0, STRIP, c.count, GLuint(c.first)); }
        else {
            vec3 p[4] = { {c.rect.x,c.rect.y,0}, {c.rect.x + c.rect.z,c.rect.y,0}, {c.rect.x + c.rect.z,c.rect.y + c.rect.w,0}, {c.rect.x,c.rect.y + c.rect.w,0} }; if (c.frei) for (int k = 0; k < 4; k++) p[k] = vec3(c.ecke[k], 0);
            struct V { vec3 p; vec2 t; } v[6] = { {p[0],{0,0}}, {p[1],{1,0}}, {p[2],{1,1}}, {p[0],{0,0}}, {p[2],{1,1}}, {p[3],{0,1}} };
            glBindBuffer(GL_ARRAY_BUFFER, picVbo_); glBufferData(GL_ARRAY_BUFFER, sizeof v, v, GL_STREAM_DRAW);
            glUseProgram(pPic_); glUniform1f(glGetUniformLocation(pPic_, "uAlpha"), c.alpha);
            glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, c.tex); glBindVertexArray(picVao_); glDrawArrays(GL_TRIANGLES, 0, 6); glActiveTexture(GL_TEXTURE0);
        }
    }
    glDisable(GL_SCISSOR_TEST); glDisable(GL_BLEND);
}

void Renderer::present() {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fboFin_); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glBlitFramebuffer(0, 0, w_, h_, 0, 0, w_, h_, GL_COLOR_BUFFER_BIT, GL_NEAREST); glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

std::vector<uint8_t> Renderer::readFinal() {
    std::vector<uint8_t> px(size_t(w_) * h_ * 4), out(px.size());
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fboFin_); glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadPixels(0, 0, w_, h_, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    for (int y = 0; y < h_; y++) std::memcpy(&out[size_t(y) * w_ * 4], &px[size_t(h_ - 1 - y) * w_ * 4], size_t(w_) * 4);
    for (size_t i = 3; i < out.size(); i += 4) out[i] = 255;
    return out;
}

// Am Rand steckt die Deckkraft schon in der Farbe: wieder herausrechnen, und leere Nachbarn bekommen die Randfarbe (sonst dunkler Saum beim Vergroessern)
unsigned Renderer::freistellen(unsigned fbo, unsigned quelle, int w, int h) {
    if (!pFrei_) {
        const char* vs = "#version 430 core\nvoid main() { vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2); gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0); }";
        const char* fs = "#version 430 core\nlayout(binding = 1) uniform sampler2D uTex; out vec4 oCol;\n"
            "void main() { ivec2 q = ivec2(gl_FragCoord.xy), g = textureSize(uTex, 0) - 1; vec4 c = texelFetch(uTex, q, 0); float a = c.a;\n"
            "if (a < 0.01) for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) c += texelFetch(uTex, clamp(q + ivec2(x, y), ivec2(0), g), 0);\n"
            "oCol = vec4(c.rgb / max(c.a, 0.001), a); }";
        GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(v, 1, &vs, nullptr); glShaderSource(f, 1, &fs, nullptr); glCompileShader(v); glCompileShader(f);
        GLuint p = glCreateProgram(); glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p); glDeleteShader(v); glDeleteShader(f);
        GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok); if (!ok) { char log[2048]; glGetProgramInfoLog(p, 2048, nullptr, log); logLine(std::string("freistellen: ") + log); glDeleteProgram(p); return quelle; }
        pFrei_ = p;
    }
    GLuint neu = makeTexture(w, h, nullptr, false);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, neu, 0); glViewport(0, 0, w, h); glDisable(GL_DEPTH_TEST);
    glUseProgram(pFrei_); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, quelle); glBindVertexArray(emptyVao_); glDrawArrays(GL_TRIANGLES, 0, 3); glActiveTexture(GL_TEXTURE0);
    dropTexture(quelle); return neu;
}

// Kleine Portraets fuer den Verbindungsbaum: dieselbe Kreide, nur in eine Textur
unsigned Renderer::renderToTexture(const FrameInfo& f, int w, int h, const std::function<void()>& draw, bool frei) {
    GLuint fms, fr, rc, rd, tex; GLint ms = 4; if (frei) { glGetIntegerv(GL_MAX_SAMPLES, &ms); ms = std::min(8, int(ms)); }
    glGenFramebuffers(1, &fms); glGenFramebuffers(1, &fr); glGenRenderbuffers(1, &rc); glGenRenderbuffers(1, &rd); glGenTextures(1, &tex);
    glBindRenderbuffer(GL_RENDERBUFFER, rc); glRenderbufferStorageMultisample(GL_RENDERBUFFER, ms, GL_RGBA8, w, h);
    glBindRenderbuffer(GL_RENDERBUFFER, rd); glRenderbufferStorageMultisample(GL_RENDERBUFFER, ms, GL_DEPTH_COMPONENT32F, w, h);
    glBindFramebuffer(GL_FRAMEBUFFER, fms); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rc); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rd);
    glBindTexture(GL_TEXTURE_2D, tex); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindFramebuffer(GL_FRAMEBUFFER, fr); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, fms); glViewport(0, 0, w, h); glClearColor(0, 0, 0, 0);
    glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    setFrame(f, w, h, false); mat4 one(1); setBones(&one, 1);
    if (frei) glEnable(GL_SAMPLE_ALPHA_TO_ONE);      // getroffen heisst deckend, sonst waere die Kreide selbst loechrig
    draw();
    if (frei) glDisable(GL_SAMPLE_ALPHA_TO_ONE);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fms); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fr); glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    if (frei) tex = freistellen(fr, tex, w, h);
    glBindFramebuffer(GL_FRAMEBUFFER, 0); glDeleteFramebuffers(1, &fms); glDeleteFramebuffers(1, &fr); glDeleteRenderbuffers(1, &rc); glDeleteRenderbuffers(1, &rd);
    return tex;
}

// Beim Entwickeln blieb ein Programmlauf einmal komplett schwarz, ohne Fehlermeldung. Darum: nachsehen und die Shader notfalls neu bauen.
bool Renderer::selbstprobe() {
    for (int versuch = 0; versuch < 3; versuch++) {
        FrameInfo f; begin(f); end(1.f); auto p = readFinal(); int hell = 0; for (size_t i = 0; i < p.size(); i += 4 * 997) hell = std::max({ hell, int(p[i]), int(p[i + 1]), int(p[i + 2]) });
        if (hell > 4) return true;
        logLine("Selbstprobe " + std::to_string(versuch + 1) + ": Bild ist schwarz, OpenGL-Fehler " + std::to_string(glGetError()) + ", Shader werden neu gebaut");
        std::string e; unsigned a = link("stroke.vert", "stroke.frag", e), b = link("solid.vert", "solid.frag", e), c = link("screen.vert", "paper.frag", e), d = link("screen.vert", "post.frag", e), g = link("picture.vert", "picture.frag", e);
        if (!e.empty()) return false; for (unsigned q : { pStroke_, pSolid_, pPaper_, pPost_, pPic_ }) glDeleteProgram(q); pStroke_ = a; pSolid_ = b; pPaper_ = c; pPost_ = d; pPic_ = g; fboMs_ = 0; resize(w_, h_, scale_);
    }
    return false;
}
