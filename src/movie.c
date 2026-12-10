/* movie.c — src/movie.h */
#include "movie.h"
#include "gate.h"
#include "com.h"
#include "audio.h"
#include "retail_data.h"

RETAIL_STATIC(0x57cf20, void *, s_graph, );      /* ppv: IGraphBuilder (0: nothing playing) */
RETAIL_STATIC(0x57cf2c, void *, s_mevent, );     /* vtbl +0x24 (0, &code): lead IMediaEvent::WaitForCompletion (1 = EC_COMPLETE) */
RETAIL_STATIC(0x57cf30, void *, s_maudio, );     /* vtbl +0x1c (1/100 dB): lead IBasicAudio::put_Volume */
RETAIL_STATIC(0x57cf34, int32_t, s_is_movie, );  /* nonzero: a movie, 0: a .wma bgm */
RETAIL_STATIC(0x57ce20, char, s_wma_name, [256]);
RETAIL_STATIC(0x9c5a94c, int32_t, s_music_vol, );
RETAIL_STATIC(0x9e9f1fc, int32_t, s_title_idle, );

/* FUN_0040b5f0 */
uint32_t movie_poll(void)
{
    static const int32_t db[10] = { -10000, -5000, -2500, -1800, -1300, -1100, -900, -700, -500, -300 };
    if (s_graph == 0) return 0;
    int32_t *fr = (int32_t *)(void *)g_gate.buf(0x40b5f0u);   /* [0] the event code, [1..10] the table (built on the stack) */
    for (int i = 0; i < 10; i++) fr[1 + i] = db[i];
    COM_FN(com_fn2, s_maudio, 0x1c)(s_maudio, (uint32_t)fr[1 + s_music_vol]);
    COM_FN(com_fn3, s_mevent, 0x24)(s_mevent, 0, (uint32_t)(uintptr_t)fr);
    uint32_t r = (uint32_t)fr[0];
    if (s_is_movie == 0) {
        if (r == 1) r = gc1(0x40b6b3, 0x40b6d0u, (uint32_t)(uintptr_t)s_wma_name);
        return r & ~0xffu;
    }
    if (r == 1) {
        s_title_idle = 0;
        g_bgm_cur = -1;
        r = gc0(0x40b69e, 0x40b550u);
    }
    return (r & ~0xffu) | 1u;
}
