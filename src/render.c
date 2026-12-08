/* ================================================================ GL setup */
static const char *VS =
    "attribute vec2 ap; attribute vec2 at; attribute vec4 ac;\n"
    "uniform vec2 uscr; varying vec2 vt; varying vec4 vc;\n"
    "void main(){ vt=at; vc=ac; gl_Position=vec4(ap.x/uscr.x*2.0-1.0, 1.0-ap.y/uscr.y*2.0, 0.0, 1.0); }\n";
static const char *FS =
    "uniform sampler2D utex; uniform vec4 upost; uniform vec4 upost2; uniform vec4 ubox; uniform vec4 ubc; varying vec2 vt; varying vec4 vc;\n"
    "uniform vec4 ufx0; uniform vec4 ufx1; uniform vec4 ufx2; uniform vec4 ufx3; uniform vec4 ufx4;\n"
    "void main(){\n"
    "  if (upost.w > 3.5) {\n"   /* screen effects: ufx0 sharpen/chroma/pixel/grain, ufx1 scanlines+filter, ufx2 color blind+night, ufx3 time/flags */
    "    vec2 uv = vt; vec2 px = ubox.xy;\n"
    "    if (ufx4.x > 0.0) { float k = ufx4.x, t = ufx4.y;\n"   /* analog horror: ufx4 = intensity, time, glitch burst, tint */
    "      float n = fract(sin(floor(vt.y*240.0)*12.9898+floor(t*24.0)*78.233)*43758.5453);\n"
    "      uv.x += (n-0.5)*0.003*k;\n"
    "      float bd = abs(vt.y-(1.0-fract(t*0.21)));\n"
    "      if (bd < 0.035) uv.x += (0.035-bd)*0.9*k*(n-0.3);\n"
    "      if (ufx4.z > 0.0) { float r = fract(sin(floor(vt.y*18.0)*91.7+floor(t*30.0)*3.1)*4375.5);\n"
    "        if (r < 0.4*ufx4.z) uv.x += (r-0.2)*0.3*ufx4.z; }\n"
    "      uv = clamp(uv, 0.0, 1.0); }\n"
    "    if (ufx0.z > 1.0) { vec2 cell = px*ufx0.z; uv = (floor(uv/cell)+0.5)*cell; }\n"
    "    vec3 c = texture2D(utex, uv).rgb;\n"
    "    if (ufx0.y > 0.0) { vec2 d = (uv-0.5)*ufx0.y*0.012; if (ufx3.y > 0.5) d *= length(uv-0.5)*2.0;\n"
    "      c = vec3(texture2D(utex, uv+d).r, c.g, texture2D(utex, uv-d).b); }\n"
    "    if (ufx0.x > 0.0) { vec2 o = px*max(1.0, ufx0.z);\n"
    "      vec3 n = texture2D(utex, uv+vec2(o.x,0.0)).rgb + texture2D(utex, uv-vec2(o.x,0.0)).rgb + texture2D(utex, uv+vec2(0.0,o.y)).rgb + texture2D(utex, uv-vec2(0.0,o.y)).rgb;\n"
    "      c += (c*4.0-n)*ufx0.x*0.25; }\n"
    "    c = clamp(c, 0.0, 1.0);\n"
    "    if (ufx2.x > 0.5) {\n"
    "      float L = dot(c, vec3(17.8824,43.5161,4.11935)), M = dot(c, vec3(3.45565,27.1554,3.86714)), S = dot(c, vec3(0.0299566,0.184309,1.46709));\n"
    "      float l = L, m = M, q = S;\n"
    "      if (ufx2.x < 1.5) l = 2.02344*M-2.52581*S; else if (ufx2.x < 2.5) m = 0.494207*L+1.24827*S; else q = -0.395913*L+0.801109*M;\n"
    "      vec3 lms = vec3(l,m,q);\n"
    "      vec3 sim = vec3(dot(lms, vec3(0.0809444479,-0.130504409,0.116721066)), dot(lms, vec3(-0.0102485335,0.0540193266,-0.113614708)), dot(lms, vec3(-0.000365296938,-0.00412161469,0.693511405)));\n"
    "      vec3 r = sim; if (ufx2.y < 0.5) { vec3 e = c-sim; r = c+vec3(0.0, 0.7*e.r+e.g, 0.7*e.r+e.b); }\n"
    "      c = mix(c, clamp(r,0.0,1.0), ufx2.z); }\n"
    "    if (ufx1.z > 0.5) { float lu = dot(c, vec3(0.299,0.587,0.114)); vec3 f;\n"
    "      if (ufx1.z < 1.5) f = vec3(lu);\n"
    "      else if (ufx1.z < 2.5) f = vec3(dot(c, vec3(0.393,0.769,0.189)), dot(c, vec3(0.349,0.686,0.168)), dot(c, vec3(0.272,0.534,0.131)));\n"
    "      else if (ufx1.z < 3.5) f = 1.0-c;\n"
    "      else if (ufx1.z < 4.5) f = vec3(0.15,1.0,0.25)*min(1.0, lu*1.9+0.04);\n"
    "      else if (ufx1.z < 5.5) { float k = floor(lu*3.999); f = k < 0.5 ? vec3(0.06,0.22,0.06) : k < 1.5 ? vec3(0.19,0.38,0.19) : k < 2.5 ? vec3(0.55,0.67,0.06) : vec3(0.61,0.74,0.06); }\n"
    "      else if (ufx1.z < 6.5) f = lu < 0.33 ? mix(vec3(0.0,0.0,0.35), vec3(0.6,0.0,0.6), lu/0.33) : lu < 0.66 ? mix(vec3(0.6,0.0,0.6), vec3(1.0,0.35,0.0), (lu-0.33)/0.33) : mix(vec3(1.0,0.35,0.0), vec3(1.0,1.0,0.6), (lu-0.66)/0.34);\n"
    "      else if (ufx1.z < 7.5) f = floor(c*5.0+0.5)/5.0;\n"
    "      else if (ufx1.z < 8.5) f = mix(vec3(0.33,0.1,0.55), vec3(1.0,0.45,0.75), lu) + vec3(0.0,0.35,0.4)*smoothstep(0.6,1.0,lu);\n"
    "      else if (ufx1.z < 9.5) f = vec3(smoothstep(0.25,0.75,lu));\n"
    "      else { float m = max(c.r,max(c.g,c.b)); vec3 s = m > 0.0 ? c/m : c; f = s*(floor(m*4.0+0.5)/4.0); }\n"
    "      c = mix(c, f, ufx1.w); }\n"
    "    if (ufx3.z > 0.0) { float k = ufx3.z; float lu = dot(c, vec3(0.299,0.587,0.114));\n"
    "      vec3 d = mix(vec3(lu), c, 1.0+3.0*k); d = (d-0.5)*(1.0+1.6*k)+0.5;\n"
    "      if (ufx3.w > 0.5 && ufx3.w < 1.5 || ufx3.w > 2.5) d += vec3(0.16,0.05,-0.12)*k;\n"
    "      float lv = mix(12.0, 3.0, k);\n"
    "      if (ufx3.w > 1.5) { float bn = fract(sin(dot(floor(gl_FragCoord.xy/8.0), vec2(12.9898,78.233)))*43758.5453); d = floor(d*lv+bn*0.7)/lv; }\n"
    "      else d = floor(d*lv+0.5)/lv;\n"
    "      c = clamp(d, 0.0, 1.0); }\n"
    "    if (ufx2.w > 0.0) c *= vec3(1.0, 1.0-0.22*ufx2.w, 1.0-0.6*ufx2.w);\n"
    "    if (ufx1.x > 0.0 && mod(floor(gl_FragCoord.y), ufx1.y) < ufx1.y*0.5) c *= 1.0-ufx1.x;\n"
    "    if (ufx4.x > 0.0) { float k = ufx4.x, t = ufx4.y;\n"
    "      vec3 cr = vec3(texture2D(utex, uv+vec2(0.005*k,0.0)).r, c.g, texture2D(utex, uv-vec2(0.005*k,0.0)).b); c = mix(c, cr, 0.85);\n"
    "      float lu = dot(c, vec3(0.299,0.587,0.114));\n"
    "      vec3 tint = ufx4.w < 0.5 ? vec3(0.92,0.95,0.85) : ufx4.w < 1.5 ? vec3(1.0,0.32,0.28) : ufx4.w < 2.5 ? vec3(0.45,1.0,0.5) : vec3(0.55,0.7,1.0);\n"
    "      c = mix(c, vec3(lu)*tint, 0.8*k);\n"
    "      c = (c-0.5)*(1.0+0.6*k)+0.5-0.08*k;\n"
    "      vec2 q = vt-0.5; c *= 1.0-k*smoothstep(0.3,0.8,length(q)*1.25);\n"
    "      if (mod(floor(gl_FragCoord.y), 3.0) < 1.0) c *= 1.0-0.2*k;\n"
    "      float g = fract(sin(dot(gl_FragCoord.xy+t*61.0, vec2(12.9898,78.233)))*43758.5453);\n"
    "      c += (g-0.5)*0.25*k;\n"
    "      float fl = fract(sin(floor(t*9.0)*12.345)*4375.85); if (fl > 0.93) c *= 1.0-0.35*k;\n"
    "      float ln = fract(sin(floor(vt.y*400.0)*7.13+floor(t*20.0))*9123.7); if (ln > 0.996-0.01*ufx4.z) c = mix(c, vec3(0.85), 0.7);\n"
    "      if (ufx4.z > 0.75) c = mix(c, 1.0-c, 0.55); }\n"
    "    if (ufx0.w > 0.0) { float g = fract(sin(dot(gl_FragCoord.xy+ufx3.x*37.0, vec2(12.9898,78.233)))*43758.5453); c += (g-0.5)*ufx0.w; }\n"
    "    gl_FragColor = vec4(clamp(c,0.0,1.0), vc.a); return; }\n"
    "  if (upost.w > 2.5) {\n"   /* separable gaussian blur: ubox.xy = texel step */
    "    vec4 s = texture2D(utex, vt)*0.227;\n"
    "    s += (texture2D(utex, vt+ubox.xy*1.38) + texture2D(utex, vt-ubox.xy*1.38))*0.316;\n"
    "    s += (texture2D(utex, vt+ubox.xy*3.23) + texture2D(utex, vt-ubox.xy*3.23))*0.070;\n"
    "    gl_FragColor = vec4(s.rgb, vc.a); return; }\n"
    "  if (upost.w > 1.5) {\n"
    "    vec2 hs = ubox.xy*0.5; vec2 q = abs(vt-hs) - hs + ubox.z;\n"
    "    float d = length(max(q,0.0)) + min(max(q.x,q.y),0.0) - ubox.z;\n"
    "    float a = clamp(0.5-d, 0.0, 1.0); float inner = clamp(0.5-(d+ubox.w), 0.0, 1.0);\n"
    "    vec4 c = vc; if (ubox.w > 0.0) c = mix(ubc, vc, inner);\n"
    "    gl_FragColor = vec4(c.rgb, c.a*a); return; }\n"
    "  vec4 s=texture2D(utex, vt);\n"
    "  if (upost.w > 0.5) { vec3 c=pow(max(s.rgb, vec3(0.0)), vec3(1.0/upost.x));\n"
    "    c *= upost2.x;\n"
    "    float l=dot(c, vec3(0.299,0.587,0.114)); c=mix(vec3(l), c, upost.y);\n"
    "    float mx=max(c.r,max(c.g,c.b)), mn=min(c.r,min(c.g,c.b));\n"
    "    l=dot(c, vec3(0.299,0.587,0.114)); c=mix(vec3(l), c, 1.0+upost2.y*(1.0-(mx-mn)));\n"
    "    c=(c-0.5)*upost.z+0.5;\n"
    "    c += vec3(upost2.z*0.08, upost2.w*0.06, -upost2.z*0.08);\n"
    "    gl_FragColor=vec4(clamp(c,0.0,1.0), vc.a); }\n"
    "  else gl_FragColor=s*vc; }\n";

