// carsim: 설정 메뉴와 차 값 기록 (그 버전의 cpm.cpp 전체 그대로, HUD 전용 빌드). iDrive 틀(bmw::PluginApp)만 흉내 낸다.
// 표준 입력 한 줄에 명령 하나:
//   tune FILE VALUE    설정 줄 하나 고르기 (진짜 setTune: 파일 쓰기, 테마면 길안내 모양도, 바로 적용 신호)
//   line FILE 1|2      정보 줄 / flip FILE   켜고 끄기
//   cds NAME JSON      차 값 하나가 바뀜 (진짜 콜백 -> 고리 -> carThread -> nexthud.car)
#define CPM_HUD_ONLY 1
extern "C" long carsim_getline(char *, unsigned long);
extern "C" void _exit(int);
#include "cpm.cpp"
namespace bmw {
PluginApp::PluginApp(IDispatcher &, BasicString<char>, unsigned, unsigned, RHMIInterfaceVersion, const Bundle &, const Bundle &) {}
void PluginApp::addHandler(unsigned, const ActionDelegate &) {}
void PluginApp::updateModel(unsigned, bool) {}
bool PluginApp::onInit() { return true; }
}
static CdsDelegate g_cdsSub[64];
static const char *g_subName[64];
static int g_subN;
static bool eq(const char *a, const char *b);
extern "C" {
void carsim_bs(bmw::BasicString<char> *t, const char *s) __asm__("_ZN3bmw11BasicStringIcEC1EPKc");
void carsim_bs(bmw::BasicString<char> *t, const char *s) { t->m_data = (char *)s; }
void carsim_bsd(void *) __asm__("_ZN3bmw11BasicStringIcED1Ev");
void carsim_bsd(void *) {}
void carsim_cds_add(bmw::PluginApp *, bmw::BasicString<char> &n, unsigned, const CdsDelegate &d) __asm__("_ZN3bmw9PluginApp33cdsAddPropertyChangedEventHandlerERNS_11BasicStringIcEEjRKNS_8DelegateIbRKNS1_ItEEvvvEE");
void carsim_cds_add(bmw::PluginApp *, bmw::BasicString<char> &n, unsigned, const CdsDelegate &d) {
  int k = 0;
  while (k < g_subN && g_subName[k] && !eq(g_subName[k], n.m_data)) k++;  // 같은 값을 다시 구독하면 그 자리
  g_subName[k] = n.m_data; g_cdsSub[k] = d;
  if (k == g_subN) g_subN++;
}
void carsim_cds_drop(bmw::PluginApp *, bmw::BasicString<char> &n) __asm__("_ZN3bmw9PluginApp36cdsRemovePropertyChangedEventHandlerERNS_11BasicStringIcEE");
void carsim_cds_drop(bmw::PluginApp *, bmw::BasicString<char> &n) { for (int k = 0; k < g_subN; k++) if (g_subName[k] && eq(g_subName[k], n.m_data)) g_subName[k] = 0; }
void carsim_post(bmw::PluginApp *, void *r, unsigned) __asm__("_ZN3bmw9PluginApp4postEPNS_8RunnableEj");
void carsim_post(bmw::PluginApp *, void *r, unsigned) { typedef void (*Run)(void *); ((Run)(*(void ***)r)[2])(r); }
void *carsim_vt[8] __asm__("_ZTVN3bmw8RunnableE") = { 0, 0, (void *)runNoop, (void *)runNoop, (void *)runNoop, 0, 0, 0 };
}
static bool eq(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; }
extern "C" int main() {
  static bmw::PluginApp *app = (bmw::PluginApp *)malloc(sizeof(bmw::PluginApp));
  g_app = app;
  mkdir(kCfgDir, 0777);
  cdsStart(app);
  static char l[1024];
  while (carsim_getline(l, sizeof l) >= 0) {
    char *w[3] = { l, 0, 0 };
    int n = 1;
    for (char *p = l; *p && n < 3; p++)
      if (*p == ' ') *p = 0, w[n++] = p + 1;
    bool ok = false;
    if (eq(w[0], "tune")) {
      u32 v = 0;
      for (const char *q = w[2]; q && *q >= '0' && *q <= '9'; q++) v = v * 10 + (u32)(*q - '0');
      for (int t = 0; t < kTuneN; t++)
        if (eq(kTunes[t].file, w[1]))
          for (int k = 0; k < tuneCount(t) && !ok; k++)
            if (kTunes[t].val[k] == v) ok = setTune(t, k);
    } else if (eq(w[0], "line")) {
      for (int i = 0; i < kLineN; i++) if (eq(kLines[i].file, w[1])) ok = setLine(kLines[i], (u32)(w[2][0] - '0'));
      for (int i = 0; i < kRLineN; i++) if (eq(kRLines[i].file, w[1])) ok = setLine(kRLines[i], (u32)(w[2][0] - '0'));
    } else if (eq(w[0], "flip")) {
      for (int f = 0; f < kFlipN; f++) if (eq(kFlips[f].file, w[1])) ok = setFlip(f);
    } else if (eq(w[0], "cds")) {
      static u16 u[1024];
      u32 i = 0;
      for (; w[2] && w[2][i] && i < 1023; i++) u[i] = (u16)(unsigned char)w[2][i];
      u[i] = 0;
      const u16 *p = u;
      for (int k = 0; k < g_subN; k++) if (g_subName[k] && eq(g_subName[k], w[1])) ok = g_cdsSub[k].stub(g_cdsSub[k].object, &p);
    }
    if (!ok) { char b[200]; snprintf(b, sizeof b, "carsim: 모르는 메뉴 명령: %s %s %s", w[0], w[1] ? w[1] : "", w[2] ? w[2] : ""); logLine(b); }
  }
  _exit(0);
}
