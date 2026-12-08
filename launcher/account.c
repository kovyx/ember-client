/* ================================================================ Microsoft account: does it own Minecraft Bedrock?
 * Sign-in happens on Microsoft's own page in the browser (device code flow), so Ember never sees the password. The
 * tokens are used for this one check and then forgotten: only the gamertag and the answer are saved.
 *
 * Microsoft asks every program for its own app ID, and Mojang has to allow that ID to use the Minecraft services.
 * It is set when building (EMBER_MS_CLIENT_ID); without one Ember says so, and the Microsoft Store does the check. */
#ifndef EMBER_MS_CLIENT_ID
#define EMBER_MS_CLIENT_ID ""
#endif
#ifdef EMBER_TEST_AUTH                                   /* test builds only: a local server that plays Microsoft's part */
#define H_LOGIN EMBER_TEST_AUTH "/login"
#define H_USER EMBER_TEST_AUTH "/user"
#define H_XSTS EMBER_TEST_AUTH "/xsts"
#define H_MC EMBER_TEST_AUTH "/mc"
#else
#define H_LOGIN "https://login.microsoftonline.com"
#define H_USER "https://user.auth.xboxlive.com"
#define H_XSTS "https://xsts.auth.xboxlive.com"
#define H_MC "https://api.minecraftservices.com"
#endif
#define STORE_PAGE "ms-windows-store://pdp/?ProductId=9NBLGGH2JHXJ"
#define NOT_BOUGHT "You haven't bought Minecraft Bedrock on this account"

enum { ACC_OUT, ACC_START, ACC_CODE, ACC_CHECK, ACC_OWNED, ACC_NOT_OWNED, ACC_ERROR };
static volatile int acc_state, acc_run; static char acc_name[64], acc_code[32], acc_url[200], acc_err[240];
static int acc_ready(void) { return sizeof(EMBER_MS_CLIENT_ID) > 1; }
static int acc_busy(void) { return acc_state == ACC_START || acc_state == ACC_CODE || acc_state == ACC_CHECK; }
static void acc_path(char *p, int cap) { snprintf(p, (size_t)cap, "%s/account.cfg", plat_data_dir()); }
static void acc_load(void) {
    char p[600], b[256]; acc_path(p, sizeof p); FILE *f = fopen(p, "r"); if (!f) return;
    int owned = -1;
    while (fgets(b, sizeof b, f)) { b[strcspn(b, "\r\n")] = 0; if (!strncmp(b, "name=", 5)) snprintf(acc_name, sizeof acc_name, "%s", b + 5); else if (!strncmp(b, "owned=", 6)) owned = atoi(b + 6); }
    fclose(f);
    if (owned >= 0) acc_state = owned ? ACC_OWNED : ACC_NOT_OWNED;
}
static void acc_sign_out(void) { char p[600]; acc_path(p, sizeof p); remove(p); acc_run++; acc_state = ACC_OUT; acc_name[0] = 0; }

