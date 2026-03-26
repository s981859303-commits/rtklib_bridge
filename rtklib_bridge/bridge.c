#define ENAGPS 1
#define ENACMP 1
#define ENAGLO 1
#define ENAGAL 1
#define NFREQ  3

#include "rtklib.h"
#include <string.h>

extern int showmsg(const char* format, ...) { return 0; }
extern void settspan(gtime_t ts, gtime_t te) {}

typedef struct {
    int sat;
    double P[3];
    double L[3];
    float snr[3];
    char id[8];
    char code[3][8]; // 存放 1C, 2W 等代码
} java_obs_t;

static rtcm_t g_rtcm = { 0 };
static int g_is_initialized = 0;

__declspec(dllexport) int parse_rtcm_frame(unsigned char* buff, int len, java_obs_t* out_obs, int max_obs) {
    if (!g_is_initialized) {
        init_rtcm(&g_rtcm);
        g_rtcm.time = utc2gpst(timeget());
        g_is_initialized = 1;
        // 修改 1：去掉了 Emoji，防止编码警告
        printf("[DLL] RTCM Context Initialized (Static Mode)\n");
    }

    int obs_count = 0;
    int result = 0;

    for (int i = 0; i < len; i++) {
        result = input_rtcm3(&g_rtcm, buff[i]);
        if (result == 1) {
            for (int j = 0; j < g_rtcm.obs.n && j < max_obs; j++) {
                out_obs[j].sat = g_rtcm.obs.data[j].sat;

                // 生成卫星名 (G01)
                satno2id(g_rtcm.obs.data[j].sat, out_obs[j].id);

                for (int f = 0; f < 3; f++) {
                    out_obs[j].P[f] = g_rtcm.obs.data[j].P[f];
                    out_obs[j].L[f] = g_rtcm.obs.data[j].L[f];
                    out_obs[j].snr[f] = (float)(g_rtcm.obs.data[j].SNR[f] * 0.25);

                    // 修改 2：code2obs 只传 1 个参数
                    // 你的 rtklib.h 定义是: char *code2obs(uint8_t code);
                    char* codeStr = code2obs(g_rtcm.obs.data[j].code[f]);

                    if (codeStr) {
                        strcpy(out_obs[j].code[f], codeStr);
                    }
                    else {
                        out_obs[j].code[f][0] = '\0';
                    }
                }
            }
            obs_count = g_rtcm.obs.n;
            break;
        }
    }
    return obs_count;
}