/* small shader for everything except full-screen effects: text, shapes and rounded boxes */
static const char *FS_UI =
    "uniform sampler2D utex; uniform vec4 upost; uniform vec4 ubox; uniform vec4 ubc; varying vec2 vt; varying vec4 vc;\n"
    "void main(){\n"
    "  if (upost.w > 1.5) {\n"
    "    vec2 hs = ubox.xy*0.5; vec2 q = abs(vt-hs) - hs + ubox.z;\n"
    "    float d = length(max(q,0.0)) + min(max(q.x,q.y),0.0) - ubox.z;\n"
    "    float a = clamp(0.5-d, 0.0, 1.0); float inner = clamp(0.5-(d+ubox.w), 0.0, 1.0);\n"
    "    vec4 c = vc; if (ubox.w > 0.0) c = mix(ubc, vc, inner);\n"
    "    gl_FragColor = vec4(c.rgb, c.a*a); }\n"
    "  else gl_FragColor = texture2D(utex, vt)*vc; }\n";

static GLuint compile(GLenum type, const char *pre, const char *src) {
    GLuint s = glCreateShader(type);
    const char *parts[2] = {pre, src};
    glShaderSource(s, 2, parts, 0);
    glCompileShader(s);
    GLint ok = 0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[1024]; glGetShaderInfoLog(s, sizeof log, 0, log); LOG("shader error: %s", log); return 0; }
    return s;
}
static void *gp(const char *n) { return eglGetProcAddress(n); }
static GLuint link_prog(const char *vpre, const char *fpre, const char *frag) {
    GLuint vs = compile(GL_VERTEX_SHADER, vpre, VS), fs = compile(GL_FRAGMENT_SHADER, fpre, frag);
    if (!vs || !fs) return 0;
    GLuint p = glCreateProgram();
    glAttachShader(p, vs); glAttachShader(p, fs);
    glBindAttribLocation(p, 0, "ap"); glBindAttribLocation(p, 1, "at"); glBindAttribLocation(p, 2, "ac");
    glLinkProgram(p);
    GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { LOG("link failed"); return 0; }
    return p;
}
/* uniform locations of both programs; the u_* globals always hold those of the program in use */
typedef struct { GLint scr, tex, post, post2, box, bc, fx[5]; } Locs;
static Locs locs[2]; static int prog_is_fx;
static void prog_locs(GLuint p, Locs *l) {
    l->scr = glGetUniformLocation(p, "uscr"); l->tex = glGetUniformLocation(p, "utex"); l->post = glGetUniformLocation(p, "upost");
    l->post2 = glGetUniformLocation(p, "upost2"); l->box = glGetUniformLocation(p, "ubox"); l->bc = glGetUniformLocation(p, "ubc");
    l->fx[0] = glGetUniformLocation(p, "ufx0"); l->fx[1] = glGetUniformLocation(p, "ufx1"); l->fx[2] = glGetUniformLocation(p, "ufx2");
    l->fx[3] = glGetUniformLocation(p, "ufx3"); l->fx[4] = glGetUniformLocation(p, "ufx4");
}
static void use_prog(int fx) {   /* 0 = UI shader, 1 = full-screen effects */
    const Locs *l = &locs[fx];
    u_scr = l->scr; u_tex = l->tex; u_post = l->post; u_post2 = l->post2; u_box = l->box; u_bc = l->bc;
    u_fx0 = l->fx[0]; u_fx1 = l->fx[1]; u_fx2 = l->fx[2]; u_fx3 = l->fx[3]; u_fx4 = l->fx[4];
    glUseProgram(fx ? prog_fx : prog); prog_is_fx = fx;
    glUniform2f(u_scr, SW, SH); glUniform1i(u_tex, 0); glUniform4f(u_post, 1, 1, 1, 0);
    if (fx) glUniform4f(u_post2, 1, 0, 0, 0);
}
static int gl_init(void) {
#define LOADFN(ret, name, args) name = (ret(*) args)gp(#name); if (!name) { LOG("missing GL function %s", #name); return 0; }
    GL_FUNCS(LOADFN)
    glGenVertexArrays = (void (*)(GLsizei, GLuint *))gp("glGenVertexArrays");
    glBindVertexArray = (void (*)(GLuint))gp("glBindVertexArray");
    glBindSampler = (void (*)(GLuint, GLuint))gp("glBindSampler");
    glReadBuffer = (void (*)(GLenum))gp("glReadBuffer");
    const char *ver = (const char *)glGetString(GL_VERSION);
    if (!ver) ver = "";
    const char *ren = (const char *)glGetString(GL_RENDERER);
    s_cpy(gl_version, ver, sizeof gl_version); s_cpy(gl_renderer, ren ? ren : "?", sizeof gl_renderer);
    gl_desktop = !(ver[0] == 'O' && ver[7] == 'E' && ver[8] == 'S');
    const char *p = ver; while (*p && (*p < '0' || *p > '9')) p++;
    int major = *p ? *p - '0' : 2, minor = (p[0] && p[1] == '.' && p[2]) ? p[2] - '0' : 0;
    gl3 = major >= 3;
    LOG("GL: %s (desktop=%d)", ver, gl_desktop);
    const char *vpre, *fpre;
    if (gl_desktop) {
        int core = major > 3 || (major == 3 && minor >= 2);
        vpre = core ? "#version 150\n#define attribute in\n#define varying out\n" : "#version 130\n#define attribute in\n#define varying out\n";
        fpre = core ? "#version 150\n#define varying in\n#define texture2D texture\nout vec4 fragc;\n#define gl_FragColor fragc\n"
                    : "#version 130\n#define varying in\n#define texture2D texture\nout vec4 fragc;\n#define gl_FragColor fragc\n";
    } else {
        vpre = "#version 100\nprecision highp float;\n";
        fpre = "#version 100\nprecision highp float;\n";
    }
    prog = link_prog(vpre, fpre, FS_UI); prog_fx = link_prog(vpre, fpre, FS);
    if (!prog || !prog_fx) return 0;
    prog_locs(prog, &locs[0]); prog_locs(prog_fx, &locs[1]);
    glGenBuffers(1, &vbo); glGenBuffers(1, &hud_vbo);
    if (glGenVertexArrays && glBindVertexArray && (gl_desktop || gl3)) { glGenVertexArrays(1, &vao); glGenVertexArrays(1, &hud_vao); }

    static unsigned char rgba[FONT_W * FONT_H * 4];
    for (int i = 0; i < FONT_W * FONT_H; i++) { rgba[i * 4] = rgba[i * 4 + 1] = rgba[i * 4 + 2] = 255; rgba[i * 4 + 3] = font_atlas[i]; }
    GLint old_tex, old_al, old_rl = 0, old_sr = 0, old_sp = 0, old_pbo = 0, old_act;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &old_act); glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &old_tex); glGetIntegerv(GL_UNPACK_ALIGNMENT, &old_al);
    if (gl3) {
        glGetIntegerv(GL_UNPACK_ROW_LENGTH, &old_rl); glGetIntegerv(GL_UNPACK_SKIP_ROWS, &old_sr);
        glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &old_sp); glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &old_pbo);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0); glPixelStorei(GL_UNPACK_SKIP_ROWS, 0); glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    }
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glGenTextures(1, &tex_atlas); glBindTexture(GL_TEXTURE_2D, tex_atlas);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, FONT_W, FONT_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glGenTextures(1, &tex_frame); glGenTextures(1, &tex_prev);
    glPixelStorei(GL_UNPACK_ALIGNMENT, old_al);
    if (gl3) {
        glPixelStorei(GL_UNPACK_ROW_LENGTH, old_rl); glPixelStorei(GL_UNPACK_SKIP_ROWS, old_sr); glPixelStorei(GL_UNPACK_SKIP_PIXELS, old_sp);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, old_pbo);
    }
    glBindTexture(GL_TEXTURE_2D, old_tex); glActiveTexture(old_act);
    return 1;
}