typedef struct { int run; char js[65536], body[24576], hdr[8192], tok[8000], user[8192], xsts[8192], uhs[128], dev[2048]; } Acc;
static int acc_fail(Acc *a, const char *fmt, int n) {    /* "couldn't check" is never shown as "not bought" */
    if (a->run == acc_run) { snprintf(acc_err, sizeof acc_err, fmt, n); acc_state = ACC_ERROR; LOG("sign-in: %s", acc_err); }
    return 0;
}
static long long json_num(const char *js, const char *key) {
    char k[64]; snprintf(k, sizeof k, "\"%s\"", key); const char *p = strstr(js, k); if (!p) return 0;
    p += strlen(k); while (*p == ' ' || *p == ':' || *p == '"') p++;
    return strtoll(p, 0, 10);
}
static int acc_xsts(Acc *a, const char *rp) {
    snprintf(a->body, sizeof a->body, "{\"Properties\":{\"SandboxId\":\"RETAIL\",\"UserTokens\":[\"%s\"]},\"RelyingParty\":\"%s\",\"TokenType\":\"JWT\"}", a->user, rp);
    return w_http("POST", H_XSTS "/xsts/authorize", "Content-Type: application/json\r\nAccept: application/json\r\n", a->body, a->js, sizeof a->js);
}
static int acc_check(Acc *a) {
    static const char JSON[] = "Content-Type: application/json\r\nAccept: application/json\r\n", FORM[] = "Content-Type: application/x-www-form-urlencoded\r\n";
    static const char NET[] = "Couldn't reach Microsoft. Check your internet connection and try again";
    int st;
    /* 1. a code to type in on Microsoft's page */
    st = w_http("POST", H_LOGIN "/consumers/oauth2/v2.0/devicecode", FORM, "client_id=" EMBER_MS_CLIENT_ID "&scope=XboxLive.signin", a->js, sizeof a->js);
    if (!st) return acc_fail(a, NET, 0);
    char url[200] = "", code[32] = "";
    if (st != 200 || !json_str(a->js, "device_code", a->dev, sizeof a->dev) || !json_str(a->js, "user_code", code, sizeof code) || !json_str(a->js, "verification_uri", url, sizeof url) || strncmp(url, "https://", 8))
        return acc_fail(a, "Microsoft didn't accept Ember's app ID (code %d)", st);
    int wait = (int)json_num(a->js, "interval"); if (wait < 1) wait = 5;
    double end = now_s() + (double)json_num(a->js, "expires_in");
    if (a->run != acc_run) return 0;
    snprintf(acc_code, sizeof acc_code, "%s", code); snprintf(acc_url, sizeof acc_url, "%s", url); acc_state = ACC_CODE;
    /* 2. wait until it was typed in */
    char enc[6200]; w_url_encode(a->dev, enc, sizeof enc);
    snprintf(a->body, sizeof a->body, "grant_type=urn%%3Aietf%%3Aparams%%3Aoauth%%3Agrant-type%%3Adevice_code&client_id=" EMBER_MS_CLIENT_ID "&device_code=%s", enc);
    for (;;) {
        for (int i = 0; i < wait * 10; i++) { plat_sleep_ns(100000000); if (a->run != acc_run) return 0; }
        st = w_http("POST", H_LOGIN "/consumers/oauth2/v2.0/token", FORM, a->body, a->js, sizeof a->js);
        if (a->run != acc_run) return 0;
        if (st == 200 && json_str(a->js, "access_token", a->tok, sizeof a->tok)) break;
        char e[64] = ""; json_str(a->js, "error", e, sizeof e);
        if (!strcmp(e, "slow_down")) wait += 5;
        else if (!strcmp(e, "authorization_declined")) return acc_fail(a, "Sign-in was cancelled", 0);
        else if (!strcmp(e, "expired_token")) return acc_fail(a, "The code ran out. Try again", 0);
        else if (st && strcmp(e, "authorization_pending")) return acc_fail(a, "Microsoft sign-in failed (code %d)", st);
        if (now_s() > end) return acc_fail(a, "The code ran out. Try again", 0);
    }
    acc_state = ACC_CHECK;
    /* 3. Xbox account */
    snprintf(a->body, sizeof a->body, "{\"Properties\":{\"AuthMethod\":\"RPS\",\"SiteName\":\"user.auth.xboxlive.com\",\"RpsTicket\":\"d=%s\"},\"RelyingParty\":\"http://auth.xboxlive.com\",\"TokenType\":\"JWT\"}", a->tok);
    st = w_http("POST", H_USER "/user/authenticate", JSON, a->body, a->js, sizeof a->js);
    if (!st) return acc_fail(a, NET, 0);
    if (st != 200 || !json_str(a->js, "Token", a->user, sizeof a->user)) return acc_fail(a, "Xbox sign-in failed (code %d)", st);
    char name[64] = "";
    if (acc_xsts(a, "http://xboxlive.com") == 200) json_str(a->js, "gtg", name, sizeof name);       /* only for showing the gamertag */
    st = acc_xsts(a, "rp://api.minecraftservices.com/");
    if (!st) return acc_fail(a, NET, 0);
    if (st != 200 || !json_str(a->js, "Token", a->xsts, sizeof a->xsts) || !json_str(a->js, "uhs", a->uhs, sizeof a->uhs)) {
        long long x = json_num(a->js, "XErr");
        return acc_fail(a, x == 2148916233LL ? "This Microsoft account has no Xbox profile yet. Create one at xbox.com, then try again" :
                           x == 2148916235LL ? "Xbox isn't available in this account's country" :
                           x >= 2148916236LL && x <= 2148916238LL ? "This account needs an adult's approval on xbox.com first" : "Xbox sign-in failed (code %d)", st);
    }
    /* 4. Minecraft: what does this account own? */
    snprintf(a->body, sizeof a->body, "{\"identityToken\":\"XBL3.0 x=%s;%s\"}", a->uhs, a->xsts);
    st = w_http("POST", H_MC "/authentication/login_with_xbox", JSON, a->body, a->js, sizeof a->js);
    if (!st) return acc_fail(a, NET, 0);
    if (st == 403) return acc_fail(a, "Mojang hasn't approved Ember's app ID yet, so ownership can't be checked", 0);
    if (st != 200 || !json_str(a->js, "access_token", a->tok, sizeof a->tok)) return acc_fail(a, "Couldn't check your Minecraft account (code %d)", st);
    snprintf(a->hdr, sizeof a->hdr, "Accept: application/json\r\nAuthorization: Bearer %s\r\n", a->tok);
    unsigned r = (unsigned)(long long)(plat_now() * 1e6) ^ (unsigned)time(0) * 2654435761u; char u[200];
    snprintf(u, sizeof u, H_MC "/entitlements/license?requestId=%08x-%04x-4%03x-a%03x-%08x%04x", r, r >> 7 & 0xffff, r >> 3 & 0xfff, r >> 13 & 0xfff, r * 1664525u + 7, r >> 16);
    st = w_http("GET", u, a->hdr, 0, a->js, sizeof a->js);
    if (!st) return acc_fail(a, NET, 0);
    if (st != 200 || !strstr(a->js, "\"items\"")) return acc_fail(a, "Couldn't check what this account owns (code %d)", st);
    int owned = strstr(a->js, "\"game_minecraft_bedrock\"") || strstr(a->js, "\"product_minecraft_bedrock\"");
    if (a->run != acc_run) return 0;
    snprintf(acc_name, sizeof acc_name, "%s", name[0] ? name : "Microsoft account");
    char p[600]; acc_path(p, sizeof p); FILE *f = fopen(p, "w"); if (f) { fprintf(f, "name=%s\nowned=%d\n", acc_name, owned); fclose(f); }
    LOG("sign-in: done, Minecraft Bedrock %s", owned ? "owned" : "not owned");
    acc_state = owned ? ACC_OWNED : ACC_NOT_OWNED;
    return 1;
}
static void *acc_thread(void *u) { Acc *a = u; acc_check(a); volatile char *c = u; for (size_t i = 0; i < sizeof *a; i++) c[i] = 0; free(u); return 0; }
static void acc_sign_in(void) {
    if (!acc_ready() || acc_busy()) return;
    Acc *a = calloc(1, sizeof *a); if (!a) return;
    a->run = ++acc_run; acc_state = ACC_START; acc_err[0] = 0;
    pthread_t t; if (pthread_create(&t, 0, acc_thread, a)) { free(a); acc_state = ACC_OUT; return; }
    pthread_detach(t);
}