/* Every state read can make the game's render thread wait for the driver, so only what is really changed is read:
 * the scissor box on frames that clip (state.c) and the read framebuffer on frames that copy the screen. */
static GLint s_prog, s_buf, s_vao, s_act, s_tex, s_samp, s_vp[4], s_bsr, s_bdr, s_bsa, s_bda, s_ber, s_bea, s_dfb, s_rfb, s_rb;
static GLboolean s_blend, s_depth, s_cull, s_scis, s_sten, s_cm[4];
static int rd_saved, vao_ready;
static void vtx_layout(void) {
    glEnableVertexAttribArray(0); glEnableVertexAttribArray(1); glEnableVertexAttribArray(2);
    glVertexAttribPointer(0, 2, GL_FLOAT, 0, sizeof(Vtx), (void *)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, 0, sizeof(Vtx), (void *)8);
    glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vtx), (void *)16);
}
/* call before reading the screen (glReadPixels, glCopyTexSubImage2D) */
static void read_begin(void) {
    if (rd_saved) return;
    rd_saved = 1;
    if (gl3) { glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &s_rfb); glBindFramebuffer(GL_READ_FRAMEBUFFER, 0); }
    if (gl_desktop && glReadBuffer) { glGetIntegerv(GL_READ_BUFFER, &s_rb); glReadBuffer(GL_BACK); }
}
static void gl_begin(void) {
    static int vw, vh;
    glGetIntegerv(GL_CURRENT_PROGRAM, &s_prog); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &s_buf);
    if (vao) glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &s_vao);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &s_act); if (s_act != GL_TEXTURE0) glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &s_tex);
    if (gl3 && glBindSampler) { glGetIntegerv(GL_SAMPLER_BINDING, &s_samp); if (s_samp) glBindSampler(0, 0); }
    glGetIntegerv(GL_VIEWPORT, s_vp);
    glGetIntegerv(GL_BLEND_SRC_RGB, &s_bsr); glGetIntegerv(GL_BLEND_DST_RGB, &s_bdr); glGetIntegerv(GL_BLEND_SRC_ALPHA, &s_bsa);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &s_bda); glGetIntegerv(GL_BLEND_EQUATION_RGB, &s_ber); glGetIntegerv(GL_BLEND_EQUATION_ALPHA, &s_bea);
    s_blend = glIsEnabled(GL_BLEND); s_depth = glIsEnabled(GL_DEPTH_TEST); s_cull = glIsEnabled(GL_CULL_FACE);
    s_scis = glIsEnabled(GL_SCISSOR_TEST); s_sten = glIsEnabled(GL_STENCIL_TEST); glGetBooleanv(GL_COLOR_WRITEMASK, s_cm);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &s_dfb);
    sc_saved = rd_saved = 0;
    /* the game changed its viewport: the window was probably resized */
    if (s_vp[2] != vw || s_vp[3] != vh) { vw = s_vp[2]; vh = s_vp[3]; size_dirty = 1; }

    if (s_dfb || !gl3) glBindFramebuffer(gl3 ? GL_DRAW_FRAMEBUFFER : GL_FRAMEBUFFER, 0);
    glViewport(0, 0, (GLsizei)SW, (GLsizei)SH);
    if (s_depth) glDisable(GL_DEPTH_TEST);
    if (s_cull) glDisable(GL_CULL_FACE);
    if (s_scis) glDisable(GL_SCISSOR_TEST);
    if (s_sten) glDisable(GL_STENCIL_TEST);
    glColorMask(1, 1, 1, 1);
    if (!s_blend) glEnable(GL_BLEND);
    glBlendEquationSeparate(GL_FUNC_ADD, GL_FUNC_ADD);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    use_prog(0);
    if (vao && !vao_ready) {   /* the vertex layout is kept in the VAOs, so it is set up once */
        glBindVertexArray(hud_vao); glBindBuffer(GL_ARRAY_BUFFER, hud_vbo); vtx_layout();
        glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo); vtx_layout();
        vao_ready = 1;
    } else {
        if (vao) glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        if (!vao) vtx_layout();
    }
    glBindTexture(GL_TEXTURE_2D, tex_atlas); cur_tex = tex_atlas;
    nv = 0; clip_on = 0; xf_s = 1; xf_dx = xf_dy = 0;
}
static void gl_end(void) {
    flush();
    if (!vao) { glDisableVertexAttribArray(0); glDisableVertexAttribArray(1); glDisableVertexAttribArray(2); }
    if (vao) glBindVertexArray(s_vao);
    glBindBuffer(GL_ARRAY_BUFFER, s_buf); glUseProgram(s_prog);
    glBindTexture(GL_TEXTURE_2D, s_tex);
    if (gl3 && glBindSampler && s_samp) glBindSampler(0, s_samp);
    if (s_act != GL_TEXTURE0) glActiveTexture(s_act);
    glViewport(s_vp[0], s_vp[1], s_vp[2], s_vp[3]);
    if (sc_saved) glScissor(s_sc[0], s_sc[1], s_sc[2], s_sc[3]);
    if (sc_saved || s_scis) (s_scis ? glEnable : glDisable)(GL_SCISSOR_TEST);
    glBlendFuncSeparate(s_bsr, s_bdr, s_bsa, s_bda); glBlendEquationSeparate(s_ber, s_bea);
    if (!s_blend) glDisable(GL_BLEND);
    if (s_depth) glEnable(GL_DEPTH_TEST);
    if (s_cull) glEnable(GL_CULL_FACE);
    if (s_sten) glEnable(GL_STENCIL_TEST);
    glColorMask(s_cm[0], s_cm[1], s_cm[2], s_cm[3]);
    if (rd_saved) {
        if (gl_desktop && glReadBuffer) glReadBuffer(s_rb);
        if (gl3) glBindFramebuffer(GL_READ_FRAMEBUFFER, s_rfb);
    }
    if (s_dfb || !gl3) glBindFramebuffer(gl3 ? GL_DRAW_FRAMEBUFFER : GL_FRAMEBUFFER, s_dfb);
}
static void flush(void) {
    if (rec_on) {
        if (nv > rec_first) {
            if (nrec < MAXREC) { rec_cur.tex = cur_tex; rec_cur.first = rec_first; rec_cur.count = nv - rec_first; rec[nrec++] = rec_cur; }
            else rec_full = 1;
            rec_first = nv;
        }
        if (nv + 6 > MAXV) { rec_full = 1; nv = rec_first = 0; }   /* does not fit: the caller draws it uncached */
        return;
    }
    if (!nv) return;
    glBufferData(GL_ARRAY_BUFFER, nv * (GLsizeiptr)sizeof(Vtx), vb, GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, nv);
    nv = 0;
}
static void grab(GLuint tex, int *w, int *h) {
    flush(); read_begin();
    glBindTexture(GL_TEXTURE_2D, tex); cur_tex = tex;
    if (*w != (int)SW || *h != (int)SH) {
        *w = (int)SW; *h = (int)SH;
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, *w, *h, 0, GL_RGB, GL_UNSIGNED_BYTE, 0);
        if (tex == tex_prev) prev_valid = 0;
    }
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, *w, *h);
}
static void use_fx(void) { flush(); if (!prog_is_fx) use_prog(1); }
static void use_atlas(void) { flush(); need_tex(tex_atlas); if (prog_is_fx) use_prog(0); else glUniform4f(u_post, 1, 1, 1, 0); }

/* ================================================================ post processing */
static float blur_amt;   /* motion blur strength after transitions / turn scaling */
static void post_process(void) {
    int zooming = zoom_cur > 1.004f;
    int bright = mods[M_BRIGHT].on, color = mods[M_COLOR].on;
    if (zooming || bright || color) {
        use_fx();
        grab(tex_frame, &frame_w, &frame_h);
        float g = (bright ? SV(M_BRIGHT, 0) : 1) * (color ? SV(M_COLOR, 4) : 1);
        float sat = color ? SV(M_COLOR, 0) : 1, con = color ? SV(M_COLOR, 2) : 1;
        glUniform4f(u_post, g, sat, con, 1);
        glUniform4f(u_post2, color ? SV(M_COLOR, 3) : 1, color ? SV(M_COLOR, 1) : 0, color ? SV(M_COLOR, 5) : 0, color ? SV(M_COLOR, 6) : 0);
        glDisable(GL_BLEND);
        float h = 0.5f / zoom_cur;
        quad(0, 0, SW, SH, 0.5f - h, 0.5f + h, 0.5f + h, 0.5f - h, 0xFFFFFFFF);
        flush();
        glEnable(GL_BLEND);
        use_atlas();
    }
    /* motion blur: blend the previous frame on top. "Only while turning" scales it by mouse speed */
    float target = 0;
    if (mods[M_BLUR].on) {
        target = SV(M_BLUR, 0);
        if (SB(M_BLUR, 1)) {
            float mm = mouse_motion; mouse_motion = 0;
            float speed = dt > 0 ? mm / dt : 0;   /* pixels per second */
            target *= clampf(speed * SV(M_BLUR, 2) / 1500.f, 0, 1);
        }
    }
    blur_amt = SB(M_BLUR, 3) ? approach(blur_amt, target, dt, 10) : target;
    if (blur_amt > 0.01f) {
        flush();
        if (prev_valid && prev_w == (int)SW && prev_h == (int)SH) {
            need_tex(tex_prev);
            quad(0, 0, SW, SH, 0, 1, 1, 0, alpha(0xFFFFFFFF, blur_amt));
            flush();
        }
        grab(tex_prev, &prev_w, &prev_h);
        prev_valid = 1;
        use_atlas();
    } else prev_valid = 0;
    if (mods[M_VIGNETTE].on) {
        float a = SV(M_VIGNETTE, 0), sz = SV(M_VIGNETTE, 1); col_t c = SC(M_VIGNETTE, 2);
        col_t o = alpha(c | 0xFF000000, a), z = alpha(c, 0);
        float h = SH * sz, w = SW * sz;
        grad_v(0, 0, SW, h, o, z); grad_v(0, SH - h, SW, h, z, o);
        grad_h(0, 0, w, SH, o, z); grad_h(SW - w, 0, w, SH, z, o);
    }
}
/* two-pass gaussian blur of whatever is on screen, faded in by a (used behind the menu) */
static void blur_background(float radius, float a) {
    if (a <= 0.01f) return;
    use_fx();
    for (int pass = 0; pass < 2; pass++) {
        grab(tex_frame, &frame_w, &frame_h);
        glUniform4f(u_post, 1, 1, 1, 3);
        glUniform4f(u_box, pass ? 0 : radius / SW, pass ? radius / SH : 0, 0, 0);
        quad(0, 0, SW, SH, 0, 1, 1, 0, alpha(0xFFFFFFFF, a));
        flush();
    }
    use_atlas();
}

/* ================================================================ system stats */
static long long parse_ll(const char **p) {
    while (**p == ' ' || **p == '\t') (*p)++;
    long long v = 0; while (**p >= '0' && **p <= '9') { v = v * 10 + (**p - '0'); (*p)++; }
    return v;
}
static float cpu_hist[40], gpu_hist[40]; static int stat_hpos;
static void sample_stats(void) {
#ifdef _WIN32
    long long idle, total;
    if (plat_cpu_times(&idle, &total)) {
        if (cpu_prev_total && total > cpu_prev_total) cpu_pct = 100.f * (1 - (float)(idle - cpu_prev_idle) / (float)(total - cpu_prev_total));
        cpu_prev_total = total; cpu_prev_idle = idle;
    }
    ram_mb = plat_proc_mem_mb();
    gpu_pct = -1;   /* Windows has no simple per-GPU busy counter without PDH */
    if (!plat_battery(&bat_pct, &bat_chg)) bat_pct = -1;
    cpu_hist[stat_hpos] = cpu_pct; gpu_hist[stat_hpos] = gpu_pct; stat_hpos = (stat_hpos + 1) % 40;
    return;
#endif
    char buf[2048];
    if (read_file("/proc/stat", buf, sizeof buf) && s_starts(buf, "cpu ")) {
        const char *p = buf + 4; long long v[8], total = 0;
        for (int i = 0; i < 8; i++) { v[i] = parse_ll(&p); total += v[i]; }
        long long idle = v[3] + v[4];
        if (cpu_prev_total && total > cpu_prev_total) cpu_pct = 100.f * (1 - (float)(idle - cpu_prev_idle) / (float)(total - cpu_prev_total));
        cpu_prev_total = total; cpu_prev_idle = idle;
    }
    if (read_file("/proc/self/status", buf, sizeof buf)) {
        const char *r = s_find(buf, "VmRSS:");
        if (r) { r += 6; ram_mb = (float)parse_ll(&r) / 1024.f; }
    }
    gpu_pct = -1;
    for (int c = 0; c < 3 && gpu_pct < 0; c++) {
        char path[80]; snprintf(path, sizeof path, "/sys/class/drm/card%d/device/gpu_busy_percent", c);
        if (read_file(path, buf, 64)) gpu_pct = parse_f(buf);
    }
    bat_pct = -1;
#ifdef EMBER_ANDROID
    and_battery(&bat_pct, &bat_chg);
#endif
    for (int b = 0; b < 3 && bat_pct < 0; b++) {
        char path[80]; snprintf(path, sizeof path, "/sys/class/power_supply/BAT%d/capacity", b);
        if (read_file(path, buf, 64)) {
            bat_pct = parse_f(buf);
            snprintf(path, sizeof path, "/sys/class/power_supply/BAT%d/status", b);
            read_file(path, buf, 64); bat_chg = s_starts(buf, "Charging") || s_starts(buf, "Full");
        }
    }
    cpu_hist[stat_hpos] = cpu_pct; gpu_hist[stat_hpos] = gpu_pct; stat_hpos = (stat_hpos + 1) % 40;
}

