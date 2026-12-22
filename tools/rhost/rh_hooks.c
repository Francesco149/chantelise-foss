/* rh_hooks.c — port functions (src/) vs retail on IDENTICAL state, inside the running game.
 * Trampoline + gates forked from DioramaEngine's rh_hooks.c (2026-12-08); its README "Hooks" is the long-form reference.
 *
 *   --hook shadow:NAME[@N]   retail runs (authoritative); the port re-runs on the pre-state, every Nth call is compared
 *   --hook replace:NAME      the port runs INSTEAD of retail (hybrid)
 * Hooks rewrite every direct E8 call to the row's VA (a name may own several rows: copies / thunks). A port function never
 * calls its own retail VA. Add a function = pre / post / rep + one row (+ rhost.py VERIFY_HOOKS / HYBRID_HOOKS).
 * Report lines (rhost.py verify / corpus parse them):
 *   hook-result shadow NAME calls=C diverge=D skipped=S compared=K [first: ...]
 *   hook-result replace NAME calls=C
 *
 * STACK-NEUTRAL TRAMPOLINE (DE): retail reads uninitialized stack, so a hook leaves retail's stack as a direct call would.
 * The call site jumps to a per-row entry stub that writes nothing below ESP; the common stub saves the registers, switches
 * to the hook stack [.., HOOK_TOP) (inside the main stack reservation, below retail's live range) for hook_enter (snapshots,
 * or the port itself in replace mode), then enters retail AT THE CALLER'S ESP with only the return slot swapped for the
 * post stub. Post: back to the hook stack, the caller's return address put back into the (now dead) slot, hook_leave (the
 * port on the pre-state + compare, retail's outcome restored), return with retail's EAX / ECX / EDX. Nesting: a stub
 * entered with ESP outside retail's range [RETAIL_STACK_LO, MAIN_STACK_HI) (the hook stack, a worker's) stays there.
 * Replace returns EAX (+ st0 for `fret`), EDX only if the port sets r_edx, else the caller's ECX / EDX.
 *
 * RETAIL CALL GATES (DE): a port function reaches unported retail code through one pointer per retail call site
 * (src/app.h g_app_calls …), bound here to a gate: the callee runs on retail's stack at the ESP retail's own call would
 * have (from the replaced function's entry ESP, pushed as a context, and retail's frame layout at that site: spdelta).
 * The gate calls what a retail call to the callee reaches now (gate_to: rhost's own redirects — the scripted pad poll —
 * and other hooks' stubs honoured). Hooks entered from gated code switch to just below the port's live frames. */
#include "rhost.h"
#include "sysapi.h"
extern uint32_t g_va_input;  /* rhost.c: the input poll a recording calls */
extern uint32_t g_va_tick;   /* rhost.c: rh_call_tick's target */
#include "crt.h"
#include "rng.h"
#include "app.h"
#include "pacer.h"
#include "scene.h"
#include "audio.h"
#include "loader.h"
#include "gate.h"
#include "fade.h"
#include "field.h"
#include "font.h"
#include "title.h"
#include "event.h"
#include "ending.h"
#include "assets.h"
#include "xfile.h"
#include "save.h"
#include "movie.h"
#include "boss.h"
#include "actor.h"
#include "menu.h"
#include "archive.h"
#include "worldmap.h"
#include "ground.h"
#include "ai.h"
#include "shots.h"
#include "mapstart.h"
#include "mapobj.h"
#include "mapload.h"
#include "fieldstep.h"
#include "fieldsys.h"
#include "actorrun.h"
#include "titlemenu.h"
#include "framedraw.h"
#include "fieldhp.h"
#include "overlay.h"
#include "mapscripts.h"
#include "smallbits.h"
#include "quads.h"
#include "text.h"
#include "screens.h"
#include "shops.h"
#include "dbgdraw.h"
#include "glyph.h"
#include "pausedraw.h"
#include "pausepages.h"
#include "teller.h"
#include "maplists.h"
#include "titledraw.h"
#include "crawl.h"
#include "shopdraw.h"
#include "shoptick.h"
#include "fielddraw.h"
#include "fieldpass.h"
#include "actordraw.h"
#include "sundraw.h"
#include "shadows.h"
#include "actorpass.h"
#include "effectpass.h"
#include "posing.h"
#include "skinning.h"
#include "fieldcam.h"
#include "pauseblur.h"
#include "eventdraw.h"
#include "fieldsmall.h"
#include "herstep.h"
#include "herwalk.h"
#include "spellcast.h"
#include "shotspawn.h"
#include "meadow.h"
#include "plains.h"
#include "ruins.h"
#include "caverns.h"
#include "fieldparts.h"
#include "town.h"
#include "hits.h"
#include "effectquads.h"
#include "effecttick.h"
#include "shottick.h"
#include "huddraw.h"
#include "hertick.h"
#include "effectdraw.h"
#include "tables.h"
#include "boot.h"
#include "window.h"
#include "soundstart.h"
#include "statics.h"
#include "d3dxmath.h"
#include "airare.h"
#include "helperfly.h"
#include "lastmaps.h"
#include "ailord.h"
#include "lastmenus.h"
#include "inputpoll.h"
#include "skinforms.h"
#include "hostbits.h"
#include "crt_heap.h"
#include "crt_pure.h"
#include "crt_num.h"
#include "crt_fmt.h"
#include "crt_stdio.h"
#include "crt_init.h"
#include "actorspawn.h"
#include "fieldbits.h"
#include "effects.h"

typedef struct hframe hframe;
typedef struct {
    const char *name; uint32_t va;
    uint8_t pops;                        /* bytes the retail function pops (stdcall / thiscall args) */
    void (*pre)(hframe *);               /* shadow: before retail runs (snapshots) */
    void (*post)(hframe *);              /* shadow: after — the port on the pre-state, compare (NULL: replace only) */
    void (*rep)(hframe *);               /* replace: the port instead of retail (NULL: shadow only) */
    uint8_t fret;                        /* returns a double in st0 */
    uint32_t jsite;                      /* a tail `jmp` (E9) to va redirected too (redirect_calls patches E8 calls only) */
    uint8_t noeax;                       /* retail's EAX is dead (void / only AL set): post_gen doesn't compare it */
    uint8_t entry;                       /* reached through a pointer (no E8 sites): replace writes a jmp at va */
    uint8_t steal;                       /* shadow of an `entry` row: bytes of whole, position-independent instructions (>= 5) at va, run from a copy; the
                                          * entry becomes a jmp to the stub (no call site to redirect) */
    uint32_t orig;                       /* … the copy */
    int mode;                            /* 0 off, 1 shadow, 2 replace */
    uint32_t every;
    long calls, compared, diverge, skipped; char first[256];
} hook_t;
struct hframe {
    hook_t *h;
    uint32_t esp, ret;                   /* ESP at entry (→ the return address), the return address */
    uint32_t eax, ecx, edx;              /* registers at entry */
    uint32_t a[16];                      /* stack arguments at entry */
    uint32_t r_eax, r_edx;               /* results */
    double r_st0;                        /* … and st0 (fret) */
    int cmp;                             /* this call is compared */
    uint32_t aux[20];                     /* per-hook scratch (pre → post) */
};

enum { H_RAND, H_RAND_THUNK, H_RAND01, H_STEP, H_PACER, H_PACE_ACC, H_PACE_MARK, H_LOAD_METER, H_DBG_TEXT, H_SCENE, H_AUDIO, H_LOADER_SCENE, H_LOADER_EVENT, H_LOADER_MAP,
       H_FADE_TICK, H_FADE_DONE, H_FADE_CLOSE, H_FADE_OPEN, H_SCENE_BUSY, H_SCENE_TIMERS, H_LOAD_SCENE, H_LOAD_MAP,
       H_FIELD_TICK, H_BUBBLE_TICK, H_EVT_447490, H_TEX_FREE8, H_FONT_STATS, H_TITLE_BGM,
       H_TIMER_57CE0C, H_EVT_START, H_EVT_45AB70, H_STAFF_START, H_STAFF_DONE, H_FIELD_KIND, H_SLOT_RESET, H_PLAYER_SET, H_TITLE_MENU,
       H_BGM_VOLUME, H_TEX_FREE_GROUP, H_LOAD_TITLE, H_LOAD_OP, H_LOAD_WORLDMAP, H_LOAD_SHOP, H_LOAD_STATUS, H_LOAD_EVENT, H_TEX_RELEASE_ALL,
       H_LOAD_ENDING, H_CHR_SWAP,
       H_MODEL_FREE, H_MODEL_REL, H_MODEL_TREE, H_FRAME_REL, H_HAND_SET, H_MENU_RESET, H_LOAD_EVT_START, H_TEX_FREE_ONE, H_EVT_OPEN, H_EVT_RESET,
       H_MODEL_REC, H_SAVE_LOAD, H_SAVE_VALID, H_SAVE_FRESH, H_FILE_SIZE, H_FONT_MAKE, H_FONT_MENU, H_FONT_MSG, H_EQUIP, H_ITEM_BONUS,
       H_READ_ASSET, H_TEX_LINK, H_TEX_FREE12, H_BGM_PLAY, H_MOVIE_POLL, H_PAUSE_REQ, H_PAUSE_BEGIN, H_PAUSE_REL,
       H_BOSS8, H_BOSS47, H_BOSS15, H_BOSS38, H_BOSS23, H_BOSS31, H_SHAKE, H_FLASH, H_BUB750, H_BUB730, H_MAP_KIND, H_SE_REQ, H_SE_REQ2, H_SE_PLAY, H_WARP, H_BUB_CLOSE, H_STONES, H_FIELD_UNLOAD,
       H_ACTORS, H_PL_TAIL, H_ANIM_SET, H_ANIM_STEP, H_BUB_OPEN, H_FONT_CREATE, H_TREE_FREE, H_TABS, H_TABS2, H_SHOP_LIST, H_PAUSE_INIT, H_FIELD_LOAD,
       H_STAFF_TICK, H_ARCHIVE, H_WM_INIT, H_WM_TICK, H_PAUSE_TICK, H_PROLOGUE, H_FONT_DBG,
       H_TF_WM, H_TF_OP, H_TF_END, H_ASK_RST, H_ASK_OPEN, H_ASK_TICK, H_HAND_MOVE, H_HAND_TICK, H_PHAND, H_EVT_FLAGS, H_DEVOBJ, H_MAPST, H_SAVE_COMMIT, H_MODEL_LOAD, H_FRAME_FREE, H_MESH_FREE, H_LZW, H_LZW_BITS, H_LZW_EXP, H_LZ, H_STACKS, H_WM_DOOR, H_WM_PLACE, H_WM_OPEN, H_PL_FX, H_PROWS, H_EQPAGE, H_SHUFFLE, H_STOCK, H_EVT_TICK, H_ACT_MOVE, H_ACT_THINK, H_CLIPS, H_ACT_DIE,
       H_EVT_PARSE, H_STRPFX, H_DROP, H_COIN, H_BITS, H_KILL1, H_KILL2, H_FREEZE, H_MRS, H_MPROJ, H_GROUND, H_MESHSEL, H_MCLIP, H_TURN, H_AI1, H_AI2, H_AI3, H_AI4, H_AI5,
       H_WALL, H_WALL2, H_AI_41C470, H_AI_41CC80, H_AI_41E840, H_AI_41EC20, H_AI_41F650, H_AI_425DA0, H_AI_425FB0, H_AI_426450, H_AI_426A50, H_AI_427600,
       H_M_CRT_ISCTYPE, H_M_CRT_SETMBCP, H_M_CRT_SYSTEM_CP, H_M_CRT_CP_LCID, H_M_CRT_SET_SBCS, H_M_CRT_SET_SB_UP_LOW, H_M_CRT_INIT_MBCTABLE, H_M_CRT_WINCMDLN, H_M_CRT_SETENVP, H_M_CRT_SETARGV, H_M_CRT_PARSE_CMDLINE, H_M_CRT_ENVIRONMENT, H_M_CRT_IOINIT, H_M_CRT_INITSTDIO, H_M_CRT_ONEXIT, H_M_CRT_ATEXIT, H_M_CRT_ONEXITINIT, H_M_CRT_GETENV, H_M_CRT_TZSET_ONCE, H_M_CRT_TZSET, H_M_CRT_ISINDST, H_M_CRT_CVTDATE,
       H_M_CRT_FOPEN, H_M_CRT_FSOPEN, H_M_CRT_OPENFILE, H_M_CRT_GETSTREAM, H_M_CRT_FCLOSE, H_M_CRT_FREAD, H_M_CRT_FWRITE, H_M_CRT_FTELL, H_M_CRT_FSEEK, H_M_CRT_FGETS, H_M_CRT_FREEBUF, H_M_CRT_FLUSH, H_M_CRT_FILBUF, H_M_CRT_FLSBUF, H_M_CRT_GETBUF, H_M_CRT_SOPEN, H_M_CRT_CLOSE, H_M_CRT_READ, H_M_CRT_WRITE, H_M_CRT_LSEEK, H_M_CRT_ISATTY, H_M_CRT_ALLOC_OSFHND, H_M_CRT_SET_OSFHND, H_M_CRT_FREE_OSFHND, H_M_CRT_GET_OSFHANDLE, H_M_CRT_DOSMAPERR, H_M_CRT_TIME,
       H_M_CRT_OUTPUT, H_M_CRT_WRITE_CHAR, H_M_CRT_WRITE_MULTI_CHAR, H_M_CRT_WRITE_STRING, H_M_CRT_INT_ARG, H_M_CRT_SHORT_ARG, H_M_CRT_INT64_ARG, H_M_CRT_AULLDIV, H_M_CRT_AULLREM, H_M_CRT_SPRINTF, H_M_CRT_SSCANF, H_M_CRT_INPUT, H_M_CRT_HEXTODEC, H_M_CRT_FGETC, H_M_CRT_UN_INC, H_M_CRT_WHITEOUT, H_M_CRT_UNGETC,
       H_M_CRT_ATOF, H_M_CRT_ABSTRACT_CW, H_M_CRT_HW_CW, H_M_CRT_CONTROL87, H_M_CRT_CONTROLFP, H_M_CRT_CEIL, H_M_CRT_FLOOR, H_M_CRT_FRND, H_M_CRT_SETDEFAULTPRECISION, H_M_CRT_CTRLFP, H_M_CRT_FORCDECPT, H_M_CRT_CROPZEROS, H_M_CRT_POSITIVE, H_M_CRT_CFTOE, H_M_CRT_CFTOF, H_M_CRT_CFTOG, H_M_CRT_CFTOE_G, H_M_CRT_CFTOF_G, H_M_CRT_CFLTCVT, H_M_CRT_SHIFT, H_M_CRT_CFLTCVT_INIT, H_M_CRT_FLTIN, H_M_CRT_ZERO_TAIL, H_M_CRT_INC_MAN, H_M_CRT_ROUND_MAN, H_M_CRT_COPY_MAN, H_M_CRT_FILL_ZERO_MAN, H_M_CRT_IS_ZERO_MAN, H_M_CRT_SHR_MAN, H_M_CRT_LD12CVT, H_M_CRT_LD12TOD, H_M_CRT_FPTOSTR, H_M_CRT_FLTOUT, H_M_CRT_DTOLD, H_M_CRT_STRGTOLD12, H_M_CRT_ADDL, H_M_CRT_ADD12, H_M_CRT_SHL12, H_M_CRT_SHR12, H_M_CRT_MTOLD12, H_M_CRT_I10_OUTPUT, H_M_CRT_LD12MUL, H_M_CRT_MULTTENPOW12,
       H_M_CRT_ATOL, H_M_CRT_ATOI, H_M_CRT_SRAND, H_M_CRT_QSORT, H_M_CRT_SHORTSORT, H_M_CRT_SWAP, H_M_CRT_STRDUP, H_M_CRT_SPLITPATH, H_M_CRT_MBSNBCPY, H_M_CRT_ISALPHA, H_M_CRT_ISDIGIT, H_M_CRT_ISSPACE, H_M_CRT_ISALNUM, H_M_CRT_FINITE, H_M_CRT_LOCTOTIME, H_M_CRT_ISMBBLEAD, H_M_CRT_ISMBBTYPE, H_M_CRT_STRNCNT, H_M_CRT_INITTERM, H_M_CRT_STRLEN, H_M_CRT_STRCPY, H_M_CRT_STRNCPY, H_M_CRT_MEMSET, H_M_CRT_MEMCPY, H_M_CRT_MEMMOVE,
       H_M_CRT_MALLOC, H_M_CRT_FREE, H_M_CRT_CALLOC, H_M_CRT_REALLOC, H_M_CRT_MSIZE, H_M_CRT_NEW, H_M_CRT_DELETE, H_M_CRT_NH_MALLOC, H_M_CRT_HEAP_ALLOC, H_M_CRT_HEAP_INIT, H_M_CRT_SBH_HEAP_INIT, H_M_CRT_SBH_FIND_BLOCK, H_M_CRT_SBH_FREE_BLOCK, H_M_CRT_SBH_ALLOC_BLOCK, H_M_CRT_SBH_ALLOC_NEW_REGION, H_M_CRT_SBH_ALLOC_NEW_GROUP, H_M_CRT_SBH_RESIZE_BLOCK,
       H_M_TEXT_DRAWN, H_M_MOVIE_BEGIN, H_M_WMA_BEGIN, H_M_ABOUT_BOX, H_M_GLYPH_FILES,
       H_M_SKIN_BLENDED, H_M_SKIN_SHADER, H_M_SKIN_INDEXED, H_M_SKIN_SOFTWARE, H_M_DRAW_INDEXED, H_M_DRAW_SOFTWARE, H_M_RESET_457C20, H_M_GAME_WINDOW, H_M_MOVIE_FREE, H_M_FONT_FREE,
       H_M_INPUT_POLL, H_M_KEY_FILE, H_M_FONT_NAME, H_M_FONT_GONE, H_M_EXE_FOLDER, H_M_LOADER_SHOP, H_M_LOADER_EXCHANGE, H_M_LOADER_DUNGEON, H_M_LOADER_START_SHOP, H_M_LOADER_START_EXCHANGE, H_M_LOADER_START_DUNGEON,
       H_M_LINE_THROWN, H_M_EXCHANGE_TICK, H_M_DUNGEON_TICK, H_M_OVER_START, H_M_OVER_TICK, H_M_SCENE_LEFT, H_M_ENDING_TICK, H_M_SHOP_ASSETS, H_M_RESULT_ASSETS, H_M_OVER_ASSETS, H_M_OVER_ASSETS_FREE, H_M_TITLE_ASSETS_FREE, H_M_SHOP_STARTED, H_M_DUNGEON_DRAWN, H_M_NEVER,
       H_M_AI_41FAA0, H_M_LORD_STRUCK, H_M_STONE_TAKEN, H_M_FOUND_NOTE, H_M_FOUND_IS, H_M_KIND_38_OVER,
       H_M_MAP_TICK_9, H_M_FOES_KEPT, H_M_MAP_TICK_32, H_M_MAP_TICK_42, H_M_MAP_TICK_43, H_M_KEEPER_TICK, H_M_LORD_GONE, H_M_MAP_TICK_48, H_M_WRAITHS_KEPT, H_M_DUNGEON_CHOICE, H_M_DUNGEON_MENU_RESET, H_M_LIST_MENU_RESET, H_M_KEEPER_STOCK,
       H_M_HELPER_3, H_M_HELPER_1, H_M_HELPER_0, H_M_HELPER_2, H_M_CAST_VOICE, H_M_FISH_PUT,
       H_M_AI_41C900, H_M_AI_41EF40, H_M_AI_425920, H_M_AI_426150, H_M_AI_4273A0,
       H_M_MAT_MUL, H_M_MAT_MUL_TRANSPOSE, H_M_MAT_TRANSPOSE, H_M_MAT_INVERSE, H_M_MAT_SCALING, H_M_MAT_TRANSLATION, H_M_MAT_ROTATION_X, H_M_MAT_ROTATION_Y, H_M_MAT_ROTATION_Z, H_M_MAT_ROTATION_AXIS, H_M_MAT_ROTATION_QUAT, H_M_MAT_SHADOW, H_M_MAT_LOOK_AT, H_M_MAT_PERSPECTIVE, H_M_QUAT_SLERP, H_M_PLANE_NORMALIZE, H_M_PLANE_FROM_POINT, H_M_VEC_NORMALIZE, H_M_VEC_TRANSFORM, H_M_VEC_TRANSFORM_COORD,
       H_M_WIN_MAIN, H_M_WINDOW_MAKE, H_M_WINDOW_PROC, H_M_WINDOWS_NOTE, H_M_WINDOWS_BACK, H_M_WINDOW_NOTED, H_M_WINDOW_PUT_BACK, H_M_DEVICE_MAKE, H_M_CAMERA_RESET, H_M_MODEL_SLOT_INIT, H_M_MODEL_SLOTS_INIT, H_M_INPUT_MAKE, H_M_PAD_FOUND, H_M_PAD_AXIS_FOUND, H_M_INPUT_DROP, H_M_ALL_DROP, H_M_SETTING_SAVE, H_M_SETTINGS_SAVE, H_M_RESTART, H_M_SOUND_MAKE, H_M_SOUND_UNLOAD, H_M_SOUND_DROP, H_M_STATICS_INIT,
       H_M_FISH_LINE, H_M_ITEM_LINE, H_M_CLIPS_LOAD, H_M_TABLES_LOAD, H_M_RNG_SEED, H_M_SAMPLES_RESET, H_M_TITLE_BITS_RESET, H_M_QUADS_RESET, H_M_WORLD_RESET, H_M_SETTINGS_LOAD, H_M_SLOTS_RESET, H_M_STORAGE_SIZE, H_M_STORAGE_OPEN, H_M_FONT_FILES_LOAD,
       H_M_EFFECTS_DRAW, H_M_HER_TICK, H_M_HUD_DRAW, H_M_SHOTS_TICK, H_M_EFFECTS_TICK, H_M_EFFECT_QUADS_FILL, H_M_SHOT_HITS, H_M_TOWN_TICK, H_M_LESSON_NEXT, H_M_LESSON_TALKED, H_M_LESSON_CLEARED, H_M_LESSON_0, H_M_LESSON_1, H_M_LESSON_2, H_M_LESSON_3, H_M_LESSON_4, H_M_LESSON_5, H_M_LESSON_6, H_M_LYING_TAKEN, H_M_PAIR_CLIP, H_M_LIGHT_HIT, H_M_THROWN_TICK, H_M_MARKS_STOOD, H_M_NAME_SHOW, H_M_BUBBLE_AT, H_M_BUBBLE_READ, H_M_FIELD_9DBE614, H_M_SUMMON_COUNT, H_M_CLEAR_9E6F6E8, H_M_HIDDEN_4, H_M_HIDDEN_23, H_M_HIDDEN_14_15, H_M_HIDDEN_12, H_M_HIDDEN_44, H_M_CLIP_TO, H_M_JELLY_ARM, H_M_JELLY_STRUCK, H_M_WYVERN_STRUCK, H_M_CRAB_STRUCK, H_M_HELD_BY, H_M_STILL_STRUCK, H_M_CHEST_HOLDS, H_M_LYING_PUT, H_M_FOUND_BEFORE, H_M_FOUND_HIDDEN, H_M_WARP_ARM, H_M_SHADE_FELL, H_M_SHOP_OPEN, H_M_CHEST_OPENED, H_M_SHOWDOWN_TICK, H_M_PALACE_GATE_TICK, H_M_SHADES_TICK, H_M_LAST_STAIR_TICK, H_M_CRAB_TICK, H_M_STORM_BROOD, H_M_TEMPEST_TICK, H_M_WYVERN_TICK, H_M_GOLEM_TICK, H_M_LORD_BROOD, H_M_LORD_BEATEN, H_M_LORD_ROOM_SET, H_M_LEDGE_PATH_TICK, H_M_STONE_LORD_TICK, H_M_SPIRIT_ROOM_TICK, H_M_TERRACES_TICK, H_M_ASCENT_TICK, H_M_WORM_HALL_TICK, H_M_AMBUSH_TICK, H_M_CLOISTER_TICK, H_M_FAR_SHORE_TICK, H_M_GARDEN_TICK, H_M_CRATES_TICK, H_M_NEST_HALL_TICK, H_M_NINE_MARKS_TICK, H_M_NEST_BRIDGE_TICK, H_M_RUIN_HALL_TICK, H_M_RUIN_GATE_TICK, H_M_PLAINS_TICK, H_M_MEADOW_TICK, H_M_MEADOW_STOCK, H_M_SHOT_SPAWN, H_M_LASTING_START, H_M_SPELL_CAST, H_M_HER_WALK, H_M_FOOTING, H_M_KEPT_OUTSIDE, H_M_AIMED_AT, H_M_BOTH_SIDES, H_M_SIDE_OF, H_M_SHOT_THROWN, H_M_MESH_SHADED, H_M_MAP_TALK_TICK, H_M_GAUGE_FRAME_DRAW, H_M_ACTOR_SIGHTED, H_M_SPELL_LINE, H_M_SEGMENTS_CROSS,
    H_M_EVENT_DRAW, H_M_QUAD_ADD_WHOLE, H_M_PAUSE_BLUR, H_M_VIEW_MADE, H_M_CAMERA_TICK, H_M_PART_POSE, H_M_MESH_SHOW, H_M_MESH_PLAIN, H_M_MESH_SKINNED, H_M_MODEL_POSE, H_M_MODEL_PLACE, H_M_MODEL_SHOW, H_M_PARTS_SHOW, H_M_FRAME_MATRICES, H_M_FRAME_CLEARED, H_M_POSE_ACTOR,
    H_M_DROPS_DRAW, H_M_BOUND_RESET, H_M_BOUND_TEXTURE, H_M_ACTORS_DRAW, H_M_SHADOWS_DRAW, H_M_QUAD_SHADE, H_M_WATER_DRAW, H_M_SUN_DRAW, H_M_FLARE_DRAW, H_M_VIEW_KEPT, H_M_VIEW_SET, H_M_ON_SCREEN, H_M_PROJECTED, H_M_VIEW_SCALE,
    H_M_ACTOR_MODEL_DRAW, H_M_IN_SIGHT, H_M_SHEET_DRAW, H_M_PARTY_DRAW, H_M_OBJECTS_DRAW, H_M_FIELD_DRAW, H_M_WALKERS_DRAW_0, H_M_WALKERS_DRAW_1, H_M_LIGHT_SET, H_M_LIGHT_AGAIN, H_M_MAP_DRAW, H_M_MAP_DRAW_CLEAR, H_M_MAP_BLEND, H_M_MAP_STATES, H_M_MAP_MATERIAL, H_M_MESH_DRAW, H_M_SORT_PAIRS, H_M_FLAT_ACTORS_DRAW, H_M_MAP_PARTS,
    H_M_SHOP_TICK, H_M_SHOP_RESTOCK, H_M_SHOP_SAY, H_M_ITEM_ROOM, H_M_SHOP_DRAW, H_M_PROLOGUE_DRAW, H_M_TITLE_SCREEN_DRAW, H_M_MAP_LIST_DRAW, H_M_EQUIP_BOX_DRAW, H_M_MAP_TELLER_TICK, H_M_ITEM_PAGE_DRAW, H_M_EQUIP_PAGE_DRAW, H_M_MAGIC_PAGE_DRAW, H_M_OPTIONS_PAGE_DRAW, H_M_FISH_PAGE_DRAW,
       H_M_PAUSE_MENU_DRAW, H_M_GLYPH_GET, H_M_GLYPH_TGA, H_M_DBG_DRAW, H_M_MENU_PAGE_1,
       H_M_WINDOW_FRAME, H_M_EXCHANGE_DRAW, H_M_MAP_TELLER_DRAW,
       H_M_FADE_OVER_DRAW, H_M_COUNTER_DRAW, H_M_WORLDMAP_DRAW, H_M_MENU_PAGE_2, H_M_MENU_PAGE_3, H_M_SCREEN_RELEASE,
       H_M_TEXT_DRAW, H_M_TEXT_SHOWN,
       H_M_QUAD_ADD, H_M_QUAD_ADD_MIRRORED, H_M_QUAD_ADD_PIXELS, H_M_QUAD_TURNED, H_M_TEXT_CENTRED, H_M_TEXT_REVEALED, H_M_WIDE_TEXTURE, H_M_SMALL_TEXTURE,
       H_M_QUAD_FLUSH, H_M_TEXT_AT, H_M_FONT_SIZE, H_M_TARGET_BACK, H_M_TARGET_TAKE, H_M_PAIR_LISTED, H_M_ARROW_DRAW,
       H_M_SPEECH_RESET, H_M_NUMBER_DIGITS, H_M_POPUP_ADD, H_M_PARTNER_HIT, H_M_MAP_KIND_1_OPEN, H_M_TABLE_9E0CF38_CLEAR, H_M_PAUSE_WASH,
       H_M_SCREEN_TEXTURES, H_M_WORLDMAP_SHUFFLE, H_M_WORLDMAP_MUSIC, H_M_SLOT_336C_CLEAR, H_M_BANNER_DRAW, H_M_VALUE_5319D4, H_M_DRAW_STATES,
       H_M_LEAVE_MENU_DRAW,
       H_M_SAVE_PLACE, H_M_MAP_KIND_1_RESET, H_M_MAP_KIND_9, H_M_MAP_KIND_16, H_M_MAP_KIND_24, H_M_MAP_KIND_32, H_M_MAP_KIND_41, H_M_MAP_KIND_42,
       H_M_MAP_KIND_43, H_M_MAP_KIND_44, H_M_MAP_KIND_45, H_M_MAP_KIND_46, H_M_MAP_KIND_47,
       H_M_MAP_KIND_26, H_M_MAP_KIND_27, H_M_MAP_KIND_28, H_M_MAP_KIND_29, H_M_MAP_KIND_30, H_M_MAP_KIND_31, H_M_MAP_KIND_34, H_M_MAP_KIND_35,
       H_M_MAP_KIND_36, H_M_MAP_KIND_37, H_M_MAP_KIND_38, H_M_MAP_KIND_40,
       H_M_MAP_KIND_0, H_M_MAP_KIND_1, H_M_MAP_KIND_2, H_M_MAP_KIND_3, H_M_MAP_KIND_4, H_M_MAP_KIND_6, H_M_MAP_KIND_7, H_M_MAP_KIND_8,
       H_M_MAP_KIND_10, H_M_MAP_KIND_11, H_M_MAP_KIND_12, H_M_MAP_KIND_13, H_M_MAP_KIND_14, H_M_MAP_KIND_15, H_M_MAP_KIND_18, H_M_MAP_KIND_19,
       H_M_MAP_KIND_20, H_M_MAP_KIND_21, H_M_MAP_KIND_22, H_M_MAP_KIND_23, H_M_MAP_KIND_33, H_M_MAP_KIND_39,
       H_M_LOADING_DRAW, H_M_PLAYER_RINGS_DRAW, H_M_ITEM_BOX_DRAW, H_M_SPEECH_DRAW, H_M_STAFF_DRAW, H_M_SHARED_TEXTURES_LOAD,
       H_M_ACTOR_HURT, H_M_PLAYER_HURT, H_M_PLAYER_HEAL, H_M_PLAYER_GROW, H_M_NUMBER_SHOW, H_M_ITEM_ADD, H_M_MAP_ACTORS,
       H_M_PATHS_TICK, H_M_PATH_START, H_M_LOADER_BUSY, H_M_LOAD_SCENE_2, H_M_LOAD_SCENE_7, H_M_TITLE_DRAW, H_M_PAIR_9E88928_RESET,
       H_M_PLAYER_OVERLAY, H_M_ITEM_NOTICE, H_M_VALUE_57CDE8, H_M_SCENE_8_DRAW, H_M_CAMERA_SET, H_M_DOWN_NOTICE,
       H_M_TITLE_MENU_TICK, H_M_FRAME_DRAW,
       H_M_AI_423FF0, H_M_AI_423800, H_M_AI_4217E0,
       H_M_AI_421040, H_M_AI_4278C0, H_M_AI_422DB0,
       H_M_AI_424C00, H_M_AI_41D2E0,
       H_M_ACTORS_RUN, H_M_CLIPS_FADE, H_M_AI_422B00, H_M_NOTICE,
       H_M_SCENE_LIFT, H_M_SCENE_ARRIVAL, H_M_SCENE_MAP, H_M_ACTORS_ANIMATE, H_M_MAP_TICK, H_M_FALL_CHECK, H_M_MAP_DONE, H_M_PICKUP_TAKE,
       H_M_FIELD_STEP,
       H_M_TRI_SET, H_M_TRIS_BUILD, H_M_COLLISION_LOAD,
       H_M_MAP_LOAD, H_M_MESHES_RESET, H_M_CHARS_USED, H_M_FLOOR_MASK, H_M_OBJECT_PLACE,
       H_M_OBJECTS_TICK, H_M_MAP_MARKERS, H_M_RECORDS_9CE2834_RESET, H_M_TIMER_57CE0C_RESET,
       H_M_MAP_START, H_M_BOSS_END_RESET, H_M_KILLS_RESET, H_M_RECORDS_RESET, H_M_BUBBLE_RESET, H_M_ACTORS_RESET, H_M_MAP_MESH_LOAD,
       H_X_MESH_INIT, H_X_FRAME_ADD_MESH, H_X_TREE_ADD_ANIM, H_X_FRAME_FIND, H_X_MESH_SKIN, H_X_MESH_LOAD, H_X_TEXTURE_LOAD,
       H_X_FRAME_ADD_CHILD, H_X_TREE_FIND, H_X_XOBJ_PARSE, H_X_XOBJ_ANIMSET, H_X_XOBJ_ANIM, H_X_FRAME_SUM, H_X_FRAME_FARTHEST,
       H_X_MODEL_SHADERS, H_X_MODEL_OPEN, H_X_TREE_INIT, H_X_FRAME_INIT, H_X_FRAME_BIND_BONES, H_X_MODEL_DROP_TREE, H_X_TREE_BOUNDS,
       H_TURN_TO, H_BROOD, H_AI_428D60, H_AI_429410, H_AI_4290D0, H_AI_4295A0,
       H_EFFECT, H_SHOTS, H_SHOT_SERIAL, H_ACTOR_SLOT, H_ACTOR_SPAWN, H_HP_SCALE, H_AI_41BCE0, H_AI_41BEC0, H_AI_428680, H_AI_428970, H_AI_41F380, H_AI_41C0C0, H_AI_426800, H_AI_426C70, H_AI_426EF0, H_AI_41E610, H_AI_41DF10, H_CMD0, H_CMD_LAST = H_CMD0 + 28, H_N };
static hook_t H[H_N];

static void diverged(hook_t *h, const char *fmt, ...)
{
    h->diverge++;
    if (h->diverge == 1) {
        va_list ap; va_start(ap, fmt); vsnprintf(h->first, sizeof h->first, fmt, ap); va_end(ap);
        rh_log("DIVERGE %s f%u: %s\n", h->name, g_frame, h->first);
    }
}

/* ---- the trampoline ---- */
#define HOOK_TOP 0x587f0000u             /* the main thread's hook stack grows down from here */
#define RETAIL_STACK_LO 0x58800000u      /* retail's main-thread stack in use: [RETAIL_STACK_LO, MAIN_STACK_HI) */
#define MAIN_STACK_HI 0x59000000u
#define WHOOK_TOP 0x593f0000u            /* the loader workers' (serialized: DEFER) hook stack */
#define WRETAIL_LO 0x59400000u           /* the workers' retail stack in use: [WRETAIL_LO, WORK_HI) */
#define WORK_HI 0x59800000u
#define A(x) ((uint32_t)(uintptr_t)(x))
static hframe g_hf[1024]; static int g_hd;   /* frame_free recurses per model frame: boss models passed 64 */
static uint8_t g_dbg_save[80];
static volatile uint32_t g_hook_top = HOOK_TOP;   /* lowered while a port function on the hook stack calls into retail */
static volatile uint32_t g_whook_top = WHOOK_TOP; /* … the workers' */
static volatile uint32_t g_e_idx, g_e_eax, g_e_ecx, g_e_edx, g_e_esp, g_e_pops, g_p_eax, g_p_ecx, g_p_edx, g_p_esp, g_jmp, g_r_ret;
static volatile uint32_t g_post_sel;
static volatile uint8_t g_e_fret, g_l_fret;
static volatile double g_p_st0;
#define TCODE_SZ 0x10000u
static uint8_t *g_tcode, *g_tcode_lo, *g_common, *g_post, *g_post_fp;

static void pre_fs(hframe *f);
static void pre_font(hframe *f);
static void pre_quad(hframe *f);
#define FS_FULL_N 400u    /* a full-state row (~0.1 s+ a compare) compares at its own rate this often, then at most every FS_THIN-th call */
#define FS_THIN 600u
static uint32_t cmp_every(const hook_t *h)
{ return (h->pre == pre_fs || h->pre == pre_font || h->pre == pre_quad) && h->every < FS_THIN && (uint32_t)(h->compared - h->skipped) >= FS_FULL_N ? FS_THIN : h->every; }

static uint32_t __cdecl __attribute__((used)) hook_enter(void)
{
    hook_t *h = &H[g_e_idx];
    if (g_hd >= 1024) rh_fatal("hooks: nesting deeper than 1024");
    hframe *f = &g_hf[g_hd++];
    memset(f, 0, sizeof *f);
    f->h = h; f->esp = g_e_esp; f->ret = G32(g_e_esp);
    f->eax = g_e_eax; f->ecx = g_e_ecx; f->edx = g_e_edx;
    memcpy(f->a, (const void *)(uintptr_t)(g_e_esp + 4), sizeof f->a);
    h->calls++;
    if (h->mode == 2) {
        f->r_edx = f->edx;
        h->rep(f);                       /* may call retail through gates (nested hooks reuse the g_e_ / g_p_ slots) */
        G32(f->esp) = f->ret;            /* a gated tail call wrote its return address there */
        g_p_eax = f->r_eax; g_p_edx = f->r_edx; g_e_pops = h->pops; g_e_esp = f->esp; g_e_ecx = f->ecx;
        g_p_st0 = f->r_st0; g_e_fret = h->fret;
        g_hd--;
        return 1;
    }
    uint32_t every = cmp_every(h);
    f->cmp = g_frame >= O.hook_after && (every <= 1 || h->calls % every == 0);
    if (f->cmp && h->pre) h->pre(f);
    g_post_sel = A(h->fret ? g_post_fp : g_post);
    g_jmp = h->orig ? h->orig : h->va;
    return 0;
}
static uint32_t __cdecl __attribute__((used)) hook_leave(void)
{
    hframe fr = g_hf[--g_hd], *f = &fr;   /* a copy: a hook nested in the port's run (post) takes this slot again */
    uint32_t peax = g_p_eax, pecx = g_p_ecx, pedx = g_p_edx, pesp = g_p_esp;
    double pst0 = g_p_st0;
    f->r_eax = peax; f->r_edx = pedx; f->r_st0 = pst0;
    G32(f->esp) = f->ret;                /* the dead slot holds what a direct call leaves there */
    if (f->cmp) { f->h->compared++; f->h->post(f); }
    G32(f->esp) = f->ret;                /* (a port run's gated tail call) */
    g_p_eax = peax; g_p_ecx = pecx; g_p_edx = pedx; g_p_esp = pesp; g_p_st0 = pst0;
    g_l_fret = f->h->fret;
    return f->ret;
}
static uint8_t *e8(uint8_t *p, uint8_t b) { *p = b; return p + 1; }
static uint8_t *e32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); return p + 4; }
#define REL(p, t) e32(p, A(t) - (A(p) + 4))
/* ESP in retail's main range → the hook stack; in a worker's → the workers' hook stack; else (already on a hook stack, the
 * host's) stay, 0x40 below: the post stub's own call must not land on the dead return slot hook_leave writes */
static uint8_t *emit_switch(uint8_t *p)
{
    uint8_t *j1, *j2, *j3, *j4, *d1, *d2;
    p = e8(e8(p, 0x81), 0xFC); p = e32(p, RETAIL_STACK_LO); p = e8(p, 0x72); j1 = p++;   /* cmp esp,LO; jb W */
    p = e8(e8(p, 0x81), 0xFC); p = e32(p, MAIN_STACK_HI); p = e8(p, 0x73); j2 = p++;     /* cmp esp,HI; jae W */
    p = e8(e8(p, 0x8B), 0x25); p = e32(p, A(&g_hook_top)); p = e8(p, 0xEB); d1 = p++;    /* mov esp,[g_hook_top]; jmp done */
    *j1 = *j2 = 0; *j1 = (uint8_t)(p - (j1 + 1)); *j2 = (uint8_t)(p - (j2 + 1));        /* W: */
    p = e8(e8(p, 0x81), 0xFC); p = e32(p, WRETAIL_LO); p = e8(p, 0x72); j3 = p++;        /* cmp esp,WLO; jb stay */
    p = e8(e8(p, 0x81), 0xFC); p = e32(p, WORK_HI); p = e8(p, 0x73); j4 = p++;           /* cmp esp,WHI; jae stay */
    p = e8(e8(p, 0x8B), 0x25); p = e32(p, A(&g_whook_top)); p = e8(p, 0xEB); d2 = p++;   /* mov esp,[g_whook_top]; jmp done */
    *j3 = (uint8_t)(p - (j3 + 1)); *j4 = (uint8_t)(p - (j4 + 1));                       /* stay: */
    p = e8(e8(e8(p, 0x83), 0xEC), 0x40);                                                /* sub esp,40h */
    *d1 = (uint8_t)(p - (d1 + 1)); *d2 = (uint8_t)(p - (d2 + 1));                       /* done: */
    return p;
}
static void build_common(void)
{
    uint8_t *p = g_tcode = g_tcode_lo = VirtualAlloc(NULL, TCODE_SZ, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!p) rh_fatal("hooks: no code page");
    g_common = p;                                                           /* entry: eax, idx saved by the stub */
    p = e8(e8(p, 0x89), 0x0D); p = e32(p, A(&g_e_ecx));                     /* mov [e_ecx],ecx */
    p = e8(e8(p, 0x89), 0x15); p = e32(p, A(&g_e_edx));                     /* mov [e_edx],edx */
    p = e8(e8(p, 0x89), 0x25); p = e32(p, A(&g_e_esp));                     /* mov [e_esp],esp */
    p = emit_switch(p);
    p = e8(p, 0xE8); p = REL(p, hook_enter);                                /* call hook_enter */
    p = e8(e8(p, 0x8B), 0x25); p = e32(p, A(&g_e_esp));                     /* mov esp,[e_esp] */
    p = e8(e8(p, 0x85), 0xC0);                                              /* test eax,eax */
    p = e8(p, 0x75); uint8_t *jrep = p++;                                   /* jnz replaced */
    p = e8(p, 0xA1); p = e32(p, A(&g_post_sel));                            /* mov eax,[post_sel] */
    p = e8(e8(e8(p, 0x89), 0x04), 0x24);                                    /* mov [esp],eax */
    p = e8(e8(p, 0x8B), 0x0D); p = e32(p, A(&g_e_ecx));                     /* mov ecx,[e_ecx] */
    p = e8(e8(p, 0x8B), 0x15); p = e32(p, A(&g_e_edx));                     /* mov edx,[e_edx] */
    p = e8(p, 0xA1); p = e32(p, A(&g_e_eax));                               /* mov eax,[e_eax] */
    p = e8(e8(p, 0xFF), 0x25); p = e32(p, A(&g_jmp));                       /* jmp [g_jmp] */
    *jrep = (uint8_t)(p - (jrep + 1));                                      /* replaced: */
    p = e8(e8(e8(p, 0x8B), 0x0C), 0x24);                                    /* mov ecx,[esp] (the caller's ret) */
    p = e8(e8(p, 0x89), 0x0D); p = e32(p, A(&g_r_ret));                     /* mov [r_ret],ecx */
    p = e8(e8(p, 0x03), 0x25); p = e32(p, A(&g_e_pops));                    /* add esp,[e_pops] */
    p = e8(e8(e8(p, 0x83), 0xC4), 0x04);                                    /* add esp,4 */
    p = e8(p, 0xA1); p = e32(p, A(&g_p_eax));                               /* mov eax,[p_eax] */
    p = e8(e8(p, 0x8B), 0x15); p = e32(p, A(&g_p_edx));                     /* mov edx,[p_edx] */
    p = e8(e8(p, 0x8B), 0x0D); p = e32(p, A(&g_e_ecx));                     /* mov ecx,[e_ecx] (the caller's) */
    p = e8(e8(p, 0x80), 0x3D); p = e32(p, A(&g_e_fret)); p = e8(p, 0);      /* cmp byte [e_fret],0 */
    p = e8(e8(p, 0x74), 0x06);                                              /* je +6 */
    p = e8(e8(p, 0xDD), 0x05); p = e32(p, A(&g_p_st0));                     /* fld qword [p_st0] */
    p = e8(e8(p, 0xFF), 0x25); p = e32(p, A(&g_r_ret));                     /* jmp [r_ret] */
    p = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
    g_post_fp = p;                                                          /* post, fret: pop retail's st0 first */
    p = e8(e8(p, 0xDD), 0x1D); p = e32(p, A(&g_p_st0));                     /* fstp qword [p_st0] */
    p = e8(e8(p, 0xEB), 0x08);                                              /* jmp post (the next 16-byte slot) */
    p = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
    g_post = p;                                                             /* post: retail returned */
    p = e8(p, 0xA3); p = e32(p, A(&g_p_eax));                               /* mov [p_eax],eax */
    p = e8(e8(p, 0x89), 0x0D); p = e32(p, A(&g_p_ecx));                     /* mov [p_ecx],ecx */
    p = e8(e8(p, 0x89), 0x15); p = e32(p, A(&g_p_edx));                     /* mov [p_edx],edx */
    p = e8(e8(p, 0x89), 0x25); p = e32(p, A(&g_p_esp));                     /* mov [p_esp],esp */
    p = emit_switch(p);
    p = e8(p, 0xE8); p = REL(p, hook_leave);                                /* call hook_leave → eax = ret */
    p = e8(e8(p, 0x8B), 0x25); p = e32(p, A(&g_p_esp));                     /* mov esp,[p_esp] */
    p = e8(p, 0xA3); p = e32(p, A(&g_jmp));                                 /* mov [g_jmp],eax */
    p = e8(p, 0xA1); p = e32(p, A(&g_p_eax));                               /* mov eax,[p_eax] */
    p = e8(e8(p, 0x8B), 0x0D); p = e32(p, A(&g_p_ecx));                     /* mov ecx,[p_ecx] */
    p = e8(e8(p, 0x8B), 0x15); p = e32(p, A(&g_p_edx));                     /* mov edx,[p_edx] */
    p = e8(e8(p, 0x80), 0x3D); p = e32(p, A(&g_l_fret)); p = e8(p, 0);      /* cmp byte [l_fret],0 */
    p = e8(e8(p, 0x74), 0x06);                                              /* je +6 */
    p = e8(e8(p, 0xDD), 0x05); p = e32(p, A(&g_p_st0));                     /* fld qword [p_st0] */
    p = e8(e8(p, 0xFF), 0x25); p = e32(p, A(&g_jmp));                       /* jmp [g_jmp] */
    if (g_post - g_post_fp != 16) rh_fatal("hooks: post stub layout");
    g_tcode = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
}
static void *entry_stub(int idx)
{
    uint8_t *s = g_tcode, *p = s;
    if (s + 32 > g_tcode_lo + TCODE_SZ) rh_fatal("hooks: the entry stubs' code page (%u KB) is full at hook %d", TCODE_SZ >> 10, idx);
    p = e8(p, 0xA3); p = e32(p, A(&g_e_eax));                               /* mov [e_eax],eax */
    p = e8(e8(p, 0xC7), 0x05); p = e32(p, A(&g_e_idx)); p = e32(p, (uint32_t)idx);   /* mov dword [e_idx],idx */
    p = e8(p, 0xE9); p = REL(p, g_common);                                  /* jmp common */
    g_tcode = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
    return s;
}

/* shadow of a function reached through pointers: its first `steal` bytes copied (then a jmp back), a jmp to the stub at its entry */
static void entry_detour(hook_t *h, void *stub)
{
    uint8_t *s = g_tcode, *p = s, *v = (uint8_t *)(uintptr_t)h->va;
    if (h->steal < 5 || s + 48 > g_tcode_lo + TCODE_SZ) rh_fatal("hook %s @%08x: no room for the entry detour (steal %u)", h->name, h->va, h->steal);
    memcpy(p, v, h->steal); p += h->steal;
    p = e8(p, 0xE9); p = REL(p, v + h->steal);
    g_tcode = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
    h->orig = A(s);
    v[0] = 0xE9; *(int32_t *)(v + 1) = (int32_t)(A(stub) - (h->va + 5));
}

/* ---- retail call gates ---- */
enum { GC_STEP = 1, GC_PACER, GC_SCENE, GC_AUDIO, GC_LOADER };
static uint32_t g_gc_kind[1024], g_gc_esp[1024]; static int g_gc_n;
static void gc_push(int kind, uint32_t esp) { if (g_gc_n >= 1024) rh_fatal("gates: contexts deeper than 1024"); g_gc_kind[g_gc_n] = kind; g_gc_esp[g_gc_n++] = esp; }
static void gc_pop(void) { g_gc_n--; }
static uint32_t gc_ctx(int kind, const char *what)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != (uint32_t)kind) rh_fatal("gates: %s outside its function (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : 0);
    return g_gc_esp[g_gc_n - 1];
}
/* what a retail call to va reaches now: rhost's redirect (the scripted pad poll) or a hook's stub, else retail's entry (in the
 * standalone an INT3: the trap names the callee). Gates name their callee: the call-site bytes are gone in the standalone and
 * overwritten by entry thunks in the survey. */
static uint32_t gate_to(uint32_t va) { void *h = rh_redirect_target(va); return h ? A(h) : va; }
static long g_gate_calls;
/* call fn with ESP = sp − 4·n at the call (args copied there, ECX = ecx): the callee's entry ESP is sp − 4·n − 4 */
/* A port function called by library code that itself runs on a hook stack (D3DX, through a COM call of the port's: its malloc) was entered there
 * and its handler's frames lie right below: what it calls goes under them, not under the entry */
static uint32_t below_me(uint32_t sp, uint32_t here)
{
    const int mine = (here <= HOOK_TOP && here > HOOK_TOP - 0x100000u && sp <= HOOK_TOP && sp > here - 256) ||
                     (here <= WHOOK_TOP && here > WHOOK_TOP - 0x100000u && sp <= WHOOK_TOP && sp > here - 256);
    return mine ? (here - 512) & ~15u : sp;
}
static uint32_t __attribute__((noinline)) gate_call(uint32_t fn, uint32_t sp, uint32_t ecx, const uint32_t *a, int n)
{
    g_gate_calls++;
    rh_sa_gate(fn);
    uint32_t here, old = g_hook_top, wold = g_whook_top, r;
    __asm__ volatile("mov %%esp, %0" : "=r"(here));
    sp = below_me(sp, here);
    uint32_t top = sp - 4u * (uint32_t)n;
    for (int i = 0; i < n; i++) G32(top + 4u * (uint32_t)i) = a[i];
    if (here <= HOOK_TOP && here > HOOK_TOP - 0x100000u) g_hook_top = (here - 512) & ~15u;
    else if (here <= WHOOK_TOP && here > WHOOK_TOP - 0x100000u) g_whook_top = (here - 512) & ~15u;
    __asm__ volatile(
        "mov %%esp, %%esi\n\t"
        "mov %[top], %%esp\n\t"
        "call *%[fn]\n\t"
        "mov %%esi, %%esp\n\t"
        : "=a"(r), "+c"(ecx) : [top] "r"(top), [fn] "r"(fn) : "esi", "edx", "memory", "cc");
    g_hook_top = old; g_whook_top = wold;
    return r;
}

/* ---- the port's OS / CRT bindings: what retail's imports would hand retail ---- */
static DWORD (WINAPI *r_tgt)(void);
static BOOL (WINAPI *r_qpc)(LARGE_INTEGER *);
static BOOL (WINAPI *r_qpf)(LARGE_INTEGER *);
static VOID (WINAPI *r_sleep)(DWORD);
static BOOL (WINAPI *r_close)(HANDLE);
static uint32_t b_tgt(void) { return r_tgt(); }
static int b_qpc(int64_t *o) { LARGE_INTEGER v; int r = r_qpc(&v); *o = v.QuadPart; return r; }
static int b_qpf(int64_t *o) { LARGE_INTEGER v; int r = r_qpf(&v); *o = v.QuadPart; return r; }
static void b_sleep(uint32_t ms) { r_sleep(ms); }
static int b_close(void *h) { return r_close(h); }

/* ---- FUN_004c2900 rand (+ its thunk j__rand 0x45d540: jmp) vs src/crt.c crt_rand ---- */
static void pre_rand(hframe *f) { f->aux[0] = g_crt_holdrand; }
static void post_rand(hframe *f)
{
    uint32_t r = f->r_eax, hr = g_crt_holdrand;
    g_crt_holdrand = f->aux[0];
    uint32_t p = (uint32_t)crt_rand();
    if (p != r || g_crt_holdrand != hr) diverged(f->h, "seed %08x: retail %u (seed %08x) port %u (seed %08x)", f->aux[0], r, hr, p, g_crt_holdrand);
    g_crt_holdrand = hr;
}
static void rep_rand(hframe *f) { f->r_eax = (uint32_t)crt_rand(); }

/* ---- FUN_0045d550 rand01 (st0) vs src/rng.c ---- */
static void post_rand01(hframe *f)
{
    double r = f->r_st0; uint32_t hr = g_crt_holdrand;
    g_crt_holdrand = f->aux[0];
    double p = rand01();
    if (memcmp(&p, &r, 8) || g_crt_holdrand != hr) diverged(f->h, "seed %08x: retail %.17g port %.17g", f->aux[0], r, p);
    g_crt_holdrand = hr;
}
static void rep_rand01(hframe *f) { f->r_st0 = rand01(); }

/* ---- FUN_0041b7e0 actor_hp_scale (st0): reads only ---- */
static float u2f(uint32_t u);
static void pre_none(hframe *f) { (void)f; }
static void post_hp_scale(hframe *f)
{
    double r = f->r_st0, p = actor_hp_scale();
    if (memcmp(&p, &r, 8)) diverged(f->h, "retail %.17g port %.17g", r, p);
}
static void rep_hp_scale(hframe *f) { f->r_st0 = actor_hp_scale(); }
/* FUN_0046c890 turn_towards (st0): reads its arguments only */
static void post_turn_to(hframe *f)
{
    double r = f->r_st0, p = turn_towards(u2f(f->a[0]), u2f(f->a[1]), u2f(f->a[2]));
    if (memcmp(&p, &r, 8)) diverged(f->h, "%08x to %08x by %08x: retail %.17g port %.17g", f->a[0], f->a[1], f->a[2], r, p);
}
static void rep_turn_to(hframe *f) { f->r_st0 = turn_towards(u2f(f->a[0]), u2f(f->a[1]), u2f(f->a[2])); }

/* ---- FUN_00466030 the logic step vs src/app.c app_step: no frame — its two calls run at the entry ESP, the tail jmp at
 * entry + 4 (the callee's return slot = the step's) ---- */
/* the step's entry ESP: a replaced step's own, or the port pacer's call at 0x4661f9 (depth 8: entry − 0xc) */
static uint32_t step_entry(const char *what)
{
    if (g_gc_n && g_gc_kind[g_gc_n - 1] == GC_STEP) return g_gc_esp[g_gc_n - 1];
    return gc_ctx(GC_PACER, what) - 0xcu;
}
static void b_pad_poll(void) { gate_call(gate_to(0x465850u), step_entry("0x466030"), 0, NULL, 0); }
static void b_scene_update(void) { gate_call(gate_to(0x459170u), step_entry("0x466035"), 0, NULL, 0); }
static uint32_t b_audio_update(void) { return gate_call(gate_to(0x47b790u), step_entry("0x46603a") + 4, 0, NULL, 0); }
static void run_step(void *u) { hframe *f = u; gc_push(GC_STEP, f->esp); f->r_eax = app_step(); gc_pop(); }
/* a full-state shadow cannot roll back host-side effects: a call during which retail created a thread (a loader: rhost's
 * deterministic thread ids and the deferred worker are host state) is not re-run (2026-12-08: title-newgame-rd f1200, the
 * port's re-run made a second loader thread — ThreadId 0x9dc0dd0 0x1003 → 0x1004 — and the extra worker changed the end) */
extern volatile LONG g_threads_created;
/* a full-state shadow cannot roll back host-side effects: threads (rhost runs them), handles (fopen → CreateFile: the port's re-run
 * would take the next fake index, shifting every later one). A call that made either drops its snapshot and counts as skipped
 * (batch 3: evt_45ab70 / title_menu split state that way with 0 divergences reported). Fake-device blocks too (a texture /
 * buffer / surface created or freed: the re-run would Release it twice; --headless only). Not seen: GDI objects (CreateFont), real devices. */
static void pre_fs(hframe *f) { f->aux[0] = (uint32_t)rh_fs_pre(); f->aux[1] = (uint32_t)g_threads_created; f->aux[2] = rh_handles_next(); f->aux[3] = rh_dev_events(); }
static int host_effects(const hframe *f) { return (uint32_t)g_threads_created != f->aux[1] || rh_handles_next() != f->aux[2] || rh_dev_events() != f->aux[3]; }
static void post_step(hframe *f)
{
    if (f->aux[0] && host_effects(f)) { char why[64]; rh_fs_post(NULL, NULL, why, sizeof why); f->aux[0] = 0; }
    if (!f->aux[0]) { f->h->skipped++; return; }
    uint32_t r = f->r_eax;
    char why[256];
    int d = rh_fs_post(run_step, f, why, sizeof why);
    if (d < 0) { f->h->skipped++; return; }
    if (d) diverged(f->h, "%s", why);
    else if (f->r_eax != r) diverged(f->h, "eax retail %08x port %08x", r, f->r_eax);
    f->r_eax = r;
}
static void rep_step(hframe *f) { run_step(f); }

/* ---- FUN_00459170 the scene update vs src/scene.c scene_update: push ebx / esi / edi, every call site at depth 0xc + its
 * arguments (spdelta), so one gate: the callee at entry − 0xc − 4·n. Full-state shadow (sampled) + replace. ---- */
static uint32_t b_scene_call(uint32_t site, uint32_t callee, int n, const uint32_t *a)
{
    char what[16]; snprintf(what, sizeof what, "0x%06x", site);
    return gate_call(gate_to(callee), gc_ctx(GC_SCENE, what) - 0xcu, 0, a, n);
}
static void run_scene(void *u) { hframe *f = u; gc_push(GC_SCENE, f->esp); f->r_eax = (uint32_t)scene_update(); gc_pop(); }
static void post_scene(hframe *f)
{
    if (f->aux[0] && host_effects(f)) { char why[64]; rh_fs_post(NULL, NULL, why, sizeof why); f->aux[0] = 0; }
    if (!f->aux[0]) { f->h->skipped++; return; }
    uint32_t r = f->r_eax;
    char why[256];
    int d = rh_fs_post(run_scene, f, why, sizeof why);
    if (d < 0) { f->h->skipped++; return; }
    if (d) diverged(f->h, "%s", why);
    else if (f->r_eax != r) diverged(f->h, "eax retail %08x port %08x", r, f->r_eax);
    f->r_eax = r;
}
static void rep_scene(hframe *f) { run_scene(f); }

/* ---- FUN_0047b790 the audio update vs src/audio.c audio_update: sub esp,104h + 3 pushes → every call site at depth 0x110
 * + its arguments, but the third sprintf (0x47ba8d: depth 0x138, 3 arguments); the buffer at entry − 0x100. The step
 * reaches it by a tail jmp (0x46603a: jsite). EAX is dead (the pacer's loop drops the step's), so not compared. ---- */
static uint32_t b_audio_call(uint32_t site, uint32_t callee, int n, const uint32_t *a)
{
    char what[16]; snprintf(what, sizeof what, "0x%06x", site);
    uint32_t sp = gc_ctx(GC_AUDIO, what) - (site == 0x47ba8du ? 0x12cu : 0x110u);
    return gate_call(gate_to(callee), sp, 0, a, n);
}
static char *b_audio_buf(void) { return (char *)(uintptr_t)(gc_ctx(GC_AUDIO, "audio buf") - 0x100u); }
static void run_audio(void *u) { hframe *f = u; gc_push(GC_AUDIO, f->esp); f->r_eax = audio_update(); gc_pop(); }
static void post_audio(hframe *f)
{
    if (f->aux[0] && host_effects(f)) { char why[64]; rh_fs_post(NULL, NULL, why, sizeof why); f->aux[0] = 0; }
    if (!f->aux[0]) { f->h->skipped++; return; }
    uint32_t r = f->r_eax;
    char why[256];
    int d = rh_fs_post(run_audio, f, why, sizeof why);
    if (d < 0) { f->h->skipped++; return; }
    if (d) diverged(f->h, "%s", why);
    f->r_eax = r;
}
static void rep_audio(hframe *f) { run_audio(f); }

/* ---- the loader thread entries FUN_00458880 / FUN_004589b0 / FUN_00458960 vs src/loader.c — replace only (they load
 * assets: host-side I/O). No call sites (CreateThread gets the pointer: rhost's thread wrapper calls them) → an entry jmp.
 * Gates on the worker's retail stack: 0x458880 / 0x458960 every site at depth 0 + args (entry), 0x4589b0 at 4 (push esi). */
static uint32_t b_loader_call(uint32_t site, uint32_t callee, int n, const uint32_t *a)
{
    char what[16]; snprintf(what, sizeof what, "0x%06x", site);
    return gate_call(gate_to(callee), gc_ctx(GC_LOADER, what), 0, a, n);
}
static void rep_loader(hframe *f)
{
    hook_t *h = f->h;
    gc_push(GC_LOADER, f->esp - (h == &H[H_LOADER_EVENT] ? 4u : 0u));
    f->r_eax = h == &H[H_LOADER_SCENE] ? loader_scene() : h == &H[H_LOADER_EVENT] ? loader_event() : loader_map();
    gc_pop();
}

/* ---- batch 2 (2026-12-08): small functions behind one shared gate (src/gate.h). A context per port function, keyed by its
 * VA (gc_push(va, entry ESP)); each site's offset = its spdelta depth − 4·n (the callee's args go below that). ---- */
typedef struct { uint32_t site, fn; int32_t off; } gsite;
static const gsite G_SITES[] = {
    { 0x440690u, 0x440690u, 0 }, { 0x440695u, 0x440690u, 0 }, { 0x44069au, 0x440690u, 0 }, { 0x44069fu, 0x440690u, 0 },
    { 0x4406a4u, 0x440690u, -4 },                                  /* the tail jmp: at entry + 4 */
    { 0x4076d3u, 0x4076a0u, 4 }, { 0x407720u, 0x4076a0u, 4 },      /* push esi */
    { 0x4474adu, 0x447490u, 0 }, { 0x4474c6u, 0x447490u, 0xc },    /* the first call's 3 args still pushed */
    { 0x45fff2u, 0x45fff0u, 0 },
    { 0x466536u, 0x4664c0u, 0x104 }, { 0x46654du, 0x4664c0u, 0x104 }, { 0x46656eu, 0x4664c0u, 0x104 },   /* sub esp,100h; push esi */
    /* batch 3 */
    { 0x44742eu, 0x447400u, 0 }, { 0x45ab80u, 0x45ab70u, 0 }, { 0x41b070u, 0x41b070u, 0 }, { 0x41b089u, 0x41b070u, 0 },
    { 0x440602u, 0x4405d0u, 0 }, { 0x440609u, 0x4405d0u, 0 }, { 0x440610u, 0x4405d0u, 0 }, { 0x440617u, 0x4405d0u, 0 },
    { 0x44061eu, 0x4405d0u, 0 }, { 0x440625u, 0x4405d0u, 0 },
    { 0x4376ccu, 0x437690u, 8 }, { 0x46e502u, 0x46e4a0u, 0 },
    { 0x47c541u, 0x47c4f0u, 4 }, { 0x47c546u, 0x47c4f0u, 4 }, { 0x47c600u, 0x47c4f0u, 0 },
    /* the asset loaders: retail pops their 5 arguments late, so later calls go deeper (spdelta depth − 0x14) */
    { 0x45f966u, 0x45f950u, 0 }, { 0x45f981u, 0x45f950u, 0x14 }, { 0x45f99cu, 0x45f950u, 0x28 }, { 0x45f9b7u, 0x45f950u, 0x3c },
    { 0x45f9efu, 0x45f9d0u, 0 }, { 0x45fa0au, 0x45f9d0u, 0x14 }, { 0x45fa25u, 0x45f9d0u, 0x28 }, { 0x45fa40u, 0x45f9d0u, 0x3c },
    { 0x45fa5fu, 0x45f9d0u, 0 }, { 0x45fa7au, 0x45f9d0u, 0x14 }, { 0x45fa95u, 0x45f9d0u, 0x28 }, { 0x45fab0u, 0x45f9d0u, 0x3c },
    { 0x45faceu, 0x45f9d0u, 0 },
    { 0x45fb36u, 0x45fb20u, 0 }, { 0x45fb65u, 0x45fb20u, 0 }, { 0x45fb83u, 0x45fb20u, 0 }, { 0x45fb9eu, 0x45fb20u, 0x14 },
    { 0x45fbb6u, 0x45fb20u, 0x28 },
    { 0x45fd76u, 0x45fd60u, 0 }, { 0x45fd91u, 0x45fd60u, 0x14 }, { 0x45fdacu, 0x45fd60u, 0x28 }, { 0x45fdc7u, 0x45fd60u, 0x3c },
    { 0x45fde5u, 0x45fd60u, 0 },
    { 0x45ff35u, 0x45ff00u, 4 }, { 0x45ff50u, 0x45ff00u, 0x18 }, { 0x45ff9au, 0x45ff00u, 4 }, { 0x45ffb8u, 0x45ff00u, 4 },
    { 0x45ffd3u, 0x45ff00u, 0x18 },
    { 0x45aaaau, 0x45aa90u, 0x10 }, { 0x45aacbu, 0x45aa90u, 0x10 }, { 0x45ab09u, 0x45aa90u, 0x10 }, { 0x45ab49u, 0x45aa90u, 0x10 },
    { 0x461213u, 0x461210u, 4 }, { 0x461221u, 0x461210u, 4 }, { 0x46123bu, 0x461210u, 4 }, { 0x461253u, 0x461210u, 4 },
    { 0x46125du, 0x461210u, 8 }, { 0x461267u, 0x461210u, 0xc }, { 0x461271u, 0x461210u, 0x10 }, { 0x46127bu, 0x461210u, 0x14 },
    { 0x461285u, 0x461210u, 0x18 }, { 0x46128fu, 0x461210u, 0x1c }, { 0x461299u, 0x461210u, 0x20 }, { 0x4612a3u, 0x461210u, 0x24 },
    { 0x4612adu, 0x461210u, 0x28 },
    { 0x45fc4eu, 0x45fc30u, 0x108 }, { 0x45fc69u, 0x45fc30u, 0x11c }, { 0x45fc84u, 0x45fc30u, 0x108 }, { 0x45fc9bu, 0x45fc30u, 0x114 },
    { 0x45fcc1u, 0x45fc30u, 0x108 }, { 0x45fcd5u, 0x45fc30u, 0x114 }, { 0x45fcfbu, 0x45fc30u, 0x108 }, { 0x45fd16u, 0x45fc30u, 0x108 },
    { 0x45fd2du, 0x45fc30u, 0x114 },
    { 0x4606bcu, 0x460690u, 0x104 }, { 0x4606feu, 0x460690u, 0x100 }, { 0x460720u, 0x460690u, 0x100 }, { 0x46073du, 0x460690u, 0x114 },
    /* batch 4 */
    { 0x405533u, 0x405530u, 4 }, { 0x40553au, 0x405530u, 4 }, { 0x40555du, 0x405550u, 0 },
    { 0x405580u, 0x405570u, 8 }, { 0x405586u, 0x405570u, 8 }, { 0x4055aau, 0x405570u, 8 }, { 0x4055fdu, 0x4055c0u, 0xc },
    { 0x47905bu, 0x479030u, -4 },                                  /* the tail jmp: at entry + 4 */
    { 0x45ad69u, 0x45ad60u, 0 }, { 0x45ad6eu, 0x45ad60u, 0 }, { 0x45ad89u, 0x45ad60u, 0 },
    { 0x45e69eu, 0x45e690u, 4 }, { 0x45ffe2u, 0x45ffe0u, 0 },
    { 0x4648bcu, 0x4648b0u, 8 }, { 0x4648cau, 0x4648b0u, 8 }, { 0x4648e5u, 0x4648b0u, 0xc }, { 0x4648edu, 0x4648b0u, 0x10 },
    { 0x4648f9u, 0x4648b0u, 0x14 }, { 0x4648ffu, 0x4648b0u, 0x24 }, { 0x46491cu, 0x4648b0u, 0xc }, { 0x464921u, 0x4648b0u, 0xc },
    { 0x46487du, 0x464830u, 0xc }, { 0x46488eu, 0x464830u, 8 },
    { 0x42fd4bu, 0x42fd40u, 8 }, { 0x42fd51u, 0x42fd40u, 0x14 }, { 0x42fd5du, 0x42fd40u, 0x18 },
    { 0x405e7fu, 0x405e60u, 4 }, { 0x405eb0u, 0x405e60u, 4 },
    { 0x406365u, 0x406310u, 4 }, { 0x406399u, 0x406310u, 4 }, { 0x4063a2u, 0x406310u, 4 }, { 0x4063c1u, 0x406310u, 4 },
    { 0x4061a9u, 0x406150u, 4 }, { 0x40620au, 0x406150u, 4 },
    { 0x46e191u, 0x46e070u, 0x28 },
    /* read_asset: sub esp,204h + 4 pushes = 0x214; the not-found path's wsprintfA args are still pushed at 0x45e3d1 (cdecl: spdelta
     * takes the indirect call for a stdcall one) */
    { 0x45e310u, 0x45e2e0u, 0x214 }, { 0x45e31eu, 0x45e2e0u, 0x218 }, { 0x45e37au, 0x45e2e0u, 0x214 }, { 0x45e3a7u, 0x45e2e0u, 0x214 },
    { 0x45e3d1u, 0x45e2e0u, 0x220 }, { 0x45e406u, 0x45e2e0u, 0x214 }, { 0x45e44bu, 0x45e2e0u, 0x214 }, { 0x45e457u, 0x45e2e0u, 0x218 },
    { 0x45e45du, 0x45e2e0u, 0x228 }, { 0x45e493u, 0x45e2e0u, 0x214 }, { 0x45e499u, 0x45e2e0u, 0x214 },
    { 0x45e1d8u, 0x45e1b0u, 0x200 }, { 0x45e212u, 0x45e1b0u, 0x200 },
    { 0x47b60du, 0x47b5e0u, 0x10c }, { 0x47b678u, 0x47b5e0u, 0x10c },
    { 0x40b69eu, 0x40b5f0u, 0x2c }, { 0x40b6b3u, 0x40b5f0u, 0x2c },
    { 0x458f36u, 0x458f20u, 0x100 }, { 0x458f59u, 0x458f20u, 0x118 }, { 0x458f7cu, 0x458f20u, 0x130 }, { 0x458fa2u, 0x458f20u, 0x100 },
    { 0x458fc5u, 0x458f20u, 0x118 }, { 0x4590bdu, 0x458f20u, 0x100 }, { 0x4590cfu, 0x458f20u, 0x100 }, { 0x4590f8u, 0x458f20u, 0x100 },
    { 0x45910fu, 0x458f20u, 0x100 }, { 0x459114u, 0x458f20u, 0x100 }, { 0x459119u, 0x458f20u, 0x100 }, { 0x45911eu, 0x458f20u, 0x100 },
    /* batch 5 */
    { 0x43f2bbu, 0x43f270u, 0x14 }, { 0x43f345u, 0x43f270u, 0x14 }, { 0x43f451u, 0x43f270u, 0x14 }, { 0x43f493u, 0x43f270u, 0x14 },
    { 0x43f4a1u, 0x43f270u, 0x14 }, { 0x43f4aeu, 0x43f270u, 0x14 }, { 0x43f4b3u, 0x43f270u, 0x14 }, { 0x43f4ccu, 0x43f270u, 0x14 },
    { 0x43f4d4u, 0x43f270u, 0x14 }, { 0x43f4feu, 0x43f270u, 0x14 }, { 0x43f514u, 0x43f270u, 0x18 }, { 0x43f51bu, 0x43f270u, 0x28 },
    { 0x43f549u, 0x43f270u, 0x14 }, { 0x43f56au, 0x43f270u, 0x14 }, { 0x43f5d0u, 0x43f270u, 0x14 }, { 0x43f5d9u, 0x43f270u, 0x14 },
    { 0x43f5deu, 0x43f270u, 0x14 }, { 0x43f5f7u, 0x43f270u, 0x14 }, { 0x43f5ffu, 0x43f270u, 0x14 }, { 0x43f741u, 0x43f620u, 0xc },
    { 0x43f780u, 0x43f620u, 0xc }, { 0x43f796u, 0x43f620u, 0x10 }, { 0x43f79du, 0x43f620u, 0x20 }, { 0x43f7a7u, 0x43f620u, 0x28 },
    { 0x43f7d6u, 0x43f620u, 0xc }, { 0x43f806u, 0x43f620u, 0xc }, { 0x43f880u, 0x43f620u, 0xc }, { 0x43f88cu, 0x43f620u, 0xc },
    { 0x43f895u, 0x43f620u, 0xc }, { 0x43f89au, 0x43f620u, 0xc }, { 0x43f8a7u, 0x43f620u, 0xc }, { 0x43f8bbu, 0x43f620u, 0x10 },
    { 0x43f8c4u, 0x43f620u, 0x10 }, { 0x43f91au, 0x43f8d0u, 0x10 }, { 0x43f9a3u, 0x43f8d0u, 0x10 }, { 0x43fab4u, 0x43f8d0u, 0x10 },
    { 0x43fadau, 0x43f8d0u, 0x10 }, { 0x43faf0u, 0x43f8d0u, 0x14 }, { 0x43fafau, 0x43f8d0u, 0x24 }, { 0x43fb28u, 0x43f8d0u, 0x10 },
    { 0x43fb57u, 0x43f8d0u, 0x10 }, { 0x43fbd6u, 0x43f8d0u, 0x10 }, { 0x43fc02u, 0x43f8d0u, 0x10 }, { 0x43fc0bu, 0x43f8d0u, 0x10 },
    { 0x43fc10u, 0x43f8d0u, 0x10 }, { 0x43fc33u, 0x43f8d0u, 0x10 }, { 0x43fc45u, 0x43f8d0u, 0x10 }, { 0x43fc8au, 0x43fc60u, 8 },
    { 0x43fd0fu, 0x43fc60u, 0xc }, { 0x43fe08u, 0x43fc60u, 8 }, { 0x43fe53u, 0x43fc60u, 8 }, { 0x43fe5bu, 0x43fc60u, 8 },
    { 0x43febbu, 0x43fe70u, 0x14 }, { 0x43ff45u, 0x43fe70u, 0x14 }, { 0x44005bu, 0x43fe70u, 0x14 }, { 0x440082u, 0x43fe70u, 0x14 },
    { 0x440098u, 0x43fe70u, 0x18 }, { 0x44009fu, 0x43fe70u, 0x28 }, { 0x4400a9u, 0x43fe70u, 0x30 }, { 0x4400d7u, 0x43fe70u, 0x14 },
    { 0x440106u, 0x43fe70u, 0x14 }, { 0x440188u, 0x43fe70u, 0x14 }, { 0x4401b0u, 0x43fe70u, 0x14 }, { 0x4401b9u, 0x43fe70u, 0x14 },
    { 0x4401beu, 0x43fe70u, 0x14 }, { 0x4401d7u, 0x43fe70u, 0x14 }, { 0x4401dfu, 0x43fe70u, 0x14 }, { 0x44023bu, 0x4401f0u, 0x14 },
    { 0x4402f3u, 0x4401f0u, 0x14 }, { 0x4403ffu, 0x4401f0u, 0x14 }, { 0x440432u, 0x4401f0u, 0x14 }, { 0x440460u, 0x4401f0u, 0x14 },
    { 0x44049eu, 0x4401f0u, 0x14 }, { 0x44051eu, 0x4401f0u, 0x14 }, { 0x440558u, 0x4401f0u, 0x14 }, { 0x440561u, 0x4401f0u, 0x14 },
    { 0x440566u, 0x4401f0u, 0x14 }, { 0x44058du, 0x4401f0u, 0x14 }, { 0x44059au, 0x4401f0u, 0x14 }, { 0x4405abu, 0x4401f0u, 0x14 },
    { 0x4405b3u, 0x4401f0u, 0x14 }, { 0x47b715u, 0x47b710u, 0 }, { 0x458c85u, 0x458c70u, 0 }, { 0x407157u, 0x407140u, 0 },
    { 0x461641u, 0x461640u, 4 }, { 0x461648u, 0x461640u, 4 }, { 0x461657u, 0x461640u, 4 }, { 0x46166fu, 0x461640u, 4 }, { 0x461679u, 0x461640u, 4 },
    { 0x461683u, 0x461640u, 4 }, { 0x46168du, 0x461640u, 4 }, { 0x461697u, 0x461640u, 4 }, { 0x4616a1u, 0x461640u, 8 }, { 0x4616abu, 0x461640u, 0xc },
    { 0x4616b5u, 0x461640u, 0x10 }, { 0x4616bfu, 0x461640u, 0x14 },
    /* batch 6 */
    { 0x42d179u, 0x42d050u, 0x10 }, { 0x42d1c7u, 0x42d050u, 0x10 }, { 0x42d1d7u, 0x42d050u, 0x10 }, { 0x42d1f0u, 0x42d050u, 0x10 },
    { 0x42d20bu, 0x42d050u, 0x10 }, { 0x46dee1u, 0x46dee0u, 0x4 }, { 0x46def1u, 0x46dee0u, 0x4 }, { 0x46defdu, 0x46dee0u, 0xc },
    { 0x46df09u, 0x46dee0u, 0x14 }, { 0x46df15u, 0x46dee0u, 0x1c }, { 0x4070b4u, 0x407070u, 0x10 }, { 0x40277du, 0x402770u, 0x8 },
    { 0x402783u, 0x402770u, 0x8 }, { 0x40278eu, 0x402770u, 0x8 }, { 0x405f63u, 0x405ef0u, 0x8 }, { 0x405f78u, 0x405ef0u, 0x8 }, { 0x429dafu, 0x429d90u, -4 },
    { 0x479482u, 0x479480u, 0x0 }, { 0x4794bfu, 0x479480u, 0x0 }, { 0x4794e3u, 0x479480u, 0x0 }, { 0x4794efu, 0x479480u, 0x0 },
    { 0x468561u, 0x468540u, 0xc }, { 0x46862fu, 0x468540u, 0xc }, { 0x4612e6u, 0x4612c0u, 0x108 }, { 0x4612ebu, 0x4612c0u, 0x108 },
    { 0x461317u, 0x4612c0u, 0x108 }, { 0x461338u, 0x4612c0u, 0x114 }, { 0x461359u, 0x4612c0u, 0x120 }, { 0x461370u, 0x4612c0u, 0x108 },
    { 0x461382u, 0x4612c0u, 0x108 }, { 0x461394u, 0x4612c0u, 0x108 }, { 0x4613a6u, 0x4612c0u, 0x108 }, { 0x4613b7u, 0x4612c0u, 0x108 },
    { 0x4613c8u, 0x4612c0u, 0x114 }, { 0x4613d9u, 0x4612c0u, 0x120 }, { 0x461418u, 0x4612c0u, 0x10c }, { 0x461442u, 0x4612c0u, 0x11c },
    { 0x461529u, 0x4612c0u, 0x108 }, { 0x461547u, 0x4612c0u, 0x108 }, { 0x461562u, 0x4612c0u, 0x11c }, { 0x46157du, 0x4612c0u, 0x130 },
    { 0x461598u, 0x4612c0u, 0x144 }, { 0x4615acu, 0x4612c0u, 0x108 }, { 0x4615bdu, 0x4612c0u, 0x114 }, { 0x4615d1u, 0x4612c0u, 0x108 },
    { 0x4615e2u, 0x4612c0u, 0x108 }, { 0x4615f3u, 0x4612c0u, 0x108 }, { 0x461604u, 0x4612c0u, 0x108 }, { 0x461616u, 0x4612c0u, 0x108 },
    { 0x461628u, 0x4612c0u, 0x108 }, { 0x41b107u, 0x41b0c0u, 0x104 }, { 0x41b147u, 0x41b0c0u, 0x104 }, { 0x41b14cu, 0x41b0c0u, 0x104 },
    { 0x41b155u, 0x41b0c0u, 0x104 }, { 0x41b172u, 0x41b0c0u, 0x104 }, { 0x41b190u, 0x41b0c0u, 0x104 }, { 0x41b19cu, 0x41b0c0u, 0x104 },
    { 0x41b1abu, 0x41b0c0u, 0x104 }, { 0x41b1c6u, 0x41b0c0u, 0x104 }, { 0x41b1ddu, 0x41b0c0u, 0x104 }, { 0x41b1e2u, 0x41b0c0u, 0x104 },
    { 0x41b1ebu, 0x41b0c0u, 0x104 }, { 0x41b1fdu, 0x41b0c0u, 0x104 }, { 0x41b207u, 0x41b0c0u, 0x104 }, { 0x41b250u, 0x41b0c0u, 0x104 },
    { 0x41b1b5u, 0x41b0c0u, 0x10c }, { 0x41b259u, 0x41b0c0u, 0x108 }, { 0x430147u, 0x430070u, 0x128 }, { 0x43024fu, 0x430070u, 0x128 },
    { 0x430287u, 0x430070u, 0x128 }, { 0x4302b8u, 0x430070u, 0x128 }, { 0x4302e1u, 0x430070u, 0x128 }, { 0x430325u, 0x430070u, 0x128 },
    { 0x430361u, 0x430070u, 0x128 }, { 0x430296u, 0x430070u, 0x134 }, { 0x43030au, 0x430070u, 0x138 }, { 0x43032bu, 0x430070u, 0x138 },
    { 0x430367u, 0x430070u, 0x134 },
    /* batch 7 */
    { 0x476fa9u, 0x476da0u, -4 }, { 0x476ebbu, 0x476da0u, 0x10 }, { 0x476ef1u, 0x476da0u, 0x10 }, { 0x476f31u, 0x476da0u, 0x10 },
    { 0x476fd5u, 0x476da0u, 0x10 }, { 0x477565u, 0x477530u, 0x8 }, { 0x47757du, 0x477530u, 0x8 }, { 0x4775b3u, 0x477530u, 0x8 },
    { 0x4775b8u, 0x477530u, 0x8 }, { 0x4775c2u, 0x477530u, 0x8 }, { 0x477626u, 0x477530u, 0x8 }, { 0x477642u, 0x477530u, 0x8 },
    { 0x477647u, 0x477530u, 0x8 }, { 0x47764fu, 0x477530u, 0x8 }, { 0x477657u, 0x477530u, 0x8 }, { 0x4776beu, 0x477530u, 0x8 },
    { 0x4776e0u, 0x477530u, 0x8 }, { 0x477704u, 0x477530u, 0x8 }, { 0x477739u, 0x477530u, 0x8 }, { 0x477746u, 0x477530u, 0x8 },
    { 0x477797u, 0x477530u, 0x8 }, { 0x4777a4u, 0x477530u, 0x8 }, { 0x4777bfu, 0x477530u, 0x8 }, { 0x4777ccu, 0x477530u, 0x8 },
    { 0x4777d4u, 0x477530u, 0x8 }, { 0x4777dcu, 0x477530u, 0x8 }, { 0x4776eeu, 0x477530u, 0xc }, { 0x468807u, 0x4687a0u, 0x8 },
    { 0x46881bu, 0x4687a0u, 0x8 }, { 0x468830u, 0x4687a0u, 0x8 }, { 0x46884du, 0x4687a0u, 0x8 }, { 0x468877u, 0x4687a0u, 0x8 },
    { 0x46887cu, 0x4687a0u, 0x8 }, { 0x468883u, 0x4687a0u, 0x8 }, { 0x468890u, 0x4687a0u, 0x8 }, { 0x4688b1u, 0x4687a0u, 0x8 },
    { 0x4688b6u, 0x4687a0u, 0x8 }, { 0x4688bbu, 0x4687a0u, 0x8 }, { 0x4688c3u, 0x4687a0u, 0x8 }, { 0x4688dfu, 0x4687a0u, 0x8 },
    { 0x4688eau, 0x4687a0u, 0x8 }, { 0x4688efu, 0x4687a0u, 0x8 }, { 0x4688f4u, 0x4687a0u, 0x8 }, { 0x4688fcu, 0x4687a0u, 0x8 },
    { 0x468920u, 0x4687a0u, 0x8 }, { 0x468949u, 0x4687a0u, 0x8 }, { 0x468980u, 0x4687a0u, 0x8 }, { 0x4689b6u, 0x4687a0u, 0x8 },
    { 0x468a79u, 0x4687a0u, 0x8 }, { 0x468a91u, 0x4687a0u, 0x8 }, { 0x468aa9u, 0x4687a0u, 0x8 }, { 0x468abcu, 0x4687a0u, 0x8 },
    { 0x468acfu, 0x4687a0u, 0x8 }, { 0x467913u, 0x4678c0u, 0x104 }, { 0x467b81u, 0x4678c0u, 0x104 }, { 0x467b9eu, 0x4678c0u, 0x104 },
    { 0x467bb8u, 0x4678c0u, 0x100 }, { 0x46795fu, 0x4678c0u, 0x108 }, { 0x467977u, 0x4678c0u, 0x108 }, { 0x46798bu, 0x4678c0u, 0x108 },
    { 0x4679a1u, 0x4678c0u, 0x108 }, { 0x4679bau, 0x4678c0u, 0x108 }, { 0x4679d3u, 0x4678c0u, 0x108 }, { 0x4679ecu, 0x4678c0u, 0x108 },
    { 0x467a05u, 0x4678c0u, 0x108 }, { 0x467a1eu, 0x4678c0u, 0x108 }, { 0x467a37u, 0x4678c0u, 0x108 }, { 0x467a50u, 0x4678c0u, 0x108 },
    { 0x467a69u, 0x4678c0u, 0x108 }, { 0x467a82u, 0x4678c0u, 0x108 }, { 0x467a9bu, 0x4678c0u, 0x108 }, { 0x467ab4u, 0x4678c0u, 0x108 },
    { 0x467acdu, 0x4678c0u, 0x108 }, { 0x467addu, 0x4678c0u, 0x108 }, { 0x467af0u, 0x4678c0u, 0x108 }, { 0x467af9u, 0x4678c0u, 0x108 },
    { 0x406595u, 0x4064a0u, 0x104 }, { 0x40668cu, 0x4064a0u, 0x104 }, { 0x40669du, 0x4064a0u, 0x104 }, { 0x40670au, 0x4064a0u, 0x100 },
    { 0x406779u, 0x4064a0u, 0x100 }, { 0x4067e8u, 0x4064a0u, 0x100 }, { 0x406852u, 0x4064a0u, 0x100 }, { 0x40672eu, 0x4064a0u, 0x118 },
    { 0x40679du, 0x4064a0u, 0x118 }, { 0x40680cu, 0x4064a0u, 0x118 }, { 0x406752u, 0x4064a0u, 0x130 }, { 0x4067c1u, 0x4064a0u, 0x130 },
    { 0x406830u, 0x4064a0u, 0x130 },
    /* batch 8 */
    { 0x45fbc2u, 0x45fbc0u, 0x0 }, { 0x45fae2u, 0x45fae0u, 0x0 }, { 0x45fd52u, 0x45fd50u, 0x0 }, { 0x4798ffu, 0x4798f0u, 0x0 },
    { 0x479924u, 0x4798f0u, 0xc }, { 0x479970u, 0x479930u, 0x0 }, { 0x4799adu, 0x479930u, 0x0 }, { 0x4799d7u, 0x479930u, 0x0 },
    { 0x4799f3u, 0x479930u, 0x0 }, { 0x479a29u, 0x479930u, 0x0 }, { 0x43771au, 0x437710u, 0x0 }, { 0x43771fu, 0x437710u, 0x0 },
    { 0x46498du, 0x464950u, 0x4 }, { 0x4649a8u, 0x464950u, 0x4 }, { 0x4649aeu, 0x464950u, 0x14 }, { 0x404340u, 0x404330u, 0x10 },
    { 0x4043bau, 0x404330u, 0x10 }, { 0x4043ccu, 0x404330u, 0x10 }, { 0x401961u, 0x401950u, 0x8 }, { 0x401978u, 0x401950u, 0xc },
    { 0x40197eu, 0x401950u, 0xc }, { 0x401992u, 0x401950u, 0xc }, { 0x401998u, 0x401950u, 0xc }, { 0x4019acu, 0x401950u, 0xc },
    { 0x4019b2u, 0x401950u, 0xc }, { 0x4019c6u, 0x401950u, 0x8 }, { 0x4019dfu, 0x401950u, 0x8 }, { 0x4019f8u, 0x401950u, 0x8 },
    { 0x401a11u, 0x401950u, 0x8 }, { 0x40171eu, 0x401710u, 0x8 }, { 0x401761u, 0x401710u, 0x8 }, { 0x4017c2u, 0x401710u, 0x8 },
    { 0x4017d5u, 0x401710u, 0x8 }, { 0x4017e8u, 0x401710u, 0x8 }, { 0x4017fbu, 0x401710u, 0x8 }, { 0x40180fu, 0x401710u, 0x8 },
    { 0x401815u, 0x401710u, 0x8 }, { 0x43058cu, 0x430550u, 0x14 }, { 0x4305b3u, 0x430550u, 0x14 }, { 0x4305f0u, 0x430550u, 0x14 },
    { 0x43063cu, 0x430550u, 0x14 }, { 0x477160u, 0x477030u, 0x1c }, { 0x47716au, 0x477030u, 0x24 }, { 0x47733bu, 0x477260u, 0x28 },
    { 0x4773b9u, 0x477260u, 0x28 }, { 0x4773c3u, 0x477260u, 0x30 }, { 0x46dd8eu, 0x46dd40u, 0x0 }, { 0x46ddd5u, 0x46dd40u, 0x0 },
    { 0x46de30u, 0x46dd40u, 0x0 }, { 0x46de81u, 0x46dd40u, 0x0 }, { 0x46ded5u, 0x46dd40u, 0x0 }, { 0x469b18u, 0x469990u, 0x4 },
    { 0x469b9au, 0x469990u, 0x4 }, { 0x469bfbu, 0x469990u, 0x4 }, { 0x469c29u, 0x469990u, 0x4 }, { 0x469c57u, 0x469990u, 0x4 },
    { 0x46958fu, 0x469510u, 0x18 }, { 0x4695e1u, 0x469510u, 0x18 }, { 0x4695fcu, 0x469510u, 0x18 }, { 0x46963eu, 0x469510u, 0x18 },
    { 0x46975bu, 0x469510u, 0x18 }, { 0x46977au, 0x469510u, 0x18 }, { 0x46979au, 0x469510u, 0x18 }, { 0x4697acu, 0x469510u, 0x18 },
    { 0x469800u, 0x469510u, 0x18 }, { 0x46987eu, 0x469510u, 0x18 }, { 0x4698abu, 0x469510u, 0x18 }, { 0x46992bu, 0x469510u, 0x18 },
    { 0x4790d4u, 0x4790c0u, 0x10 }, { 0x4791f8u, 0x479100u, 0x1a4 }, { 0x479250u, 0x479100u, 0x1a4 }, { 0x4792a9u, 0x479100u, 0x1a4 },
    { 0x479323u, 0x479100u, 0x1a4 }, { 0x479396u, 0x479100u, 0x1a4 }, { 0x4793edu, 0x479100u, 0x1a4 }, { 0x479446u, 0x479100u, 0x1a4 },
    { 0x45ae09u, 0x45ada0u, 0x114 }, { 0x45ae32u, 0x45ada0u, 0x114 }, { 0x45ae81u, 0x45ada0u, 0x114 }, { 0x45aecau, 0x45ada0u, 0x114 },
    { 0x45b1d8u, 0x45ada0u, 0x114 }, { 0x45b213u, 0x45ada0u, 0x114 }, { 0x45b237u, 0x45ada0u, 0x12c }, { 0x42c8c1u, 0x42c860u, 0x78 },
    { 0x42cdfcu, 0x42c860u, 0x78 }, { 0x42afc4u, 0x42af80u, 0x18 }, { 0x42afd2u, 0x42af80u, 0x18 }, { 0x42afeau, 0x42af80u, 0x18 },
    { 0x42aff8u, 0x42af80u, 0x18 }, { 0x42b006u, 0x42af80u, 0x18 }, { 0x42b014u, 0x42af80u, 0x18 }, { 0x42b022u, 0x42af80u, 0x18 },
    { 0x42b030u, 0x42af80u, 0x18 }, { 0x42b04au, 0x42af80u, 0x18 }, { 0x42b058u, 0x42af80u, 0x18 }, { 0x42b066u, 0x42af80u, 0x18 },
    { 0x42b074u, 0x42af80u, 0x18 }, { 0x42b082u, 0x42af80u, 0x18 }, { 0x42b090u, 0x42af80u, 0x18 }, { 0x42b09eu, 0x42af80u, 0x18 },
    { 0x42b0acu, 0x42af80u, 0x18 }, { 0x42b0bau, 0x42af80u, 0x18 }, { 0x42b0d2u, 0x42af80u, 0x18 }, { 0x42b0dfu, 0x42af80u, 0x18 },
    { 0x42b0edu, 0x42af80u, 0x18 }, { 0x42b0fbu, 0x42af80u, 0x18 }, { 0x42b113u, 0x42af80u, 0x18 }, { 0x42b12bu, 0x42af80u, 0x18 },
    { 0x42b143u, 0x42af80u, 0x18 }, { 0x42b15bu, 0x42af80u, 0x18 }, { 0x42b173u, 0x42af80u, 0x18 }, { 0x42b18bu, 0x42af80u, 0x18 },
    { 0x42b1a3u, 0x42af80u, 0x18 }, { 0x42b1b1u, 0x42af80u, 0x18 }, { 0x42b1bfu, 0x42af80u, 0x18 }, { 0x42b1cdu, 0x42af80u, 0x18 },
    { 0x42b1dbu, 0x42af80u, 0x18 }, { 0x42b1e9u, 0x42af80u, 0x18 }, { 0x42b201u, 0x42af80u, 0x18 }, { 0x42b20fu, 0x42af80u, 0x18 },
    { 0x42b21du, 0x42af80u, 0x18 }, { 0x42b22bu, 0x42af80u, 0x18 }, { 0x42b239u, 0x42af80u, 0x18 }, { 0x42b247u, 0x42af80u, 0x18 },
    { 0x42b255u, 0x42af80u, 0x18 }, { 0x42b263u, 0x42af80u, 0x18 }, { 0x42b271u, 0x42af80u, 0x18 }, { 0x42b27fu, 0x42af80u, 0x18 },
    { 0x42b28du, 0x42af80u, 0x18 }, { 0x42b2a5u, 0x42af80u, 0x18 }, { 0x42b2c7u, 0x42af80u, 0x18 }, { 0x42b349u, 0x42af80u, 0x18 },
    { 0x42b353u, 0x42af80u, 0x28 }, { 0x42b3e1u, 0x42af80u, 0x18 }, { 0x42b40fu, 0x42af80u, 0x18 }, { 0x42b419u, 0x42af80u, 0x28 },
    { 0x42b46au, 0x42af80u, 0x18 },
    { 0x42b736u, 0x42b6c0u, 0x18 }, { 0x42b754u, 0x42b6c0u, 0x18 }, { 0x42b7a8u, 0x42b6c0u, 0x18 }, { 0x42b7b2u, 0x42b6c0u, 0x28 },
    { 0x42b7c4u, 0x42b6c0u, 0x2c }, { 0x42b824u, 0x42b6c0u, 0x18 }, { 0x42b83fu, 0x42b6c0u, 0x18 }, { 0x42b8a3u, 0x42b6c0u, 0x1c },
    { 0x42b8b6u, 0x42b6c0u, 0x38 }, { 0x42b8deu, 0x42b6c0u, 0x18 }, { 0x42b91bu, 0x42b6c0u, 0x18 }, { 0x42b959u, 0x42b6c0u, 0x18 },
    { 0x42b971u, 0x42b6c0u, 0x18 }, { 0x42b9aeu, 0x42b6c0u, 0x18 }, { 0x42ba17u, 0x42b6c0u, 0x18 }, { 0x42ba3bu, 0x42b6c0u, 0x18 },
    { 0x42ba6au, 0x42b6c0u, 0x18 }, { 0x42babeu, 0x42b6c0u, 0x18 }, { 0x42badau, 0x42b6c0u, 0x18 }, { 0x42bb12u, 0x42b6c0u, 0x18 },
    { 0x42bb1cu, 0x42b6c0u, 0x28 }, { 0x42bb32u, 0x42b6c0u, 0x18 }, { 0x42bb5fu, 0x42b6c0u, 0x18 }, { 0x42bb69u, 0x42b6c0u, 0x28 },
    { 0x42bb70u, 0x42b6c0u, 0x2c }, { 0x42bb94u, 0x42b6c0u, 0x18 }, { 0x42bb9eu, 0x42b6c0u, 0x20 }, { 0x42bbb2u, 0x42b6c0u, 0x18 },
    { 0x42bbbcu, 0x42b6c0u, 0x20 }, { 0x42bbd1u, 0x42b6c0u, 0x18 }, { 0x42bc4du, 0x42b6c0u, 0x18 }, { 0x42bc60u, 0x42b6c0u, 0x18 },
    { 0x42bd23u, 0x42b6c0u, 0x18 }, { 0x42bd66u, 0x42b6c0u, 0x18 }, { 0x42bd9eu, 0x42b6c0u, 0x18 }, { 0x42bda8u, 0x42b6c0u, 0x18 },
    { 0x42bde5u, 0x42b6c0u, 0x18 }, { 0x42be04u, 0x42b6c0u, 0x18 }, { 0x42be41u, 0x42b6c0u, 0x18 }, { 0x42be7eu, 0x42b6c0u, 0x18 },
    { 0x42be9du, 0x42b6c0u, 0x18 }, { 0x42bedau, 0x42b6c0u, 0x18 }, { 0x42bf17u, 0x42b6c0u, 0x18 }, { 0x42bf39u, 0x42b6c0u, 0x18 },
    { 0x42bf79u, 0x42b6c0u, 0x18 }, { 0x42bfb9u, 0x42b6c0u, 0x18 }, { 0x42bfdbu, 0x42b6c0u, 0x18 }, { 0x42c01bu, 0x42b6c0u, 0x18 },
    { 0x42c05bu, 0x42b6c0u, 0x18 }, { 0x42c07du, 0x42b6c0u, 0x18 }, { 0x42c0ceu, 0x42b6c0u, 0x18 }, { 0x42c10eu, 0x42b6c0u, 0x18 },
    { 0x42c187u, 0x42b6c0u, 0x18 }, { 0x42c1c3u, 0x42b6c0u, 0x18 }, { 0x42c1e7u, 0x42b6c0u, 0x18 }, { 0x42c21fu, 0x42b6c0u, 0x18 },
    { 0x42c257u, 0x42b6c0u, 0x18 }, { 0x42c29fu, 0x42b6c0u, 0x18 }, { 0x42c2dau, 0x42b6c0u, 0x18 }, { 0x42c2f4u, 0x42b6c0u, 0x18 },
    { 0x42c32cu, 0x42b6c0u, 0x18 }, { 0x42c364u, 0x42b6c0u, 0x18 }, { 0x42c37eu, 0x42b6c0u, 0x18 }, { 0x42c3adu, 0x42b6c0u, 0x18 },
    { 0x42c3dcu, 0x42b6c0u, 0x18 }, { 0x42c3ecu, 0x42b6c0u, 0x34 }, { 0x42c41au, 0x42b6c0u, 0x18 }, { 0x42c4bcu, 0x42b6c0u, 0x18 },
    { 0x42c4ebu, 0x42b6c0u, 0x18 }, { 0x42c4feu, 0x42b6c0u, 0x18 }, { 0x42c570u, 0x42b6c0u, 0x18 }, { 0x42c58cu, 0x42b6c0u, 0x18 },
    { 0x42c595u, 0x42b6c0u, 0x28 }, { 0x42c59cu, 0x42b6c0u, 0x34 }, { 0x42c5a6u, 0x42b6c0u, 0x38 }, { 0x42c5edu, 0x42b6c0u, 0x18 },
    { 0x42c61cu, 0x42b6c0u, 0x18 }, { 0x42c653u, 0x42b6c0u, 0x18 }, { 0x42c670u, 0x42b6c0u, 0x18 }, { 0x42c687u, 0x42b6c0u, 0x18 },
    { 0x42c6aeu, 0x42b6c0u, 0x18 }, { 0x42c6eeu, 0x42b6c0u, 0x18 }, { 0x42c71eu, 0x42b6c0u, 0x18 }, { 0x42c728u, 0x42b6c0u, 0x34 },
    { 0x42c732u, 0x42b6c0u, 0x38 }, { 0x42c81eu, 0x42b6c0u, 0x18 },
    /* batch 9 */
    { 0x45c92fu, 0x45c6e0u, 0x44c }, { 0x45c94cu, 0x45c6e0u, 0x44c }, { 0x45ca0bu, 0x45c6e0u, 0x44c }, { 0x45ca51u, 0x45c6e0u, 0x44c },
    { 0x45ca6du, 0x45c6e0u, 0x44c }, { 0x45ca83u, 0x45c6e0u, 0x44c }, { 0x45ca99u, 0x45c6e0u, 0x44c }, { 0x45caadu, 0x45c6e0u, 0x44c },
    { 0x45cb3bu, 0x45c6e0u, 0x44c }, { 0x45cb54u, 0x45c6e0u, 0x44c }, { 0x45cb94u, 0x45c6e0u, 0x44c }, { 0x45cbb0u, 0x45c6e0u, 0x44c },
    { 0x45cbc6u, 0x45c6e0u, 0x44c }, { 0x45cbdcu, 0x45c6e0u, 0x44c }, { 0x45cbf0u, 0x45c6e0u, 0x44c }, { 0x45cc7au, 0x45c6e0u, 0x44c },
    { 0x45ccbcu, 0x45c6e0u, 0x44c }, { 0x45ccf2u, 0x45c6e0u, 0x44c }, { 0x45cd90u, 0x45c6e0u, 0x44c }, { 0x45cdbfu, 0x45c6e0u, 0x44c },
    { 0x45ce09u, 0x45c6e0u, 0x44c }, { 0x45ce66u, 0x45c6e0u, 0x44c }, { 0x45cefdu, 0x45c6e0u, 0x44c }, { 0x45cf43u, 0x45c6e0u, 0x44c },
    { 0x45d05bu, 0x45c6e0u, 0x44c }, { 0x45d072u, 0x45c6e0u, 0x44c }, { 0x45d089u, 0x45c6e0u, 0x44c }, { 0x45d09eu, 0x45c6e0u, 0x44c },
    { 0x45d103u, 0x45c6e0u, 0x44c }, { 0x45d11au, 0x45c6e0u, 0x44c }, { 0x45d131u, 0x45c6e0u, 0x44c }, { 0x45d146u, 0x45c6e0u, 0x44c },
    { 0x45d25fu, 0x45c6e0u, 0x44c }, { 0x45d27eu, 0x45c6e0u, 0x44c }, { 0x45d2fcu, 0x45c6e0u, 0x44c }, { 0x45c989u, 0x45c6e0u, 0x44c },
    { 0x45ceacu, 0x45c6e0u, 0x44c }, { 0x45c704u, 0x45c6e0u, 0x44c }, { 0x45c727u, 0x45c6e0u, 0x44c }, { 0x45c756u, 0x45c6e0u, 0x44c },
    { 0x45d497u, 0x45c6e0u, 0x44c }, { 0x45c716u, 0x45c6e0u, 0x45c }, { 0x45c733u, 0x45c6e0u, 0x450 }, { 0x45c741u, 0x45c6e0u, 0x454 },
    { 0x45c747u, 0x45c6e0u, 0x464 }, { 0x45c768u, 0x45c6e0u, 0x450 }, { 0x45d30au, 0x45c6e0u, 0x450 }, { 0x45c14cu, 0x45c140u, 0x0 },
    { 0x45c208u, 0x45c1d0u, 0x0 }, { 0x40158eu, 0x401540u, 0x0 }, { 0x4011e2u, 0x4011a0u, 0x0 }, { 0x41c634u, 0x41c5f0u, 0x8 },
    { 0x41c6e1u, 0x41c5f0u, 0x8 }, { 0x41c7aeu, 0x41c5f0u, 0x8 }, { 0x41e320u, 0x41e260u, 0x14 }, { 0x41e354u, 0x41e260u, 0x14 },
    { 0x40442bu, 0x4043f0u, 0x44 }, { 0x404454u, 0x4043f0u, 0x44 }, { 0x404521u, 0x404480u, 0x18 },
    /* batch 105 */
    { 0x4c8139u, 0x4c80dbu, 0x8 }, { 0x4c8dbau, 0x4c8daeu, 0x28 }, { 0x4c8df6u, 0x4c8daeu, 0x28 }, { 0x4c8f36u, 0x4c8daeu, 0x28 },
    { 0x4c9001u, 0x4c8fedu, 0x51c }, { 0x4c9087u, 0x4c8fedu, 0x51c }, { 0x4c90abu, 0x4c8fedu, 0x538 }, { 0x4c90d3u, 0x4c8fedu, 0x558 },
    { 0x4c917du, 0x4c9172u, 0x0 }, { 0x4c9467u, 0x4c945eu, 0x0 }, { 0x4c94c3u, 0x4c94b6u, 0xc }, { 0x4c94f0u, 0x4c94b6u, 0xc },
    { 0x4c9504u, 0x4c94b6u, 0xc }, { 0x4c9525u, 0x4c94b6u, 0x10 }, { 0x4c9533u, 0x4c94b6u, 0x10 }, { 0x4c9553u, 0x4c94b6u, 0xc },
    { 0x4c9581u, 0x4c956fu, 0x18 }, { 0x4c9592u, 0x4c956fu, 0x18 }, { 0x4c95b6u, 0x4c956fu, 0x18 }, { 0x4c95c5u, 0x4c956fu, 0x2c },
    { 0x4c95d5u, 0x4c956fu, 0x18 }, { 0x4c95ecu, 0x4c956fu, 0x18 }, { 0x4c97d7u, 0x4c97bcu, 0x18 }, { 0x4c97ebu, 0x4c97bcu, 0x18 },
    { 0x4c9817u, 0x4c97bcu, 0x18 }, { 0x4c984fu, 0x4c97bcu, 0x18 }, { 0x4c9858u, 0x4c97bcu, 0x18 }, { 0x4c9871u, 0x4c97bcu, 0x18 },
    { 0x4c987bu, 0x4c97bcu, 0x18 }, { 0x4c988au, 0x4c97bcu, 0x18 }, { 0x4c989du, 0x4c97bcu, 0x18 }, { 0x4c98bfu, 0x4c97bcu, 0x18 },
    { 0x4c98dbu, 0x4c97bcu, 0x18 }, { 0x4c7ab3u, 0x4c7aa7u, 0x54 }, { 0x4c7ac1u, 0x4c7aa7u, 0x54 }, { 0x4c7b00u, 0x4c7aa7u, 0x54 },
    { 0x4c7b43u, 0x4c7aa7u, 0x54 }, { 0x4c7ba6u, 0x4c7aa7u, 0x54 }, { 0x4c7bffu, 0x4c7aa7u, 0x54 }, { 0x4c7c0du, 0x4c7aa7u, 0x54 },
    { 0x4c7c44u, 0x4c7aa7u, 0x54 }, { 0x4cd691u, 0x4cd66fu, 0x4 }, { 0x4cd6aau, 0x4cd66fu, 0x4 }, { 0x4cd6bcu, 0x4cd66fu, 0x4 },
    { 0x4c2678u, 0x4c2671u, 0x4 }, { 0x4c2697u, 0x4c2671u, 0x0 }, { 0x4c26a6u, 0x4c2671u, 0x4 }, { 0x4c26e2u, 0x4c26deu, 0x0 },
    { 0x4c26f5u, 0x4c26f0u, 0x0 }, { 0x4c2706u, 0x4c26f0u, 0x0 }, { 0x4cfb1bu, 0x4cfafdu, 0xc }, { 0x4cfb5bu, 0x4cfafdu, 0xc },
    { 0x4ce585u, 0x4ce57cu, 0x0 }, { 0x4ce5b4u, 0x4ce591u, 0x14 }, { 0x4ce5c9u, 0x4ce591u, 0x14 }, { 0x4ce65eu, 0x4ce591u, 0x14 },
    { 0x4ce698u, 0x4ce591u, 0x14 }, { 0x4ce6e3u, 0x4ce591u, 0x14 }, { 0x4ce6f0u, 0x4ce591u, 0x1c }, { 0x4ce733u, 0x4ce591u, 0x14 },
    { 0x4ce761u, 0x4ce591u, 0x14 }, { 0x4ce78cu, 0x4ce591u, 0x14 }, { 0x4ce888u, 0x4ce7efu, 0xc }, { 0x4ce8d7u, 0x4ce7efu, 0xc },
    { 0x4ce906u, 0x4ce7efu, 0xc }, { 0x4ce91bu, 0x4ce7efu, 0x38 },
    { 0x4c8f61u, 0x4c8f47u, -0x4 }, { 0x4c8f76u, 0x4c8f47u, -0x4 },   /* tail jumps into the system */
    /* batch 104 */
    { 0x4c234bu, 0x4c2341u, 0x0 }, { 0x4c2321u, 0x4c2321u, 0x0 }, { 0x4c2338u, 0x4c2321u, 0x0 }, { 0x4c70dfu, 0x4c6fa0u, 0x18 },
    { 0x4c714eu, 0x4c7110u, 0x10 }, { 0x4c2189u, 0x4c216fu, 0x8 }, { 0x4c2191u, 0x4c216fu, 0xc }, { 0x4c2199u, 0x4c216fu, 0x10 },
    { 0x4c21b2u, 0x4c216fu, 0x8 }, { 0x4c2255u, 0x4c21c5u, 0x14 }, { 0x4c226eu, 0x4c21c5u, 0x14 }, { 0x4c2a25u, 0x4c29a9u, 0x14 },
    { 0x4c2a4bu, 0x4c29a9u, 0x14 }, { 0x4c2a6eu, 0x4c29a9u, 0x14 }, { 0x4c242bu, 0x4c240bu, 0x1c }, { 0x4c24edu, 0x4c240bu, 0x1c },
    { 0x4c251fu, 0x4c240bu, 0x1c }, { 0x4c258du, 0x4c2563u, 0x8 }, { 0x4c259au, 0x4c2563u, 0x8 }, { 0x4c25cau, 0x4c2563u, 0x8 },
    { 0x4c294bu, 0x4c291eu, 0x10 }, { 0x4c685cu, 0x4c6849u, 0x4 }, { 0x4c68dbu, 0x4c68afu, 0xc }, { 0x4c69b3u, 0x4c6981u, 0x4 },
    { 0x4c69c9u, 0x4c6981u, 0x4 }, { 0x4c71f4u, 0x4c7188u, 0xc }, { 0x4c721du, 0x4c7188u, 0x10 }, { 0x4c7255u, 0x4c7188u, 0x10 },
    { 0x4c7270u, 0x4c7188u, 0x10 }, { 0x4cd733u, 0x4cd728u, 0x0 }, { 0x4cd8e4u, 0x4cd76cu, 0x2c }, { 0x4cd918u, 0x4cd76cu, 0x2c },
    { 0x4cd925u, 0x4cd76cu, 0x2c }, { 0x4cd930u, 0x4cd76cu, 0x2c }, { 0x4cd936u, 0x4cd76cu, 0x2c }, { 0x4cd960u, 0x4cd76cu, 0x2c },
    { 0x4cd99eu, 0x4cd76cu, 0x2c }, { 0x4cd9c7u, 0x4cd76cu, 0x2c }, { 0x4cd9ddu, 0x4cd76cu, 0x2c }, { 0x4cd9eeu, 0x4cd76cu, 0x2c },
    { 0x4cd9fcu, 0x4cd76cu, 0x2c }, { 0x4c67fbu, 0x4c6796u, 0x10 }, { 0x4c6805u, 0x4c6796u, 0x10 }, { 0x4c6812u, 0x4c6796u, 0x10 },
    { 0x4c6adeu, 0x4c6a5au, 0x1c }, { 0x4c6ae8u, 0x4c6a5au, 0x1c }, { 0x4c6bafu, 0x4c6a5au, 0x1c }, { 0x4c6bb9u, 0x4c6a5au, 0x1c },
    { 0x4c6bfcu, 0x4c6a5au, 0x1c }, { 0x4c8c5au, 0x4c8c01u, 0x424 }, { 0x4c8cd9u, 0x4c8c01u, 0x424 }, { 0x4c8d26u, 0x4c8c01u, 0x424 },
    { 0x4c8d3eu, 0x4c8c01u, 0x424 }, { 0x4c8d53u, 0x4c8c01u, 0x424 }, { 0x4c7ca1u, 0x4c7c52u, 0xc }, { 0x4c7caeu, 0x4c7c52u, 0xc },
    { 0x4cd4a7u, 0x4cd455u, 0xc }, { 0x4cd53au, 0x4cd4eau, 0xc }, { 0x4cd5b4u, 0x4cd561u, 0x8 }, { 0x4c2dfau, 0x4c2dedu, 0xd0 },
    { 0x4c2e04u, 0x4c2dedu, 0xd0 }, { 0x4c2e59u, 0x4c2dedu, 0xd0 }, { 0x4c2eb6u, 0x4c2dedu, 0xd0 },
    /* batch 103 */
    { 0x4c745au, 0x4c729du, 0x258 }, { 0x4c7473u, 0x4c729du, 0x258 }, { 0x4c7571u, 0x4c729du, 0x25c }, { 0x4c7647u, 0x4c729du, 0x258 },
    { 0x4c7668u, 0x4c729du, 0x258 }, { 0x4c767fu, 0x4c729du, 0x258 }, { 0x4c78f7u, 0x4c729du, 0x258 }, { 0x4c790du, 0x4c729du, 0x258 },
    { 0x4c7929u, 0x4c729du, 0x258 }, { 0x4c7950u, 0x4c729du, 0x258 }, { 0x4c7967u, 0x4c729du, 0x258 }, { 0x4c7985u, 0x4c729du, 0x258 },
    { 0x4c799du, 0x4c729du, 0x258 }, { 0x4c79fbu, 0x4c79deu, 0x4 }, { 0x4c7a2du, 0x4c7a13u, 0x8 }, { 0x4c7a64u, 0x4c7a44u, 0xc },
    { 0x4c23b8u, 0x4c238fu, 0x28 }, { 0x4c23d5u, 0x4c238fu, 0x28 }, { 0x4c299fu, 0x4c2975u, 0x28 }, { 0x4c818eu, 0x4c8150u, 0x1d4 },
    { 0x4c81b3u, 0x4c8150u, 0x1d8 }, { 0x4c81bbu, 0x4c8150u, 0x1d4 }, { 0x4c81c6u, 0x4c8150u, 0x1dc }, { 0x4c81d8u, 0x4c8150u, 0x1d4 },
    { 0x4c822bu, 0x4c8150u, 0x1d4 }, { 0x4c8323u, 0x4c8150u, 0x1d4 }, { 0x4c8331u, 0x4c8150u, 0x1d4 }, { 0x4c83d9u, 0x4c8150u, 0x1d4 },
    { 0x4c840bu, 0x4c8150u, 0x1d4 }, { 0x4c8437u, 0x4c8150u, 0x1d4 }, { 0x4c845au, 0x4c8150u, 0x1d4 }, { 0x4c8479u, 0x4c8150u, 0x1d4 },
    { 0x4c84a5u, 0x4c8150u, 0x1d4 }, { 0x4c84dcu, 0x4c8150u, 0x1d4 }, { 0x4c8509u, 0x4c8150u, 0x1d4 }, { 0x4c8520u, 0x4c8150u, 0x1d4 },
    { 0x4c854fu, 0x4c8150u, 0x1d4 }, { 0x4c8580u, 0x4c8150u, 0x1d4 }, { 0x4c863fu, 0x4c8150u, 0x1d4 }, { 0x4c8659u, 0x4c8150u, 0x1d4 },
    { 0x4c8689u, 0x4c8150u, 0x1d4 }, { 0x4c869eu, 0x4c8150u, 0x1d4 }, { 0x4c876eu, 0x4c8150u, 0x1d4 }, { 0x4c878du, 0x4c8150u, 0x1d4 },
    { 0x4c87dcu, 0x4c8150u, 0x1d4 }, { 0x4c87f3u, 0x4c8150u, 0x1d4 }, { 0x4c881eu, 0x4c8150u, 0x1d4 }, { 0x4c888du, 0x4c8150u, 0x1d4 },
    { 0x4c88c0u, 0x4c8150u, 0x1d4 }, { 0x4c88f3u, 0x4c8150u, 0x1d4 }, { 0x4c890cu, 0x4c8150u, 0x1d4 }, { 0x4c8971u, 0x4c8150u, 0x1d4 },
    { 0x4c8988u, 0x4c8150u, 0x1d4 }, { 0x4c89d1u, 0x4c8150u, 0x1d4 }, { 0x4c8a0eu, 0x4c8150u, 0x1d4 }, { 0x4c8a2cu, 0x4c8150u, 0x1d4 },
    { 0x4c8a4fu, 0x4c8150u, 0x1d4 }, { 0x4c8a66u, 0x4c8150u, 0x1d4 }, { 0x4c8ac6u, 0x4c8150u, 0x1d4 }, { 0x4c8af0u, 0x4c8150u, 0x1d4 },
    { 0x4c8b36u, 0x4c8150u, 0x1d4 }, { 0x4c8b44u, 0x4c8150u, 0x1d4 }, { 0x4c8b4eu, 0x4c8150u, 0x1dc }, { 0x4c8b86u, 0x4c8b75u, 0x4 },
    { 0x4c8bbfu, 0x4c8bacu, 0x0 }, { 0x4c8bd5u, 0x4c8bc6u, 0x0 }, { 0x4c8be9u, 0x4c8bddu, 0x8 }, { 0x4c8bf1u, 0x4c8bddu, 0xc },
    { 0x4ce2e4u, 0x4ce2bfu, 0x8 },
    /* batch 102 */
    { 0x4c2827u, 0x4c2813u, 0x4 }, { 0x4c2853u, 0x4c2813u, 0x4 }, { 0x4c38dcu, 0x4c38abu, 0x14 }, { 0x4c38fcu, 0x4c38abu, 0x14 },
    { 0x4c396eu, 0x4c38abu, 0x14 }, { 0x4c447eu, 0x4c444du, 0x14 }, { 0x4c449eu, 0x4c444du, 0x14 }, { 0x4c4510u, 0x4c444du, 0x14 },
    { 0x4c463eu, 0x4c4635u, 0x4 }, { 0x4c4659u, 0x4c4635u, 0x4 }, { 0x4c7fddu, 0x4c7fc1u, 0x28 }, { 0x4cdd06u, 0x4cdbbcu, 0x6c },
    { 0x4cdd77u, 0x4cdbbcu, 0x6c }, { 0x4cddd8u, 0x4cdbbcu, 0x6c }, { 0x4cdec4u, 0x4cdbbcu, 0x6c }, { 0x4cdf0eu, 0x4cdbbcu, 0x6c },
    /* batch 101 */
    { 0x4c2877u, 0x4c2860u, 0x10 }, { 0x4c28b8u, 0x4c2860u, 0x10 }, { 0x4c28efu, 0x4c28ebu, 0x0 }, { 0x4c35cdu, 0x4c3577u, 0x108 },
    { 0x4c361cu, 0x4c3577u, 0x108 }, { 0x4c362eu, 0x4c3577u, 0x108 }, { 0x4c36efu, 0x4c36cbu, 0x10 }, { 0x4c398bu, 0x4c397au, 0x8 },
    { 0x4c4091u, 0x4c407fu, 0x0 }, { 0x4c40bcu, 0x4c40adu, 0x0 }, { 0x4c40e4u, 0x4c40d5u, 0x0 }, { 0x4c410fu, 0x4c40fdu, 0x0 },
    { 0x4c9257u, 0x4c9218u, 0x34 }, { 0x4c92bdu, 0x4c9218u, 0x2c }, { 0x4c2de4u, 0x4c2dd3u, 0x4 },
    /* batch 100 */
    { 0x4c22b7u, 0x4c22adu, 0x0 }, { 0x4c2156u, 0x4c2140u, 0x4 }, { 0x4c2167u, 0x4c2140u, 0x4 }, { 0x4c456fu, 0x4c453fu, 0xc },
    { 0x4c4584u, 0x4c453fu, 0xc }, { 0x4c459au, 0x4c453fu, 0xc }, { 0x4c7ddcu, 0x4c7dccu, 0x10 }, { 0x4c7df0u, 0x4c7dccu, 0x10 },
    { 0x4c7e35u, 0x4c7dccu, 0x10 }, { 0x4c7e55u, 0x4c7dccu, 0x1c }, { 0x4c7e7bu, 0x4c7dccu, 0x10 }, { 0x4c7e9bu, 0x4c7dccu, 0x1c },
    { 0x4c7ebcu, 0x4c7dccu, 0x10 }, { 0x4c7ed2u, 0x4c7dccu, 0x10 }, { 0x4c7f0du, 0x4c7eecu, 0x4 }, { 0x4c2138u, 0x4c2132u, 0x0 },
    { 0x4c20f0u, 0x4c20ecu, 0x0 }, { 0x4c22cau, 0x4c22bfu, 0x0 }, { 0x4c22deu, 0x4c22bfu, 0x0 }, { 0x4c22f9u, 0x4c22ebu, 0x4 },
    { 0x4c2319u, 0x4c22ebu, 0x4 }, { 0x4c5c2cu, 0x4c5c1bu, 0x0 }, { 0x4c5c3bu, 0x4c5c1bu, 0x0 }, { 0x4c5c4au, 0x4c5c1bu, 0x0 },
    { 0x4c5c64u, 0x4c5c57u, 0x0 }, { 0x4c5f17u, 0x4c5cc0u, 0x24 }, { 0x4c5f72u, 0x4c5cc0u, 0x24 }, { 0x4c5f84u, 0x4c5cc0u, 0x24 },
    { 0x4c60b7u, 0x4c5febu, 0x24 }, { 0x4c60c6u, 0x4c5febu, 0x24 }, { 0x4c631cu, 0x4c62f4u, 0x8 }, { 0x4c6350u, 0x4c62f4u, 0x8 },
    { 0x4c636au, 0x4c62f4u, 0x8 }, { 0x4c6381u, 0x4c62f4u, 0x8 }, { 0x4c63f6u, 0x4c63a5u, 0x14 },
    /* batch 99 */
    { 0x40600cu, 0x405fc0u, 0x28 }, { 0x406025u, 0x405fc0u, 0x28 }, { 0x406045u, 0x405fc0u, 0x28 }, { 0x406059u, 0x405fc0u, 0x28 },
    { 0x406061u, 0x405fc0u, 0x28 }, { 0x40b3b6u, 0x40b3b0u, 0x408 }, { 0x40b3d8u, 0x40b3b0u, 0x408 }, { 0x40b442u, 0x40b3b0u, 0x40c },
    { 0x40b452u, 0x40b3b0u, 0x408 }, { 0x40b472u, 0x40b3b0u, 0x408 }, { 0x40b49du, 0x40b3b0u, 0x40c }, { 0x40b4c2u, 0x40b3b0u, 0x410 },
    { 0x40b4c8u, 0x40b3b0u, 0x40c }, { 0x40b529u, 0x40b3b0u, 0x408 }, { 0x40b6f3u, 0x40b6d0u, 0x40c }, { 0x40b6fbu, 0x40b6d0u, 0x40c },
    { 0x40b713u, 0x40b6d0u, 0x40c }, { 0x40b776u, 0x40b6d0u, 0x410 }, { 0x40b786u, 0x40b6d0u, 0x40c }, { 0x40b7a6u, 0x40b6d0u, 0x40c },
    { 0x40b7d1u, 0x40b6d0u, 0x40c }, { 0x40b7f5u, 0x40b6d0u, 0x410 }, { 0x40b7fbu, 0x40b6d0u, 0x40c }, { 0x40b85bu, 0x40b6d0u, 0x40c },
    { 0x405686u, 0x405650u, 0x4c }, { 0x4056a5u, 0x405650u, 0x4c }, { 0x4056bfu, 0x405650u, 0x4c }, { 0x4056e1u, 0x405650u, 0x4c },
    { 0x4056f1u, 0x405650u, 0x4c }, { 0x40570au, 0x405650u, 0x4c }, { 0x405711u, 0x405650u, 0x4c }, { 0x40571cu, 0x405650u, 0x4c },
    { 0x405752u, 0x405650u, 0x4c }, { 0x40577cu, 0x405650u, 0x4c }, { 0x4057b9u, 0x405650u, 0x4c }, { 0x4057e8u, 0x405650u, 0x4c },
    { 0x4057feu, 0x405650u, 0x4c }, { 0x40580eu, 0x405650u, 0x4c }, { 0x405832u, 0x405650u, 0x54 }, { 0x405835u, 0x405650u, 0x44 },
    { 0x405845u, 0x405650u, 0x44 }, { 0x40584fu, 0x405650u, 0x44 }, { 0x405856u, 0x405650u, 0x44 }, { 0x405862u, 0x405650u, 0x44 },
    { 0x40586au, 0x405650u, 0x44 }, { 0x466760u, 0x466670u, 0x1e0 }, { 0x466774u, 0x466670u, 0x1e0 }, { 0x466787u, 0x466670u, 0x1e0 },
    { 0x4667a7u, 0x466670u, 0x1e0 }, { 0x4667b7u, 0x466670u, 0x1e0 }, { 0x4667ccu, 0x466670u, 0x1e8 }, { 0x4668a9u, 0x466670u, 0x1e4 },
    { 0x466904u, 0x466670u, 0x1e4 }, { 0x466933u, 0x466670u, 0x1e4 }, { 0x466985u, 0x466670u, 0x1e4 }, { 0x46698au, 0x466670u, 0x1e4 },
    { 0x4669aeu, 0x466670u, 0x1e4 }, { 0x4669e0u, 0x466670u, 0x1e4 }, { 0x466bf0u, 0x466670u, 0x1e4 }, { 0x466bf6u, 0x466670u, 0x1f4 },
    { 0x466c0du, 0x466670u, 0x1e4 }, { 0x466cafu, 0x466670u, 0x1e4 }, { 0x466cbbu, 0x466670u, 0x1f4 }, { 0x466ce1u, 0x466670u, 0x1e0 },
    { 0x466cebu, 0x466670u, 0x1e4 },
    /* batch 98 */
    { 0x403c35u, 0x403bb0u, 0x10 }, { 0x403cd5u, 0x403bb0u, 0x10 }, { 0x403e46u, 0x403e00u, 0xc }, { 0x403e54u, 0x403e00u, 0x10 },
    { 0x403e9fu, 0x403e00u, 0xc }, { 0x40500cu, 0x404fd0u, 0x54 },
    /* batch 97 */
    { 0x460015u, 0x460000u, 0x218 }, { 0x460030u, 0x460000u, 0x218 }, { 0x460042u, 0x460000u, 0x220 }, { 0x460051u, 0x460000u, 0x224 },
    { 0x460061u, 0x460000u, 0x228 }, { 0x460067u, 0x460000u, 0x238 }, { 0x4600e9u, 0x460000u, 0x220 }, { 0x46012eu, 0x460000u, 0x220 },
    { 0x460186u, 0x460000u, 0x220 }, { 0x4601a4u, 0x460000u, 0x220 }, { 0x4601c2u, 0x460000u, 0x220 }, { 0x4601e0u, 0x460000u, 0x220 },
    { 0x46020du, 0x460000u, 0x220 }, { 0x460238u, 0x460000u, 0x220 }, { 0x46028cu, 0x460000u, 0x220 }, { 0x4602ddu, 0x460000u, 0x220 },
    { 0x4602fbu, 0x460000u, 0x220 }, { 0x460319u, 0x460000u, 0x220 }, { 0x46035fu, 0x460000u, 0x220 }, { 0x460394u, 0x460000u, 0x220 },
    { 0x4603bfu, 0x460000u, 0x220 }, { 0x460413u, 0x460000u, 0x220 }, { 0x46045eu, 0x460000u, 0x220 }, { 0x46047cu, 0x460000u, 0x220 },
    { 0x46049au, 0x460000u, 0x220 }, { 0x4604d4u, 0x460000u, 0x220 }, { 0x406289u, 0x406230u, 0x4 }, { 0x4062eau, 0x406230u, 0x4 },
    { 0x4649f1u, 0x4649e0u, 0x4 }, { 0x458a10u, 0x458a10u, 0x0 }, { 0x458a45u, 0x458a10u, 0x0 }, { 0x458a60u, 0x458a60u, 0x0 },
    { 0x458a65u, 0x458a60u, 0x0 }, { 0x458a9au, 0x458a60u, 0x0 }, { 0x458ab2u, 0x458ab0u, 0x0 }, { 0x458abau, 0x458ab0u, 0x0 },
    { 0x458abfu, 0x458ab0u, 0x0 }, { 0x458afcu, 0x458ab0u, 0x0 },
    { 0x405ee5u, 0x405ee0u, -4 },                                  /* the tail jmp: at entry + 4 */
    /* batch 96 */
    { 0x46f0a7u, 0x46f060u, 0x60 }, { 0x46f0b1u, 0x46f060u, 0x7c }, { 0x46f115u, 0x46f060u, 0x60 }, { 0x46f1d7u, 0x46f060u, 0x60 },
    { 0x46f1e1u, 0x46f060u, 0x6c }, { 0x46f449u, 0x46f060u, 0x60 }, { 0x46f494u, 0x46f060u, 0x68 }, { 0x46f4ddu, 0x46f060u, 0x60 },
    { 0x46f554u, 0x46f060u, 0x60 }, { 0x46f621u, 0x46f060u, 0x60 }, { 0x46f62bu, 0x46f060u, 0x7c }, { 0x46f680u, 0x46f060u, 0x60 },
    { 0x46f732u, 0x46f060u, 0x60 }, { 0x46f785u, 0x46f060u, 0x60 }, { 0x46f7ecu, 0x46f060u, 0x60 }, { 0x46f885u, 0x46f060u, 0x60 },
    { 0x46f8fcu, 0x46f060u, 0x60 }, { 0x43098bu, 0x430900u, 0x10 }, { 0x4309a0u, 0x430900u, 0x10 }, { 0x4309c0u, 0x430900u, 0x10 },
    { 0x4309deu, 0x430900u, 0x10 }, { 0x4309fcu, 0x430900u, 0x10 }, { 0x430a07u, 0x430900u, 0x10 }, { 0x430a42u, 0x430900u, 0x10 },
    { 0x430ac8u, 0x430900u, 0x10 }, { 0x430ad0u, 0x430900u, 0x10 }, { 0x4771d5u, 0x477180u, 0x0 }, { 0x4771f2u, 0x477180u, 0x0 },
    { 0x477206u, 0x477180u, 0x0 }, { 0x47720bu, 0x477180u, 0x0 }, { 0x47de90u, 0x47de90u, 0x0 }, { 0x47deabu, 0x47de90u, 0x0 },
    { 0x47deddu, 0x47dec0u, 0x4 }, { 0x47def3u, 0x47dec0u, 0x4 }, { 0x47df00u, 0x47dec0u, 0x4 }, { 0x47df0eu, 0x47dec0u, 0x4 },
    { 0x47df27u, 0x47dec0u, 0x4 }, { 0x47df33u, 0x47dec0u, 0x4 }, { 0x47df38u, 0x47dec0u, 0x4 }, { 0x47df53u, 0x47dec0u, 0x4 },
    { 0x47df58u, 0x47dec0u, 0x4 }, { 0x47df5du, 0x47dec0u, 0x4 }, { 0x47df66u, 0x47dec0u, 0x4 }, { 0x47df88u, 0x47dec0u, 0x4 },
    { 0x47df9bu, 0x47dec0u, 0x4 }, { 0x47dfc6u, 0x47dec0u, 0x4 }, { 0x47dfffu, 0x47dec0u, 0x4 }, { 0x47e025u, 0x47dec0u, 0x4 },
    { 0x47e033u, 0x47dec0u, 0x4 }, { 0x45ab90u, 0x45ab90u, 0x0 }, { 0x45ab9eu, 0x45ab90u, 0x0 }, { 0x45abb1u, 0x45ab90u, 0x0 },
    { 0x45abb6u, 0x45ab90u, 0x0 }, { 0x45abbfu, 0x45ab90u, 0x0 }, { 0x45abccu, 0x45ab90u, 0x0 }, { 0x45abe3u, 0x45ab90u, 0x0 },
    { 0x45fe06u, 0x45fdf0u, 0x0 }, { 0x45fe21u, 0x45fdf0u, 0x14 }, { 0x45fe3cu, 0x45fdf0u, 0x28 }, { 0x45fe57u, 0x45fdf0u, 0x3c },
    { 0x45fe75u, 0x45fdf0u, 0x0 }, { 0x45fe90u, 0x45fdf0u, 0x14 }, { 0x45feabu, 0x45fdf0u, 0x28 }, { 0x45fec6u, 0x45fdf0u, 0x3c },
    { 0x45fee4u, 0x45fdf0u, 0x0 }, { 0x45fbe6u, 0x45fbd0u, 0x0 }, { 0x45fc01u, 0x45fbd0u, 0x14 }, { 0x45fc1cu, 0x45fbd0u, 0x28 },
    { 0x45fb16u, 0x45fb00u, 0x0 }, { 0x45faf2u, 0x45faf0u, 0x0 }, { 0x45f942u, 0x45f940u, 0x0 }, { 0x430e20u, 0x430e20u, 0x0 },
    { 0x459151u, 0x459130u, -4 }, { 0x459165u, 0x459130u, -4 }, { 0x45abc7u, 0x45ab90u, -4 }, { 0x477b50u, 0x477b50u, -4 },   /* tail jmps: at entry + 4 */
    /* batch 95 */
    { 0x41fba5u, 0x41faa0u, 0x20 }, { 0x41fbc8u, 0x41faa0u, 0x2c }, { 0x41fbebu, 0x41faa0u, 0x48 }, { 0x41fbfeu, 0x41faa0u, 0x20 },
    { 0x41fc08u, 0x41faa0u, 0x30 }, { 0x41fc0fu, 0x41faa0u, 0x34 }, { 0x41fc83u, 0x41faa0u, 0x20 }, { 0x41fc8au, 0x41faa0u, 0x24 },
    { 0x41fcc2u, 0x41faa0u, 0x20 }, { 0x41fdd3u, 0x41faa0u, 0x20 }, { 0x41fe95u, 0x41faa0u, 0x20 }, { 0x41fef9u, 0x41faa0u, 0x20 },
    { 0x41ff03u, 0x41faa0u, 0x2c }, { 0x41ff2au, 0x41faa0u, 0x20 }, { 0x41ff34u, 0x41faa0u, 0x2c }, { 0x41ff5du, 0x41faa0u, 0x20 },
    { 0x41ff67u, 0x41faa0u, 0x2c }, { 0x41ff97u, 0x41faa0u, 0x20 }, { 0x41ffa1u, 0x41faa0u, 0x2c }, { 0x41ffc7u, 0x41faa0u, 0x20 },
    { 0x420041u, 0x41faa0u, 0x20 }, { 0x420055u, 0x41faa0u, 0x20 }, { 0x420067u, 0x41faa0u, 0x20 }, { 0x42019fu, 0x41faa0u, 0x20 },
    { 0x4202a5u, 0x41faa0u, 0x20 }, { 0x4202d6u, 0x41faa0u, 0x20 }, { 0x4202ebu, 0x41faa0u, 0x20 }, { 0x420313u, 0x41faa0u, 0x20 },
    { 0x420329u, 0x41faa0u, 0x20 }, { 0x42033eu, 0x41faa0u, 0x20 }, { 0x420353u, 0x41faa0u, 0x20 }, { 0x420377u, 0x41faa0u, 0x20 },
    { 0x42038du, 0x41faa0u, 0x20 }, { 0x4203a3u, 0x41faa0u, 0x20 }, { 0x4203b8u, 0x41faa0u, 0x20 }, { 0x4203cdu, 0x41faa0u, 0x20 },
    { 0x4203e6u, 0x41faa0u, 0x20 }, { 0x4203f0u, 0x41faa0u, 0x2c }, { 0x420438u, 0x41faa0u, 0x20 }, { 0x420480u, 0x41faa0u, 0x20 },
    { 0x420490u, 0x41faa0u, 0x3c }, { 0x420497u, 0x41faa0u, 0x4c }, { 0x420553u, 0x41faa0u, 0x20 }, { 0x42064fu, 0x41faa0u, 0x20 },
    { 0x420736u, 0x41faa0u, 0x20 }, { 0x4207d7u, 0x41faa0u, 0x20 }, { 0x420863u, 0x41faa0u, 0x20 }, { 0x420975u, 0x41faa0u, 0x20 },
    { 0x420a92u, 0x41faa0u, 0x20 }, { 0x420cd0u, 0x41faa0u, 0x1c }, { 0x420d8au, 0x41faa0u, 0x1c }, { 0x401628u, 0x4015f0u, 0x0 },
    { 0x446bbeu, 0x446ba0u, -4 },                                  /* the tail jmp: at entry + 4 */
    /* batch 94 */
    { 0x44ad99u, 0x44ad80u, 0x100 }, { 0x44adebu, 0x44ad80u, 0x108 }, { 0x44adf1u, 0x44ad80u, 0x100 }, { 0x44adf9u, 0x44ad80u, 0x100 },
    { 0x44ae2du, 0x44ad80u, 0x100 }, { 0x44ae3bu, 0x44ad80u, 0x10c }, { 0x44ae6cu, 0x44ad80u, 0x100 }, { 0x44af1eu, 0x44ae80u, 0x14 },
    { 0x44af74u, 0x44ae80u, 0x14 }, { 0x44b166u, 0x44b150u, 0x8 }, { 0x44b1afu, 0x44b150u, 0x10 }, { 0x44b1b5u, 0x44b150u, 0x8 },
    { 0x44b1bdu, 0x44b150u, 0x8 }, { 0x44b29fu, 0x44b150u, 0x8 }, { 0x44c05au, 0x44c000u, 0x14 }, { 0x44c0aau, 0x44c000u, 0x18 },
    { 0x44c0afu, 0x44c000u, 0x18 }, { 0x44c0b7u, 0x44c000u, 0x18 }, { 0x44c135u, 0x44c000u, 0x18 }, { 0x44c14cu, 0x44c000u, 0x18 },
    { 0x44c168u, 0x44c000u, 0x18 }, { 0x44c189u, 0x44c000u, 0x18 }, { 0x44c192u, 0x44c000u, 0x18 }, { 0x44c1a1u, 0x44c000u, 0x18 },
    { 0x44c1a9u, 0x44c000u, 0x18 }, { 0x44c1ccu, 0x44c000u, 0x18 }, { 0x44c1e6u, 0x44c000u, 0x18 }, { 0x44c215u, 0x44c000u, 0x18 },
    { 0x44c222u, 0x44c000u, 0x18 }, { 0x44c227u, 0x44c000u, 0x18 }, { 0x44c23au, 0x44c000u, 0x18 }, { 0x44c255u, 0x44c000u, 0x20 },
    { 0x44c25eu, 0x44c000u, 0x18 }, { 0x44c2d5u, 0x44c000u, 0x18 }, { 0x44c2f9u, 0x44c000u, 0x18 }, { 0x44c300u, 0x44c000u, 0x1c },
    { 0x44c403u, 0x44c000u, 0x18 }, { 0x44c42cu, 0x44c000u, 0x18 }, { 0x44c4e4u, 0x44c000u, 0x14 }, { 0x44c59cu, 0x44c000u, 0x14 },
    { 0x44c5a1u, 0x44c000u, 0x18 }, { 0x44c5a7u, 0x44c000u, 0x18 }, { 0x44c79fu, 0x44c750u, 0x10 }, { 0x44c84bu, 0x44c750u, 0x10 },
    { 0x44c8aeu, 0x44c750u, 0x10 }, { 0x44c923u, 0x44c750u, 0x18 }, { 0x44c929u, 0x44c750u, 0x10 }, { 0x44c931u, 0x44c750u, 0x10 },
    { 0x44c962u, 0x44c750u, 0x10 }, { 0x44c96au, 0x44c750u, 0x10 }, { 0x44c9d5u, 0x44c750u, 0x10 }, { 0x44c9ddu, 0x44c750u, 0x10 },
    { 0x44d6d7u, 0x44d540u, 0xc }, { 0x44d7a3u, 0x44d540u, 0xc }, { 0x44d7abu, 0x44d540u, 0xc }, { 0x44d7b2u, 0x44d540u, 0xc },
    { 0x44d83cu, 0x44d7d0u, 0x8 }, { 0x44d84cu, 0x44d7d0u, 0x8 }, { 0x44d864u, 0x44d7d0u, 0x8 }, { 0x44d86cu, 0x44d7d0u, 0x8 },
    { 0x44d898u, 0x44d7d0u, 0x8 }, { 0x44d8b8u, 0x44d7d0u, 0x8 }, { 0x44d952u, 0x44d7d0u, 0x10 }, { 0x44d961u, 0x44d7d0u, 0x10 },
    { 0x44d96au, 0x44d7d0u, 0x10 }, { 0x44d984u, 0x44d7d0u, 0x8 }, { 0x44d9c8u, 0x44d990u, 0x10 }, { 0x44da12u, 0x44d990u, 0x18 },
    { 0x44da18u, 0x44d990u, 0x10 }, { 0x44da20u, 0x44d990u, 0x10 }, { 0x44da72u, 0x44d990u, 0x10 }, { 0x44da8fu, 0x44d990u, 0x10 },
    { 0x44da96u, 0x44d990u, 0x18 }, { 0x44db10u, 0x44d990u, 0x10 }, { 0x44dc10u, 0x44d990u, 0x10 }, { 0x44dc3au, 0x44d990u, 0x10 },
    { 0x44dd04u, 0x44d990u, 0x10 }, { 0x44dd21u, 0x44d990u, 0x10 }, { 0x44dd39u, 0x44d990u, 0x10 }, { 0x44dd70u, 0x44d990u, 0x10 },
    { 0x44ddafu, 0x44d990u, 0x10 }, { 0x44de0bu, 0x44d990u, 0x10 }, { 0x4520d1u, 0x451fc0u, 0x64 }, { 0x45210cu, 0x451fc0u, 0x64 },
    { 0x476d7au, 0x476d70u, 0x0 }, { 0x4308a0u, 0x4308a0u, 0x0 }, { 0x4308b9u, 0x4308a0u, 0x0 },
    { 0x47950au, 0x479500u, -4 },                                  /* the tail jmp: at entry + 4 */
    /* batch 93 */
    { 0x470770u, 0x470750u, 0x10 }, { 0x4707b8u, 0x470750u, 0x10 }, { 0x4708bau, 0x470750u, 0x14 }, { 0x4708c9u, 0x470750u, 0x14 },
    { 0x47090au, 0x470750u, 0x10 }, { 0x47091au, 0x470750u, 0x10 }, { 0x470945u, 0x470930u, 0xc }, { 0x470a2bu, 0x470930u, 0xc },
    { 0x470ab0u, 0x470930u, 0x14 }, { 0x470abfu, 0x470930u, 0x14 }, { 0x470b03u, 0x470930u, 0xc }, { 0x470b13u, 0x470930u, 0xc },
    { 0x470b5au, 0x470b20u, 0x18 }, { 0x470c09u, 0x470b20u, 0x18 }, { 0x470c18u, 0x470b20u, 0x18 }, { 0x470cfbu, 0x470b20u, 0x18 },
    { 0x470d3eu, 0x470b20u, 0x18 }, { 0x470d4du, 0x470b20u, 0x18 }, { 0x470d8fu, 0x470b20u, 0x18 }, { 0x470da1u, 0x470b20u, 0x18 },
    { 0x470e13u, 0x470db0u, 0x18 }, { 0x470fe2u, 0x470db0u, 0x1c }, { 0x470ff1u, 0x470db0u, 0x1c }, { 0x471032u, 0x470db0u, 0x18 },
    { 0x471042u, 0x470db0u, 0x18 }, { 0x471237u, 0x471210u, 0x0 }, { 0x471245u, 0x471210u, 0x0 }, { 0x471253u, 0x471210u, 0x0 },
    { 0x47126au, 0x471210u, 0x0 }, { 0x471278u, 0x471210u, 0x0 }, { 0x443ad1u, 0x443960u, 0x68 },
    /* batch 90 */
    { 0x41c944u, 0x41c900u, 0x8 }, { 0x41c9f1u, 0x41c900u, 0x8 }, { 0x41cac0u, 0x41c900u, 0xc }, { 0x41f03cu, 0x41ef40u, 0x5c },
    { 0x41f060u, 0x41ef40u, 0x5c }, { 0x425a3bu, 0x425920u, 0x1c }, { 0x425ad9u, 0x425920u, 0x1c }, { 0x425b2bu, 0x425920u, 0x1c },
    { 0x425b5bu, 0x425920u, 0x24 }, { 0x425b70u, 0x425920u, 0x1c }, { 0x425c73u, 0x425920u, 0x1c }, { 0x426302u, 0x426150u, 0x14 },
    { 0x426320u, 0x426150u, 0x20 }, { 0x427402u, 0x4273a0u, 0x14 }, { 0x427417u, 0x4273a0u, 0x14 },
    /* batch 89 */
    { 0x4806d5u, 0x4806e0u, 0 }, { 0x48099eu, 0x4809a9u, 0 }, { 0x48091eu, 0x480929u, 0 }, { 0x480be7u, 0x480bf2u, 0 },
    { 0x480f87u, 0x480fb3u, 0 }, { 0x481017u, 0x481043u, 0 }, { 0x4810a7u, 0x4810c1u, 0 }, { 0x481143u, 0x48115du, 0 },
    { 0x4811e0u, 0x4811fau, 0 }, { 0x47fdccu, 0x47fdd7u, 0 }, { 0x48127eu, 0x48129cu, 0 }, { 0x4813a6u, 0x4813b1u, 0 },
    { 0x482111u, 0x48211cu, 0 }, { 0x482277u, 0x482282u, 0 }, { 0x4817c9u, 0x4817d4u, 0 }, { 0x481eb8u, 0x481edau, 0 },
    { 0x48003eu, 0x480049u, 0 }, { 0x4800dcu, 0x4800e7u, 0 },
    { 0x4812deu, 0x48129cu, 0x28 }, { 0x482e14u, 0x4817d4u, 0x24 }, { 0x48161bu, 0x4815ebu, 0x34 }, { 0x481665u, 0x4815ebu, 0x3c },
    /* batch 88 */
    { 0x401019u, 0x401000u, 0x3ec }, { 0x40102du, 0x401000u, 0x3ec }, { 0x401034u, 0x401000u, 0x3ec }, { 0x401041u, 0x401000u, 0x3ec },
    { 0x401050u, 0x401000u, 0x3ec }, { 0x401067u, 0x401000u, 0x3ec }, { 0x40108fu, 0x401000u, 0x3ec }, { 0x4010d9u, 0x4010c0u, 0x1f8 },
    { 0x40110eu, 0x4010c0u, 0x1f8 }, { 0x401141u, 0x401130u, 0x0 }, { 0x401157u, 0x401150u, 0x0 }, { 0x4643c2u, 0x4643b0u, 0x34 },
    { 0x4643dfu, 0x4643b0u, 0x34 }, { 0x464745u, 0x464730u, 0x0 }, { 0x464760u, 0x464730u, 0x10 }, { 0x464787u, 0x464730u, 0x0 },
    { 0x4647a1u, 0x464730u, 0x10 }, { 0x464a88u, 0x464a40u, 0x60 }, { 0x464a98u, 0x464a40u, 0x60 }, { 0x464abfu, 0x464a40u, 0x60 },
    { 0x464afau, 0x464a40u, 0x60 }, { 0x464b50u, 0x464a40u, 0x68 }, { 0x464b56u, 0x464a40u, 0x68 }, { 0x464b5cu, 0x464a40u, 0x68 },
    { 0x464b65u, 0x464a40u, 0x68 }, { 0x464b93u, 0x464a40u, 0x68 }, { 0x464ba4u, 0x464a40u, 0x68 }, { 0x464bbfu, 0x464a40u, 0x68 },
    { 0x464bf9u, 0x464a40u, 0x60 }, { 0x464c0fu, 0x464a40u, 0x60 }, { 0x464c1cu, 0x464a40u, 0x60 }, { 0x465425u, 0x4653c0u, 0x20 },
    { 0x465445u, 0x4653c0u, 0x20 }, { 0x465468u, 0x4653c0u, 0x20 }, { 0x465488u, 0x4653c0u, 0x20 }, { 0x4654afu, 0x4653c0u, 0x20 },
    { 0x4654c9u, 0x4653c0u, 0x20 }, { 0x4654d0u, 0x4653c0u, 0x20 }, { 0x4654e2u, 0x4653c0u, 0x20 }, { 0x46550du, 0x4653c0u, 0x20 },
    { 0x46552fu, 0x4653c0u, 0x20 }, { 0x46554fu, 0x4653c0u, 0x20 }, { 0x46558cu, 0x4653c0u, 0x20 }, { 0x4655a4u, 0x4653c0u, 0x20 },
    { 0x4655c0u, 0x4653c0u, 0x20 }, { 0x4655c6u, 0x4653c0u, 0x24 }, { 0x4655d1u, 0x4653c0u, 0x20 }, { 0x4655d7u, 0x4653c0u, 0x24 },
    { 0x4655deu, 0x4653c0u, 0x24 }, { 0x4656a7u, 0x4653c0u, 0x20 }, { 0x4656b9u, 0x4653c0u, 0x20 }, { 0x4656dcu, 0x4653c0u, 0x20 },
    { 0x46570cu, 0x4653c0u, 0x28 }, { 0x465713u, 0x4653c0u, 0x20 }, { 0x465731u, 0x4653c0u, 0x28 }, { 0x465738u, 0x4653c0u, 0x20 },
    { 0x465793u, 0x4653c0u, 0x20 }, { 0x4657a1u, 0x4653c0u, 0x20 }, { 0x4657a7u, 0x4653c0u, 0x20 }, { 0x4657adu, 0x4653c0u, 0x20 },
    { 0x4657b6u, 0x4653c0u, 0x20 }, { 0x4657ddu, 0x4653c0u, 0x20 }, { 0x4657f6u, 0x4653c0u, 0x20 }, { 0x46580cu, 0x4653c0u, 0x20 },
    { 0x464c9bu, 0x464c90u, 0xe4 }, { 0x464cbau, 0x464c90u, 0xe4 }, { 0x464d71u, 0x464c90u, 0xf0 }, { 0x464dd0u, 0x464c90u, 0xf0 },
    { 0x404058u, 0x404030u, 0x8 }, { 0x404069u, 0x404030u, 0x8 }, { 0x404073u, 0x404030u, 0x8 }, { 0x431298u, 0x431280u, 0xdc },
    { 0x4312b1u, 0x431280u, 0xdc }, { 0x4312d3u, 0x431280u, 0xdc }, { 0x4312f3u, 0x431280u, 0xdc }, { 0x431305u, 0x431280u, 0xdc },
    { 0x431317u, 0x431280u, 0xdc }, { 0x431329u, 0x431280u, 0xdc }, { 0x465240u, 0x465220u, 0x0 }, { 0x46526du, 0x465220u, 0x0 },
    { 0x465288u, 0x465220u, 0x0 }, { 0x46531bu, 0x4652c0u, 0x1c }, { 0x464fecu, 0x464fd0u, 0x18 }, { 0x46500fu, 0x464fd0u, 0x18 },
    { 0x46502au, 0x464fd0u, 0x18 }, { 0x465042u, 0x464fd0u, 0x18 }, { 0x465078u, 0x464fd0u, 0x18 }, { 0x465087u, 0x464fd0u, 0x18 },
    { 0x46509eu, 0x464fd0u, 0x20 }, { 0x4650d8u, 0x464fd0u, 0x24 }, { 0x4650f3u, 0x464fd0u, 0x24 }, { 0x465109u, 0x464fd0u, 0x24 },
    { 0x46513au, 0x464fd0u, 0x24 }, { 0x465157u, 0x464fd0u, 0x24 }, { 0x465165u, 0x464fd0u, 0x24 }, { 0x46519cu, 0x465190u, 0x0 },
    { 0x4651abu, 0x465190u, 0x0 }, { 0x4651d3u, 0x465190u, 0x8 }, { 0x4651dfu, 0x465190u, 0x8 }, { 0x465203u, 0x465190u, 0x0 },
    { 0x465330u, 0x465330u, 0x0 }, { 0x465335u, 0x465330u, 0x0 }, { 0x465346u, 0x465330u, 0x0 },
    { 0x46535fu, 0x465330u, 0x0 }, { 0x46536cu, 0x465330u, 0x0 }, { 0x465371u, 0x465330u, 0x0 }, { 0x465376u, 0x465330u, 0x0 },
    { 0x46539cu, 0x465390u, 0x0 }, { 0x4653a1u, 0x465390u, 0x0 }, { 0x4653a6u, 0x465390u, 0x0 }, { 0x4653abu, 0x465390u, 0x0 },
    { 0x4653b0u, 0x465390u, 0x0 }, { 0x4653b5u, 0x465390u, 0x0 }, { 0x4662b2u, 0x4662a0u, 0x334 }, { 0x4662c2u, 0x4662a0u, 0x334 },
    { 0x4662cdu, 0x4662a0u, 0x334 }, { 0x4662d5u, 0x4662a0u, 0x334 }, { 0x4662dbu, 0x4662a0u, 0x338 }, { 0x4662e5u, 0x4662a0u, 0x334 },
    { 0x466306u, 0x4662a0u, 0x334 }, { 0x466320u, 0x4662a0u, 0x348 }, { 0x466326u, 0x4662a0u, 0x358 }, { 0x466330u, 0x4662a0u, 0x358 },
    { 0x466347u, 0x4662a0u, 0x334 }, { 0x466362u, 0x4662a0u, 0x334 }, { 0x466368u, 0x4662a0u, 0x334 }, { 0x46636du, 0x4662a0u, 0x334 },
    { 0x466372u, 0x4662a0u, 0x334 }, { 0x46639bu, 0x4662a0u, 0x334 }, { 0x4663a0u, 0x4662a0u, 0x334 }, { 0x4663a5u, 0x4662a0u, 0x334 },
    { 0x4663b7u, 0x4662a0u, 0x334 }, { 0x4663bfu, 0x4662a0u, 0x334 }, { 0x4663ccu, 0x4662a0u, 0x334 }, { 0x4663d1u, 0x4662a0u, 0x334 },
    { 0x4663d6u, 0x4662a0u, 0x334 }, { 0x4663dbu, 0x4662a0u, 0x334 }, { 0x4663e0u, 0x4662a0u, 0x334 }, { 0x4663ebu, 0x4662a0u, 0x334 },
    { 0x4663f6u, 0x4662a0u, 0x334 }, { 0x4663fbu, 0x4662a0u, 0x334 }, { 0x46641eu, 0x4662a0u, 0x334 }, { 0x46642eu, 0x4662a0u, 0x334 },
    { 0x46643cu, 0x4662a0u, 0x334 }, { 0x466442u, 0x4662a0u, 0x334 }, { 0x466453u, 0x4662a0u, 0x334 }, { 0x46645au, 0x4662a0u, 0x334 },
    { 0x47b2ebu, 0x47b2d0u, 0x66c }, { 0x47b312u, 0x47b2d0u, 0x66c }, { 0x47b337u, 0x47b2d0u, 0x66c }, { 0x47b35cu, 0x47b2d0u, 0x66c },
    { 0x47b374u, 0x47b2d0u, 0x66c }, { 0x47b38cu, 0x47b2d0u, 0x66c }, { 0x47b3adu, 0x47b2d0u, 0x66c }, { 0x47b3c4u, 0x47b2d0u, 0x66c },
    { 0x47b3feu, 0x47b2d0u, 0x66c }, { 0x47b417u, 0x47b2d0u, 0x66c }, { 0x47b444u, 0x47b2d0u, 0x66c }, { 0x47b464u, 0x47b2d0u, 0x66c },
    { 0x47b485u, 0x47b2d0u, 0x66c }, { 0x47b49du, 0x47b2d0u, 0x66c }, { 0x47b4a9u, 0x47b2d0u, 0x66c }, { 0x47b4bbu, 0x47b2d0u, 0x66c },
    { 0x47b4e2u, 0x47b2d0u, 0x66c }, { 0x47b4f5u, 0x47b2d0u, 0x66c }, { 0x47b541u, 0x47b2d0u, 0x66c }, { 0x47b551u, 0x47b2d0u, 0x66c },
    { 0x47b57cu, 0x47b2d0u, 0x66c }, { 0x47b58fu, 0x47b2d0u, 0x66c }, { 0x47c3a7u, 0x47c390u, 0xc }, { 0x47c3c2u, 0x47c390u, 0xc },
    { 0x47c3d4u, 0x47c390u, 0xc }, { 0x47c3eau, 0x47c390u, 0xc }, { 0x47c411u, 0x47c390u, 0xc }, { 0x47c428u, 0x47c390u, 0xc },
    { 0x47c43eu, 0x47c390u, 0xc }, { 0x47c46fu, 0x47c460u, 0x4 }, { 0x47c484u, 0x47c460u, 0x4 }, { 0x47c499u, 0x47c460u, 0x4 },
    { 0x47c4aeu, 0x47c460u, 0x4 }, { 0x47c4c3u, 0x47c460u, 0x4 }, { 0x47c4d5u, 0x47c460u, 0x4 }, { 0x47c4deu, 0x47c460u, 0x4 },
    { 0x4c2cf4u, 0x4c2cebu, 0x0 }, { 0x4c2d00u, 0x4c2cebu, 0x0 },
    { 0x45a945u, 0x4c2cebu, 0x1c }, { 0x45a9a5u, 0x4c2cebu, 0x1c }, { 0x45a9f5u, 0x4c2cebu, 0x1c }, { 0x45aa45u, 0x4c2cebu, 0x1c },
    { 0x45d595u, 0x4c2cebu, 0x1c }, { 0x45d5d5u, 0x4c2cebu, 0x1c }, { 0x45d615u, 0x4c2cebu, 0x1c }, { 0x45d655u, 0x4c2cebu, 0x1c },
    { 0x45d695u, 0x4c2cebu, 0x1c }, { 0x45d6d5u, 0x4c2cebu, 0x1c }, { 0x45d715u, 0x4c2cebu, 0x1c }, { 0x45d755u, 0x4c2cebu, 0x1c },
    { 0x45d795u, 0x4c2cebu, 0x1c }, { 0x45d7d5u, 0x4c2cebu, 0x1c }, { 0x45d815u, 0x4c2cebu, 0x1c }, { 0x45d855u, 0x4c2cebu, 0x1c },
    { 0x45d895u, 0x4c2cebu, 0x1c }, { 0x45d8d5u, 0x4c2cebu, 0x1c }, { 0x45d915u, 0x4c2cebu, 0x1c }, { 0x45d955u, 0x4c2cebu, 0x1c },
    { 0x45d995u, 0x4c2cebu, 0x1c }, { 0x45d9e5u, 0x4c2cebu, 0x1c }, { 0x45da45u, 0x4c2cebu, 0x1c }, { 0x45da95u, 0x4c2cebu, 0x1c },
    { 0x45dae5u, 0x4c2cebu, 0x1c }, { 0x45db45u, 0x4c2cebu, 0x1c }, { 0x45dba5u, 0x4c2cebu, 0x1c }, { 0x45dbf5u, 0x4c2cebu, 0x1c },
    { 0x45dc35u, 0x4c2cebu, 0x1c }, { 0x45dc75u, 0x4c2cebu, 0x1c }, { 0x45dcb5u, 0x4c2cebu, 0x1c }, { 0x45dcf5u, 0x4c2cebu, 0x1c },
    { 0x45dd35u, 0x4c2cebu, 0x1c }, { 0x45dd75u, 0x4c2cebu, 0x1c }, { 0x45ddb5u, 0x4c2cebu, 0x1c }, { 0x45ddf5u, 0x4c2cebu, 0x1c },
    { 0x45de35u, 0x4c2cebu, 0x1c }, { 0x45de75u, 0x4c2cebu, 0x1c }, { 0x45deb5u, 0x4c2cebu, 0x1c }, { 0x45def5u, 0x4c2cebu, 0x1c },
    { 0x45df35u, 0x4c2cebu, 0x1c }, { 0x45df75u, 0x4c2cebu, 0x1c }, { 0x45dfb5u, 0x4c2cebu, 0x1c }, { 0x45dff5u, 0x4c2cebu, 0x1c },
    { 0x45e035u, 0x4c2cebu, 0x1c }, { 0x45e075u, 0x4c2cebu, 0x1c }, { 0x45e0b5u, 0x4c2cebu, 0x1c }, { 0x45e105u, 0x4c2cebu, 0x1c },
    { 0x45e165u, 0x4c2cebu, 0x1c }, { 0x45f525u, 0x4c2cebu, 0x1c }, { 0x45f585u, 0x4c2cebu, 0x1c }, { 0x45f5e5u, 0x4c2cebu, 0x1c },
    { 0x4653bau, 0x465390u, -4 },
    /* batch 87 */
    { 0x461844u, 0x4617e0u, 0x10 }, { 0x46185fu, 0x4617e0u, 0x10 }, { 0x46187au, 0x4617e0u, 0x10 }, { 0x461895u, 0x4617e0u, 0x10 },
    { 0x4618b0u, 0x4617e0u, 0x10 }, { 0x4618cbu, 0x4617e0u, 0x10 }, { 0x4618e6u, 0x4617e0u, 0x10 }, { 0x461901u, 0x4617e0u, 0x10 },
    { 0x46191cu, 0x4617e0u, 0x10 }, { 0x461937u, 0x4617e0u, 0x10 }, { 0x478e05u, 0x478dd0u, 0x10 }, { 0x478e20u, 0x478dd0u, 0x10 },
    { 0x478e3bu, 0x478dd0u, 0x10 }, { 0x478e56u, 0x478dd0u, 0x10 }, { 0x463f4du, 0x463f30u, 0x428 }, { 0x463f87u, 0x463f30u, 0x428 },
    { 0x463f96u, 0x463f30u, 0x428 }, { 0x463fa1u, 0x463f30u, 0x42c }, { 0x463fafu, 0x463f30u, 0x430 }, { 0x463fb5u, 0x463f30u, 0x440 },
    { 0x463fc4u, 0x463f30u, 0x428 }, { 0x463fcfu, 0x463f30u, 0x42c }, { 0x463fe0u, 0x463f30u, 0x430 }, { 0x464079u, 0x463f30u, 0x428 },
    { 0x4640a2u, 0x463f30u, 0x428 }, { 0x4640b0u, 0x463f30u, 0x434 }, { 0x4640d1u, 0x463f30u, 0x428 }, { 0x4640fdu, 0x463f30u, 0x428 },
    { 0x46410bu, 0x463f30u, 0x434 }, { 0x46412cu, 0x463f30u, 0x428 }, { 0x464158u, 0x463f30u, 0x428 }, { 0x464162u, 0x463f30u, 0x434 },
    { 0x464192u, 0x463f30u, 0x428 }, { 0x46419cu, 0x463f30u, 0x434 }, { 0x4641ccu, 0x463f30u, 0x428 }, { 0x464228u, 0x463f30u, 0x428 },
    { 0x4642a6u, 0x463f30u, 0x428 }, { 0x4642cbu, 0x463f30u, 0x428 }, { 0x4642eeu, 0x463f30u, 0x428 }, { 0x464311u, 0x463f30u, 0x428 },
    { 0x464334u, 0x463f30u, 0x428 }, { 0x464357u, 0x463f30u, 0x428 }, { 0x464373u, 0x463f30u, 0x428 }, { 0x4619aau, 0x4619a0u, 0x424 },
    { 0x4619c2u, 0x4619a0u, 0x424 }, { 0x4619d1u, 0x4619a0u, 0x424 }, { 0x4619dcu, 0x4619a0u, 0x428 }, { 0x4619eau, 0x4619a0u, 0x42c },
    { 0x4619f0u, 0x4619a0u, 0x43c }, { 0x461a0cu, 0x4619a0u, 0x424 }, { 0x461a17u, 0x4619a0u, 0x428 }, { 0x461a28u, 0x4619a0u, 0x42c },
    { 0x4621f7u, 0x4619a0u, 0x424 }, { 0x46249bu, 0x4619a0u, 0x424 }, { 0x4624d5u, 0x4619a0u, 0x424 }, { 0x46250fu, 0x4619a0u, 0x424 },
    { 0x462549u, 0x4619a0u, 0x424 }, { 0x462583u, 0x4619a0u, 0x424 }, { 0x4625c5u, 0x4619a0u, 0x424 }, { 0x462607u, 0x4619a0u, 0x424 },
    { 0x462641u, 0x4619a0u, 0x424 }, { 0x46267bu, 0x4619a0u, 0x424 }, { 0x4626b5u, 0x4619a0u, 0x424 }, { 0x462704u, 0x4619a0u, 0x424 },
    { 0x462724u, 0x4619a0u, 0x424 }, { 0x462764u, 0x4619a0u, 0x424 }, { 0x462784u, 0x4619a0u, 0x424 }, { 0x4627a2u, 0x4619a0u, 0x424 },
    { 0x4627e2u, 0x4619a0u, 0x424 }, { 0x462802u, 0x4619a0u, 0x424 }, { 0x462820u, 0x4619a0u, 0x424 }, { 0x462891u, 0x4619a0u, 0x424 },
    { 0x4628b1u, 0x4619a0u, 0x424 }, { 0x4628cfu, 0x4619a0u, 0x424 }, { 0x46290fu, 0x4619a0u, 0x424 }, { 0x46292fu, 0x4619a0u, 0x424 },
    { 0x46294du, 0x4619a0u, 0x424 }, { 0x46298du, 0x4619a0u, 0x424 }, { 0x4629adu, 0x4619a0u, 0x424 }, { 0x4629cbu, 0x4619a0u, 0x424 },
    { 0x462a0bu, 0x4619a0u, 0x424 }, { 0x462a2bu, 0x4619a0u, 0x424 }, { 0x462a49u, 0x4619a0u, 0x424 }, { 0x462a74u, 0x4619a0u, 0x424 },
    { 0x462aaeu, 0x4619a0u, 0x424 }, { 0x462ae8u, 0x4619a0u, 0x424 }, { 0x462b37u, 0x4619a0u, 0x424 }, { 0x462b57u, 0x4619a0u, 0x424 },
    { 0x462b97u, 0x4619a0u, 0x424 }, { 0x462bb7u, 0x4619a0u, 0x424 }, { 0x462bf7u, 0x4619a0u, 0x424 }, { 0x462c17u, 0x4619a0u, 0x424 },
    { 0x462c57u, 0x4619a0u, 0x424 }, { 0x462c77u, 0x4619a0u, 0x424 }, { 0x462cb7u, 0x4619a0u, 0x424 }, { 0x462cd7u, 0x4619a0u, 0x424 },
    { 0x462d17u, 0x4619a0u, 0x424 }, { 0x462d37u, 0x4619a0u, 0x424 }, { 0x462e91u, 0x4619a0u, 0x424 }, { 0x462eb1u, 0x4619a0u, 0x424 },
    { 0x462ecfu, 0x4619a0u, 0x424 }, { 0x462f42u, 0x4619a0u, 0x424 }, { 0x462f62u, 0x4619a0u, 0x424 }, { 0x462f80u, 0x4619a0u, 0x424 },
    { 0x462ffdu, 0x4619a0u, 0x424 }, { 0x46301du, 0x4619a0u, 0x424 }, { 0x46303bu, 0x4619a0u, 0x424 }, { 0x463085u, 0x4619a0u, 0x424 },
    { 0x4630a5u, 0x4619a0u, 0x424 }, { 0x4630c3u, 0x4619a0u, 0x424 }, { 0x4630f8u, 0x4619a0u, 0x424 }, { 0x46313au, 0x4619a0u, 0x424 },
    { 0x463174u, 0x4619a0u, 0x424 }, { 0x4631aeu, 0x4619a0u, 0x424 }, { 0x4631e8u, 0x4619a0u, 0x424 }, { 0x463222u, 0x4619a0u, 0x424 },
    { 0x46325cu, 0x4619a0u, 0x424 }, { 0x463296u, 0x4619a0u, 0x424 }, { 0x4632d0u, 0x4619a0u, 0x424 }, { 0x46330au, 0x4619a0u, 0x424 },
    { 0x463348u, 0x4619a0u, 0x424 }, { 0x463372u, 0x4619a0u, 0x424 }, { 0x463431u, 0x4619a0u, 0x428 }, { 0x463440u, 0x4619a0u, 0x424 },
    { 0x46344bu, 0x4619a0u, 0x428 }, { 0x463457u, 0x4619a0u, 0x42c }, { 0x46345du, 0x4619a0u, 0x43c }, { 0x463470u, 0x4619a0u, 0x424 },
    { 0x46347bu, 0x4619a0u, 0x428 }, { 0x463488u, 0x4619a0u, 0x42c }, { 0x4634f2u, 0x4619a0u, 0x424 }, { 0x463532u, 0x4619a0u, 0x424 },
    { 0x463549u, 0x4619a0u, 0x424 }, { 0x463558u, 0x4619a0u, 0x428 }, { 0x463569u, 0x4619a0u, 0x424 }, { 0x463574u, 0x4619a0u, 0x428 },
    { 0x463584u, 0x4619a0u, 0x42c }, { 0x46358au, 0x4619a0u, 0x43c }, { 0x46359cu, 0x4619a0u, 0x424 }, { 0x4635a7u, 0x4619a0u, 0x428 },
    { 0x4635b8u, 0x4619a0u, 0x42c }, { 0x463cf6u, 0x4619a0u, 0x424 }, { 0x463d19u, 0x4619a0u, 0x424 }, { 0x463d37u, 0x4619a0u, 0x424 },
    { 0x463d55u, 0x4619a0u, 0x424 }, { 0x463d73u, 0x4619a0u, 0x424 }, { 0x463d8eu, 0x4619a0u, 0x424 }, { 0x463dceu, 0x4619a0u, 0x424 },
    { 0x463de6u, 0x4619a0u, 0x424 }, { 0x463df5u, 0x4619a0u, 0x428 }, { 0x463e08u, 0x4619a0u, 0x424 }, { 0x463e13u, 0x4619a0u, 0x428 },
    { 0x463e1fu, 0x4619a0u, 0x42c }, { 0x463e25u, 0x4619a0u, 0x43c }, { 0x463eddu, 0x4619a0u, 0x424 },
    { 0x45d535u, 0x45d530u, 0x0 }, { 0x457cb4u, 0x457c40u, 0x1c }, { 0x457cd2u, 0x457c40u, 0x1c }, { 0x457ce6u, 0x457c40u, 0x1c },
    { 0x42fd7cu, 0x42fd70u, 0x8 }, { 0x42fd94u, 0x42fd70u, 0x8 }, { 0x42fd9cu, 0x42fd70u, 0xc }, { 0x42fdd0u, 0x42fd70u, 0x8 },
    { 0x42fe08u, 0x42fd70u, 0x8 }, { 0x42fe1au, 0x42fd70u, 0x8 }, { 0x42fe22u, 0x42fd70u, 0xc }, { 0x42fe57u, 0x42fd70u, 0x8 },
    { 0x42fe8fu, 0x42fd70u, 0x8 }, { 0x42feaau, 0x42fd70u, 0x8 }, { 0x42febcu, 0x42fd70u, 0x8 }, { 0x42fec4u, 0x42fd70u, 0xc },
    { 0x42fef9u, 0x42fd70u, 0x8 }, { 0x42ff09u, 0x42fd70u, 0x8 }, { 0x42ff0fu, 0x42fd70u, 0xc }, { 0x42ff1fu, 0x42fd70u, 0x10 },
    { 0x46659cu, 0x466590u, 0x8 }, { 0x4665abu, 0x466590u, 0x8 }, { 0x4665b3u, 0x466590u, 0xc }, { 0x4665c2u, 0x466590u, 0x10 },
    { 0x4665c8u, 0x466590u, 0x20 }, { 0x4665d7u, 0x466590u, 0x8 }, { 0x4665e0u, 0x466590u, 0xc }, { 0x4665f0u, 0x466590u, 0x10 },
    { 0x466602u, 0x466590u, 0x8 }, { 0x466611u, 0x466590u, 0x8 }, { 0x466619u, 0x466590u, 0xc }, { 0x466628u, 0x466590u, 0x10 },
    { 0x46662eu, 0x466590u, 0x20 }, { 0x46663eu, 0x466590u, 0x8 }, { 0x466647u, 0x466590u, 0xc }, { 0x466657u, 0x466590u, 0x10 },
    /* batch 86 */
    { 0x41118fu, 0x410f10u, 0x8 }, { 0x4111acu, 0x410f10u, 0x8 }, { 0x4111c9u, 0x410f10u, 0x8 }, { 0x4111dfu, 0x410f10u, 0x8 },
    { 0x4111fcu, 0x410f10u, 0x8 }, { 0x411218u, 0x410f10u, 0x8 }, { 0x411235u, 0x410f10u, 0x8 }, { 0x411251u, 0x410f10u, 0x8 },
    { 0x41126eu, 0x410f10u, 0x8 }, { 0x41128au, 0x410f10u, 0x8 }, { 0x4112beu, 0x410f10u, 0x8 }, { 0x4112dbu, 0x410f10u, 0x8 },
    { 0x4112f7u, 0x410f10u, 0x8 }, { 0x411314u, 0x410f10u, 0x8 }, { 0x4113b2u, 0x410f10u, 0x8 }, { 0x4113cfu, 0x410f10u, 0x8 },
    { 0x4113ecu, 0x410f10u, 0x8 }, { 0x411402u, 0x410f10u, 0x8 }, { 0x41141fu, 0x410f10u, 0x8 }, { 0x411435u, 0x410f10u, 0x8 },
    { 0x411452u, 0x410f10u, 0x8 }, { 0x41175bu, 0x410f10u, 0xc }, { 0x411868u, 0x410f10u, 0xc }, { 0x41187fu, 0x410f10u, 0xc },
    { 0x41189cu, 0x410f10u, 0xc }, { 0x4118aeu, 0x410f10u, 0xc }, { 0x4118cbu, 0x410f10u, 0xc }, { 0x4118f4u, 0x410f10u, 0xc },
    { 0x411923u, 0x410f10u, 0xc }, { 0x41195bu, 0x410f10u, 0xc }, { 0x411987u, 0x410f10u, 0xc }, { 0x4119a4u, 0x410f10u, 0xc },
    { 0x4119bdu, 0x410f10u, 0xc }, { 0x4119dau, 0x410f10u, 0xc }, { 0x4119ffu, 0x410f10u, 0xc }, { 0x411a16u, 0x410f10u, 0xc },
    { 0x411a2au, 0x410f10u, 0xc }, { 0x411a41u, 0x410f10u, 0xc }, { 0x411a55u, 0x410f10u, 0xc }, { 0x411a72u, 0x410f10u, 0xc },
    { 0x411a89u, 0x410f10u, 0xc }, { 0x411d2au, 0x410f10u, 0xc }, { 0x411ddeu, 0x410f10u, 0xc }, { 0x411df5u, 0x410f10u, 0xc },
    { 0x411e12u, 0x410f10u, 0xc }, { 0x411e24u, 0x410f10u, 0xc }, { 0x411e41u, 0x410f10u, 0xc }, { 0x411e6au, 0x410f10u, 0xc },
    { 0x411e99u, 0x410f10u, 0xc }, { 0x411ed1u, 0x410f10u, 0xc }, { 0x411efdu, 0x410f10u, 0xc }, { 0x411f1au, 0x410f10u, 0xc },
    { 0x411f33u, 0x410f10u, 0xc }, { 0x411f50u, 0x410f10u, 0xc }, { 0x411f75u, 0x410f10u, 0xc }, { 0x411f8cu, 0x410f10u, 0xc },
    { 0x411fa0u, 0x410f10u, 0xc }, { 0x411fb7u, 0x410f10u, 0xc }, { 0x411fcbu, 0x410f10u, 0xc }, { 0x411fe8u, 0x410f10u, 0xc },
    { 0x411fffu, 0x410f10u, 0xc }, { 0x4121c2u, 0x410f10u, 0xc }, { 0x4121d2u, 0x410f10u, 0xc }, { 0x4121e9u, 0x410f10u, 0xc },
    { 0x4121fdu, 0x410f10u, 0xc }, { 0x412214u, 0x410f10u, 0xc }, { 0x412235u, 0x410f10u, 0xc }, { 0x41224cu, 0x410f10u, 0xc },
    { 0x41225eu, 0x410f10u, 0xc }, { 0x412275u, 0x410f10u, 0xc }, { 0x41238eu, 0x410f10u, 0xc }, { 0x4123a2u, 0x410f10u, 0xc },
    { 0x4123b9u, 0x410f10u, 0xc }, { 0x4123dau, 0x410f10u, 0xc }, { 0x4123f1u, 0x410f10u, 0xc }, { 0x412403u, 0x410f10u, 0xc },
    { 0x41241au, 0x410f10u, 0xc }, { 0x412477u, 0x410f10u, 0xc }, { 0x41248bu, 0x410f10u, 0xc }, { 0x4124a2u, 0x410f10u, 0xc },
    { 0x4124b6u, 0x410f10u, 0xc }, { 0x4124cdu, 0x410f10u, 0xc }, { 0x4124e1u, 0x410f10u, 0xc }, { 0x4124f8u, 0x410f10u, 0xc },
    { 0x4125dbu, 0x410f10u, 0xc }, { 0x4125efu, 0x410f10u, 0xc }, { 0x412606u, 0x410f10u, 0xc }, { 0x41261au, 0x410f10u, 0xc },
    { 0x41262eu, 0x410f10u, 0xc }, { 0x412645u, 0x410f10u, 0xc }, { 0x412759u, 0x410f10u, 0xc }, { 0x41276du, 0x410f10u, 0xc },
    { 0x412784u, 0x410f10u, 0xc }, { 0x412798u, 0x410f10u, 0xc }, { 0x412803u, 0x410f10u, 0xc }, { 0x412817u, 0x410f10u, 0xc },
    { 0x41282eu, 0x410f10u, 0xc }, { 0x412842u, 0x410f10u, 0xc }, { 0x412856u, 0x410f10u, 0xc }, { 0x41286du, 0x410f10u, 0xc },
    { 0x412990u, 0x410f10u, 0xc }, { 0x4129a4u, 0x410f10u, 0xc }, { 0x4129bbu, 0x410f10u, 0xc }, { 0x4129cfu, 0x410f10u, 0xc },
    { 0x4129e3u, 0x410f10u, 0xc }, { 0x4129fau, 0x410f10u, 0xc }, { 0x412b95u, 0x410f10u, 0xc }, { 0x412bc4u, 0x410f10u, 0xc },
    { 0x412bdbu, 0x410f10u, 0xc }, { 0x412befu, 0x410f10u, 0xc }, { 0x412c03u, 0x410f10u, 0xc }, { 0x412c1au, 0x410f10u, 0xc },
    { 0x412d1bu, 0x410f10u, 0xc }, { 0x412d2fu, 0x410f10u, 0xc }, { 0x412d46u, 0x410f10u, 0xc }, { 0x412d5au, 0x410f10u, 0xc },
    { 0x412d80u, 0x410f10u, 0xc }, { 0x412d97u, 0x410f10u, 0xc }, { 0x412f44u, 0x410f10u, 0xc }, { 0x412f58u, 0x410f10u, 0xc },
    { 0x412f6fu, 0x410f10u, 0xc }, { 0x412f81u, 0x410f10u, 0xc }, { 0x412f98u, 0x410f10u, 0xc }, { 0x4130f5u, 0x410f10u, 0xc },
    { 0x413109u, 0x410f10u, 0xc }, { 0x413120u, 0x410f10u, 0xc }, { 0x413139u, 0x410f10u, 0xc }, { 0x413150u, 0x410f10u, 0xc },
    { 0x413164u, 0x410f10u, 0xc }, { 0x41317bu, 0x410f10u, 0xc }, { 0x41318fu, 0x410f10u, 0xc }, { 0x4131b5u, 0x410f10u, 0xc },
    { 0x4131ccu, 0x410f10u, 0xc }, { 0x4132d0u, 0x410f10u, 0xc }, { 0x4132e4u, 0x410f10u, 0xc }, { 0x4132fbu, 0x410f10u, 0xc },
    { 0x41330fu, 0x410f10u, 0xc }, { 0x413340u, 0x410f10u, 0xc }, { 0x413357u, 0x410f10u, 0xc }, { 0x4134edu, 0x410f10u, 0xc },
    { 0x413509u, 0x410f10u, 0xc }, { 0x413520u, 0x410f10u, 0xc }, { 0x413534u, 0x410f10u, 0xc }, { 0x413685u, 0x410f10u, 0xc },
    { 0x4136a1u, 0x410f10u, 0xc }, { 0x4136b8u, 0x410f10u, 0xc }, { 0x4136ccu, 0x410f10u, 0xc }, { 0x413780u, 0x410f10u, 0xc },
    { 0x413794u, 0x410f10u, 0xc }, { 0x4137abu, 0x410f10u, 0xc }, { 0x4137bfu, 0x410f10u, 0xc }, { 0x413975u, 0x410f10u, 0xc },
    { 0x413989u, 0x410f10u, 0xc }, { 0x4139a0u, 0x410f10u, 0xc }, { 0x4139c6u, 0x410f10u, 0xc }, { 0x4139ddu, 0x410f10u, 0xc },
    { 0x413a99u, 0x410f10u, 0xc }, { 0x413ab3u, 0x410f10u, 0xc }, { 0x413acau, 0x410f10u, 0xc }, { 0x413ae2u, 0x410f10u, 0xc },
    { 0x413af9u, 0x410f10u, 0xc }, { 0x413becu, 0x410f10u, 0xc }, { 0x413c00u, 0x410f10u, 0xc }, { 0x413c17u, 0x410f10u, 0xc },
    { 0x413c3du, 0x410f10u, 0xc }, { 0x413c54u, 0x410f10u, 0xc }, { 0x413d33u, 0x410f10u, 0xc }, { 0x413d47u, 0x410f10u, 0xc },
    { 0x413d5eu, 0x410f10u, 0xc }, { 0x413d72u, 0x410f10u, 0xc }, { 0x413d86u, 0x410f10u, 0xc }, { 0x413d9du, 0x410f10u, 0xc },
    { 0x413ff7u, 0x410f10u, 0xc }, { 0x414008u, 0x410f10u, 0xc }, { 0x414029u, 0x410f10u, 0xc }, { 0x414040u, 0x410f10u, 0xc },
    { 0x4141e5u, 0x410f10u, 0xc }, { 0x414224u, 0x410f10u, 0xc }, { 0x41423bu, 0x410f10u, 0xc }, { 0x41424fu, 0x410f10u, 0xc },
    { 0x41447du, 0x410f10u, 0xc }, { 0x41448eu, 0x410f10u, 0xc }, { 0x4144aau, 0x410f10u, 0xc }, { 0x4144c1u, 0x410f10u, 0xc },
    { 0x4144dbu, 0x410f10u, 0xc }, { 0x4144f2u, 0x410f10u, 0xc }, { 0x414698u, 0x410f10u, 0xc }, { 0x4146a9u, 0x410f10u, 0xc },
    { 0x4146c5u, 0x410f10u, 0xc }, { 0x4146dcu, 0x410f10u, 0xc }, { 0x4146f6u, 0x410f10u, 0xc }, { 0x41470du, 0x410f10u, 0xc },
    { 0x4148e5u, 0x410f10u, 0xc }, { 0x4148f9u, 0x410f10u, 0xc }, { 0x414910u, 0x410f10u, 0xc }, { 0x414924u, 0x410f10u, 0xc },
    { 0x414aa1u, 0x410f10u, 0xc }, { 0x414ab5u, 0x410f10u, 0xc }, { 0x414accu, 0x410f10u, 0xc }, { 0x414ae0u, 0x410f10u, 0xc },
    { 0x414af4u, 0x410f10u, 0xc }, { 0x414b0bu, 0x410f10u, 0xc }, { 0x414cb1u, 0x410f10u, 0xc }, { 0x414d34u, 0x410f10u, 0xc },
    { 0x414d48u, 0x410f10u, 0xc }, { 0x414d5fu, 0x410f10u, 0xc }, { 0x414d73u, 0x410f10u, 0xc }, { 0x414e0eu, 0x410f10u, 0xc },
    { 0x414e22u, 0x410f10u, 0xc }, { 0x414e39u, 0x410f10u, 0xc }, { 0x414e4du, 0x410f10u, 0xc }, { 0x414f0cu, 0x410f10u, 0xc },
    { 0x414f20u, 0x410f10u, 0xc }, { 0x414f37u, 0x410f10u, 0xc }, { 0x414f49u, 0x410f10u, 0xc }, { 0x414f60u, 0x410f10u, 0xc },
    { 0x415164u, 0x410f10u, 0xc }, { 0x415175u, 0x410f10u, 0xc }, { 0x41518du, 0x410f10u, 0xc }, { 0x4151a4u, 0x410f10u, 0xc },
    { 0x4151fau, 0x410f10u, 0xc }, { 0x41520eu, 0x410f10u, 0xc }, { 0x415225u, 0x410f10u, 0xc }, { 0x415239u, 0x410f10u, 0xc },
    { 0x41547cu, 0x410f10u, 0xc }, { 0x41548eu, 0x410f10u, 0xc }, { 0x4154a5u, 0x410f10u, 0xc }, { 0x4154b5u, 0x410f10u, 0xc },
    { 0x4154ccu, 0x410f10u, 0xc }, { 0x41553fu, 0x410f10u, 0xc }, { 0x415553u, 0x410f10u, 0xc }, { 0x41556au, 0x410f10u, 0xc },
    { 0x41557cu, 0x410f10u, 0xc }, { 0x415593u, 0x410f10u, 0xc }, { 0x415767u, 0x410f10u, 0xc }, { 0x415778u, 0x410f10u, 0xc },
    { 0x415799u, 0x410f10u, 0xc }, { 0x4157abu, 0x410f10u, 0xc }, { 0x4157c2u, 0x410f10u, 0xc }, { 0x4157d9u, 0x410f10u, 0xc },
    { 0x41586eu, 0x410f10u, 0xc }, { 0x415888u, 0x410f10u, 0xc }, { 0x41589fu, 0x410f10u, 0xc }, { 0x4158b3u, 0x410f10u, 0xc },
    { 0x4158cau, 0x410f10u, 0xc }, { 0x415c98u, 0x410f10u, 0xc }, { 0x415ca9u, 0x410f10u, 0xc }, { 0x415ccau, 0x410f10u, 0xc },
    { 0x415cdcu, 0x410f10u, 0xc }, { 0x415cf3u, 0x410f10u, 0xc }, { 0x415d0au, 0x410f10u, 0xc }, { 0x415e0bu, 0x410f10u, 0xc },
    { 0x415e1fu, 0x410f10u, 0xc }, { 0x415e36u, 0x410f10u, 0xc }, { 0x415e4eu, 0x410f10u, 0xc }, { 0x415e65u, 0x410f10u, 0xc },
    { 0x415efbu, 0x410f10u, 0xc }, { 0x415f0fu, 0x410f10u, 0xc }, { 0x415f26u, 0x410f10u, 0xc }, { 0x415f3au, 0x410f10u, 0xc },
    { 0x415f60u, 0x410f10u, 0xc }, { 0x415f77u, 0x410f10u, 0xc }, { 0x4160cbu, 0x410f10u, 0xc }, { 0x4160dcu, 0x410f10u, 0xc },
    { 0x4160fdu, 0x410f10u, 0xc }, { 0x41610fu, 0x410f10u, 0xc }, { 0x416126u, 0x410f10u, 0xc }, { 0x41613du, 0x410f10u, 0xc },
    { 0x4161d9u, 0x410f10u, 0xc }, { 0x4161f5u, 0x410f10u, 0xc }, { 0x41620cu, 0x410f10u, 0xc }, { 0x416220u, 0x410f10u, 0xc },
    { 0x416371u, 0x410f10u, 0xc }, { 0x416382u, 0x410f10u, 0xc }, { 0x4163a3u, 0x410f10u, 0xc }, { 0x4163b5u, 0x410f10u, 0xc },
    { 0x4163ccu, 0x410f10u, 0xc }, { 0x4163e3u, 0x410f10u, 0xc }, { 0x416456u, 0x410f10u, 0xc }, { 0x41652du, 0x410f10u, 0xc },
    { 0x416544u, 0x410f10u, 0xc }, { 0x41655eu, 0x410f10u, 0xc }, { 0x4165c2u, 0x410f10u, 0xc }, { 0x4165d6u, 0x410f10u, 0xc },
    { 0x4165edu, 0x410f10u, 0xc }, { 0x416601u, 0x410f10u, 0xc }, { 0x416618u, 0x410f10u, 0xc }, { 0x41662cu, 0x410f10u, 0xc },
    { 0x416643u, 0x410f10u, 0xc }, { 0x416657u, 0x410f10u, 0xc }, { 0x41666eu, 0x410f10u, 0xc }, { 0x416749u, 0x410f10u, 0xc },
    { 0x41675du, 0x410f10u, 0xc }, { 0x416774u, 0x410f10u, 0xc }, { 0x416788u, 0x410f10u, 0xc }, { 0x41679fu, 0x410f10u, 0xc },
    { 0x4167b7u, 0x410f10u, 0xc }, { 0x4167ceu, 0x410f10u, 0xc }, { 0x4168a2u, 0x410f10u, 0xc }, { 0x4168b6u, 0x410f10u, 0xc },
    { 0x4168cdu, 0x410f10u, 0xc }, { 0x4168e1u, 0x410f10u, 0xc }, { 0x4168f8u, 0x410f10u, 0xc }, { 0x41690cu, 0x410f10u, 0xc },
    { 0x416923u, 0x410f10u, 0xc }, { 0x41693bu, 0x410f10u, 0xc }, { 0x416952u, 0x410f10u, 0xc }, { 0x416a96u, 0x410f10u, 0xc },
    { 0x416aaau, 0x410f10u, 0xc }, { 0x416ac1u, 0x410f10u, 0xc }, { 0x416ad5u, 0x410f10u, 0xc }, { 0x416aecu, 0x410f10u, 0xc },
    { 0x416b00u, 0x410f10u, 0xc }, { 0x416b17u, 0x410f10u, 0xc }, { 0x416b39u, 0x410f10u, 0xc }, { 0x416b50u, 0x410f10u, 0xc },
    { 0x416b64u, 0x410f10u, 0xc }, { 0x416b7bu, 0x410f10u, 0xc }, { 0x416d7cu, 0x410f10u, 0xc }, { 0x416d90u, 0x410f10u, 0xc },
    { 0x416da7u, 0x410f10u, 0xc }, { 0x416dbbu, 0x410f10u, 0xc }, { 0x416dcfu, 0x410f10u, 0xc }, { 0x416de6u, 0x410f10u, 0xc },
    { 0x416febu, 0x410f10u, 0xc }, { 0x416ffbu, 0x410f10u, 0xc }, { 0x417012u, 0x410f10u, 0xc }, { 0x417026u, 0x410f10u, 0xc },
    { 0x4170d8u, 0x410f10u, 0xc }, { 0x4170ecu, 0x410f10u, 0xc }, { 0x417103u, 0x410f10u, 0xc }, { 0x417115u, 0x410f10u, 0xc },
    { 0x41712cu, 0x410f10u, 0xc }, { 0x417205u, 0x410f10u, 0xc }, { 0x417219u, 0x410f10u, 0xc }, { 0x417230u, 0x410f10u, 0xc },
    { 0x417244u, 0x410f10u, 0xc }, { 0x417258u, 0x410f10u, 0xc }, { 0x41726fu, 0x410f10u, 0xc }, { 0x417324u, 0x410f10u, 0xc },
    { 0x417338u, 0x410f10u, 0xc }, { 0x41734fu, 0x410f10u, 0xc }, { 0x417363u, 0x410f10u, 0xc }, { 0x417422u, 0x410f10u, 0xc },
    { 0x417436u, 0x410f10u, 0xc }, { 0x41744du, 0x410f10u, 0xc }, { 0x417461u, 0x410f10u, 0xc }, { 0x4175a2u, 0x410f10u, 0xc },
    { 0x4175b4u, 0x410f10u, 0xc }, { 0x4175cbu, 0x410f10u, 0xc }, { 0x4175edu, 0x410f10u, 0xc }, { 0x417604u, 0x410f10u, 0xc },
    { 0x417715u, 0x410f10u, 0xc }, { 0x417727u, 0x410f10u, 0xc }, { 0x41773eu, 0x410f10u, 0xc }, { 0x417768u, 0x410f10u, 0xc },
    { 0x41777fu, 0x410f10u, 0xc }, { 0x417800u, 0x410f10u, 0xc }, { 0x417814u, 0x410f10u, 0xc }, { 0x41782bu, 0x410f10u, 0xc },
    { 0x41783fu, 0x410f10u, 0xc }, { 0x417853u, 0x410f10u, 0xc }, { 0x41786au, 0x410f10u, 0xc }, { 0x417971u, 0x410f10u, 0xc },
    { 0x417985u, 0x410f10u, 0xc }, { 0x41799cu, 0x410f10u, 0xc }, { 0x4179b0u, 0x410f10u, 0xc }, { 0x417a60u, 0x410f10u, 0xc },
    { 0x417a74u, 0x410f10u, 0xc }, { 0x417a8bu, 0x410f10u, 0xc }, { 0x417a9du, 0x410f10u, 0xc }, { 0x417ab4u, 0x410f10u, 0xc },
    { 0x417b5bu, 0x410f10u, 0xc }, { 0x417b6fu, 0x410f10u, 0xc }, { 0x417b86u, 0x410f10u, 0xc }, { 0x417b9au, 0x410f10u, 0xc },
    { 0x417d5eu, 0x410f10u, 0xc }, { 0x417d70u, 0x410f10u, 0xc }, { 0x417d87u, 0x410f10u, 0xc }, { 0x417db2u, 0x410f10u, 0xc },
    { 0x417dc9u, 0x410f10u, 0xc }, { 0x417e17u, 0x410f10u, 0xc }, { 0x417e2eu, 0x410f10u, 0xc }, { 0x417e9du, 0x410f10u, 0xc },
    { 0x417eb1u, 0x410f10u, 0xc }, { 0x417ec8u, 0x410f10u, 0xc }, { 0x417edcu, 0x410f10u, 0xc }, { 0x417ef0u, 0x410f10u, 0xc },
    { 0x417f07u, 0x410f10u, 0xc }, { 0x41816au, 0x410f10u, 0xc }, { 0x41817eu, 0x410f10u, 0xc }, { 0x418195u, 0x410f10u, 0xc },
    { 0x4181a9u, 0x410f10u, 0xc }, { 0x4181bdu, 0x410f10u, 0xc }, { 0x4181d4u, 0x410f10u, 0xc }, { 0x418387u, 0x410f10u, 0xc },
    { 0x41839bu, 0x410f10u, 0xc }, { 0x4183b2u, 0x410f10u, 0xc }, { 0x4183c6u, 0x410f10u, 0xc }, { 0x4183dau, 0x410f10u, 0xc },
    { 0x4183f1u, 0x410f10u, 0xc }, { 0x4184cdu, 0x410f10u, 0xc }, { 0x4184e1u, 0x410f10u, 0xc }, { 0x4184f8u, 0x410f10u, 0xc },
    { 0x41850cu, 0x410f10u, 0xc }, { 0x418523u, 0x410f10u, 0xc }, { 0x418537u, 0x410f10u, 0xc }, { 0x41854eu, 0x410f10u, 0xc },
    { 0x418566u, 0x410f10u, 0xc }, { 0x41857du, 0x410f10u, 0xc }, { 0x41871fu, 0x410f10u, 0xc }, { 0x418733u, 0x410f10u, 0xc },
    { 0x41874au, 0x410f10u, 0xc }, { 0x41875eu, 0x410f10u, 0xc }, { 0x4188ddu, 0x410f10u, 0xc }, { 0x4188eeu, 0x410f10u, 0xc },
    { 0x41890fu, 0x410f10u, 0xc }, { 0x418921u, 0x410f10u, 0xc }, { 0x418938u, 0x410f10u, 0xc }, { 0x41894fu, 0x410f10u, 0xc },
    { 0x418be4u, 0x410f10u, 0xc }, { 0x418bf5u, 0x410f10u, 0xc }, { 0x418c16u, 0x410f10u, 0xc }, { 0x418c28u, 0x410f10u, 0xc },
    { 0x418c3fu, 0x410f10u, 0xc }, { 0x418c56u, 0x410f10u, 0xc }, { 0x418f6fu, 0x410f10u, 0xc }, { 0x418f83u, 0x410f10u, 0xc },
    { 0x418f9au, 0x410f10u, 0xc }, { 0x418fb3u, 0x410f10u, 0xc }, { 0x418fcau, 0x410f10u, 0xc }, { 0x41909eu, 0x410f10u, 0xc },
    { 0x4190b2u, 0x410f10u, 0xc }, { 0x4190c9u, 0x410f10u, 0xc }, { 0x4191adu, 0x410f10u, 0xc }, { 0x4191c1u, 0x410f10u, 0xc },
    { 0x4191d8u, 0x410f10u, 0xc }, { 0x4191ecu, 0x410f10u, 0xc }, { 0x419200u, 0x410f10u, 0xc }, { 0x419217u, 0x410f10u, 0xc },
    { 0x41954eu, 0x410f10u, 0xc }, { 0x41955eu, 0x410f10u, 0xc }, { 0x419575u, 0x410f10u, 0xc }, { 0x419589u, 0x410f10u, 0xc },
    { 0x41961eu, 0x410f10u, 0xc }, { 0x419632u, 0x410f10u, 0xc }, { 0x419649u, 0x410f10u, 0xc }, { 0x41965du, 0x410f10u, 0xc },
    { 0x41981eu, 0x410f10u, 0xc }, { 0x419832u, 0x410f10u, 0xc }, { 0x419849u, 0x410f10u, 0xc }, { 0x41985du, 0x410f10u, 0xc },
    { 0x41993au, 0x410f10u, 0xc }, { 0x41994eu, 0x410f10u, 0xc }, { 0x419965u, 0x410f10u, 0xc }, { 0x419979u, 0x410f10u, 0xc },
    { 0x419a76u, 0x410f10u, 0xc }, { 0x419a8au, 0x410f10u, 0xc }, { 0x419aa7u, 0x410f10u, 0xc }, { 0x419ac1u, 0x410f10u, 0xc },
    { 0x419b98u, 0x410f10u, 0xc }, { 0x419bacu, 0x410f10u, 0xc }, { 0x419bc9u, 0x410f10u, 0xc }, { 0x419be3u, 0x410f10u, 0xc },
    { 0x419bf7u, 0x410f10u, 0xc }, { 0x419c14u, 0x410f10u, 0xc }, { 0x419e18u, 0x410f10u, 0xc }, { 0x419e3cu, 0x410f10u, 0xc },
    { 0x419e6du, 0x410f10u, 0xc }, { 0x419e8au, 0x410f10u, 0xc }, { 0x419ea4u, 0x410f10u, 0xc }, { 0x419eb8u, 0x410f10u, 0xc },
    { 0x419ed5u, 0x410f10u, 0xc }, { 0x41a271u, 0x410f10u, 0xc }, { 0x41a295u, 0x410f10u, 0xc }, { 0x41a2c6u, 0x410f10u, 0xc },
    { 0x41a2e3u, 0x410f10u, 0xc }, { 0x41a2fdu, 0x410f10u, 0xc }, { 0x41a311u, 0x410f10u, 0xc }, { 0x41a32eu, 0x410f10u, 0xc },
    { 0x41a7e5u, 0x410f10u, 0xc }, { 0x41a7f6u, 0x410f10u, 0xc }, { 0x41a835u, 0x410f10u, 0xc }, { 0x41a84cu, 0x410f10u, 0xc },
    { 0x41a958u, 0x410f10u, 0xc }, { 0x41a96cu, 0x410f10u, 0xc }, { 0x41a989u, 0x410f10u, 0xc }, { 0x41a9a3u, 0x410f10u, 0xc },
    { 0x41a9b7u, 0x410f10u, 0xc }, { 0x41a9d4u, 0x410f10u, 0xc }, { 0x41acddu, 0x410f10u, 0xc }, { 0x41acf1u, 0x410f10u, 0xc },
    { 0x41ad0eu, 0x410f10u, 0xc }, { 0x41ad28u, 0x410f10u, 0xc }, { 0x41ad3cu, 0x410f10u, 0xc }, { 0x41ad59u, 0x410f10u, 0xc },
    { 0x41af07u, 0x410f10u, 0x8 }, { 0x41af1bu, 0x410f10u, 0x8 }, { 0x41af32u, 0x410f10u, 0x8 }, { 0x41af46u, 0x410f10u, 0x8 },
    { 0x41af5au, 0x410f10u, 0x8 }, { 0x41af71u, 0x410f10u, 0x8 },
    /* batch 85 */
    { 0x4713e5u, 0x471280u, 0x188 }, { 0x471446u, 0x471280u, 0x188 }, { 0x4714e1u, 0x471280u, 0x188 }, { 0x4715d7u, 0x471280u, 0x188 },
    { 0x47164bu, 0x471280u, 0x188 }, { 0x47168cu, 0x471280u, 0x188 }, { 0x4716abu, 0x471280u, 0x188 }, { 0x4717e9u, 0x471280u, 0x188 },
    { 0x4717f3u, 0x471280u, 0x19c }, { 0x471826u, 0x471280u, 0x188 }, { 0x471840u, 0x471280u, 0x188 }, { 0x471850u, 0x471280u, 0x190 },
    { 0x47185cu, 0x471280u, 0x198 }, { 0x471903u, 0x471280u, 0x188 }, { 0x47196eu, 0x471280u, 0x188 }, { 0x4719acu, 0x471280u, 0x188 },
    { 0x471a33u, 0x471280u, 0x188 }, { 0x471a8eu, 0x471280u, 0x188 }, { 0x471be3u, 0x471280u, 0x188 }, { 0x471c7fu, 0x471280u, 0x188 },
    { 0x471cbcu, 0x471280u, 0x188 }, { 0x471cd8u, 0x471280u, 0x188 }, { 0x471cfbu, 0x471280u, 0x18c }, { 0x471d9du, 0x471280u, 0x188 },
    { 0x471f4bu, 0x471280u, 0x188 }, { 0x4720adu, 0x471280u, 0x188 }, { 0x47210eu, 0x471280u, 0x188 }, { 0x472124u, 0x471280u, 0x18c },
    { 0x47212cu, 0x471280u, 0x188 }, { 0x47219bu, 0x471280u, 0x188 }, { 0x4723d7u, 0x471280u, 0x188 }, { 0x4723e1u, 0x471280u, 0x1a4 },
    { 0x472445u, 0x471280u, 0x188 }, { 0x47245eu, 0x471280u, 0x188 }, { 0x472470u, 0x471280u, 0x188 }, { 0x47247au, 0x471280u, 0x188 },
    { 0x472488u, 0x471280u, 0x18c }, { 0x472492u, 0x471280u, 0x198 }, { 0x472527u, 0x471280u, 0x188 }, { 0x472540u, 0x471280u, 0x188 },
    { 0x4725b6u, 0x471280u, 0x188 }, { 0x4725c0u, 0x471280u, 0x1a4 }, { 0x472625u, 0x471280u, 0x188 }, { 0x47265eu, 0x471280u, 0x188 },
    { 0x472668u, 0x471280u, 0x188 }, { 0x472672u, 0x471280u, 0x18c }, { 0x4726b9u, 0x471280u, 0x188 }, { 0x4726c5u, 0x471280u, 0x190 },
    { 0x4726fau, 0x471280u, 0x188 }, { 0x472791u, 0x471280u, 0x188 }, { 0x47279bu, 0x471280u, 0x1a4 }, { 0x4727ffu, 0x471280u, 0x188 },
    { 0x472818u, 0x471280u, 0x188 }, { 0x47282au, 0x471280u, 0x188 }, { 0x472834u, 0x471280u, 0x188 }, { 0x472842u, 0x471280u, 0x18c },
    { 0x47284cu, 0x471280u, 0x198 }, { 0x472af3u, 0x471280u, 0x188 }, { 0x472b1cu, 0x471280u, 0x188 }, { 0x472b28u, 0x471280u, 0x190 },
    { 0x472bfcu, 0x471280u, 0x188 }, { 0x472cb0u, 0x471280u, 0x188 }, { 0x472e11u, 0x471280u, 0x188 }, { 0x472e41u, 0x471280u, 0x188 },
    { 0x472e52u, 0x471280u, 0x188 }, { 0x472f84u, 0x471280u, 0x188 }, { 0x4730b1u, 0x471280u, 0x188 }, { 0x4730f3u, 0x471280u, 0x188 },
    { 0x473150u, 0x471280u, 0x188 }, { 0x47315au, 0x471280u, 0x1a4 }, { 0x473169u, 0x471280u, 0x188 }, { 0x473389u, 0x471280u, 0x188 },
    { 0x4735afu, 0x471280u, 0x188 }, { 0x4735d1u, 0x471280u, 0x188 }, { 0x473661u, 0x471280u, 0x188 }, { 0x473841u, 0x471280u, 0x188 },
    { 0x47389eu, 0x471280u, 0x188 }, { 0x4738a8u, 0x471280u, 0x1a4 }, { 0x473abfu, 0x471280u, 0x188 }, { 0x473be7u, 0x471280u, 0x188 },
    { 0x473c25u, 0x471280u, 0x188 }, { 0x473c3du, 0x471280u, 0x188 }, { 0x473c4cu, 0x471280u, 0x188 }, { 0x473c6bu, 0x471280u, 0x188 },
    { 0x473caeu, 0x471280u, 0x188 }, { 0x473cfbu, 0x471280u, 0x188 }, { 0x473d20u, 0x471280u, 0x188 }, { 0x473d25u, 0x471280u, 0x18c },
    { 0x473d41u, 0x471280u, 0x18c }, { 0x473d7fu, 0x471280u, 0x188 }, { 0x473d98u, 0x471280u, 0x188 }, { 0x473dc4u, 0x471280u, 0x188 },
    { 0x473e14u, 0x471280u, 0x188 }, { 0x473e1eu, 0x471280u, 0x1a4 }, { 0x473e82u, 0x471280u, 0x188 }, { 0x473eb9u, 0x471280u, 0x188 },
    { 0x473ec3u, 0x471280u, 0x188 }, { 0x473ecdu, 0x471280u, 0x18c }, { 0x473f40u, 0x471280u, 0x188 }, { 0x47400au, 0x471280u, 0x188 },
    { 0x47406du, 0x471280u, 0x188 }, { 0x474079u, 0x471280u, 0x190 }, { 0x4740b8u, 0x471280u, 0x188 }, { 0x474112u, 0x471280u, 0x188 },
    { 0x47411cu, 0x471280u, 0x1a4 }, { 0x474180u, 0x471280u, 0x188 }, { 0x474199u, 0x471280u, 0x188 }, { 0x474205u, 0x471280u, 0x188 },
    { 0x474254u, 0x471280u, 0x188 }, { 0x474261u, 0x471280u, 0x188 }, { 0x474342u, 0x471280u, 0x188 }, { 0x474359u, 0x471280u, 0x1a4 },
    { 0x474367u, 0x471280u, 0x1c0 }, { 0x47437au, 0x471280u, 0x188 }, { 0x4743d8u, 0x471280u, 0x188 }, { 0x4743e2u, 0x471280u, 0x1a4 },
    { 0x474447u, 0x471280u, 0x188 }, { 0x47451cu, 0x471280u, 0x188 }, { 0x474608u, 0x471280u, 0x188 }, { 0x474640u, 0x471280u, 0x188 },
    { 0x474662u, 0x471280u, 0x188 }, { 0x474705u, 0x471280u, 0x188 }, { 0x474724u, 0x471280u, 0x188 }, { 0x4747b5u, 0x471280u, 0x188 },
    { 0x4747bfu, 0x471280u, 0x1a4 }, { 0x474823u, 0x471280u, 0x188 }, { 0x47483cu, 0x471280u, 0x188 }, { 0x474892u, 0x471280u, 0x188 },
    { 0x4748beu, 0x471280u, 0x188 }, { 0x4748cfu, 0x471280u, 0x188 }, { 0x474980u, 0x471280u, 0x188 }, { 0x4749c2u, 0x471280u, 0x188 },
    { 0x4749ccu, 0x471280u, 0x1a4 }, { 0x474a30u, 0x471280u, 0x188 }, { 0x474a81u, 0x471280u, 0x188 }, { 0x474ab6u, 0x471280u, 0x188 },
    { 0x474ac7u, 0x471280u, 0x188 }, { 0x474acfu, 0x471280u, 0x188 }, { 0x474d51u, 0x471280u, 0x188 }, { 0x474d59u, 0x471280u, 0x188 },
    { 0x474db4u, 0x471280u, 0x188 }, { 0x474dd0u, 0x471280u, 0x188 }, { 0x474e96u, 0x471280u, 0x188 }, { 0x474ebfu, 0x471280u, 0x188 },
    { 0x474f48u, 0x471280u, 0x188 }, { 0x474f52u, 0x471280u, 0x1a4 }, { 0x474fb6u, 0x471280u, 0x188 }, { 0x47502du, 0x471280u, 0x188 },
    { 0x475037u, 0x471280u, 0x1a4 }, { 0x47509bu, 0x471280u, 0x188 }, { 0x475244u, 0x471280u, 0x188 }, { 0x4752b7u, 0x471280u, 0x188 },
    { 0x4752deu, 0x471280u, 0x188 }, { 0x475302u, 0x471280u, 0x1a0 }, { 0x4753c6u, 0x471280u, 0x188 }, { 0x475475u, 0x471280u, 0x188 },
    { 0x4754b4u, 0x471280u, 0x188 }, { 0x475530u, 0x471280u, 0x188 }, { 0x475575u, 0x471280u, 0x188 }, { 0x4755acu, 0x471280u, 0x188 },
    { 0x4755d7u, 0x471280u, 0x1a4 }, { 0x475611u, 0x471280u, 0x188 }, { 0x47563cu, 0x471280u, 0x1a4 }, { 0x475667u, 0x471280u, 0x1c0 },
    { 0x4756a1u, 0x471280u, 0x188 }, { 0x4756ccu, 0x471280u, 0x1a4 }, { 0x4756f7u, 0x471280u, 0x1c0 }, { 0x475724u, 0x471280u, 0x188 },
    { 0x47574fu, 0x471280u, 0x188 }, { 0x475a84u, 0x471280u, 0x188 }, { 0x475bc0u, 0x471280u, 0x188 }, { 0x475c62u, 0x471280u, 0x188 },
    { 0x475c74u, 0x471280u, 0x1a4 }, { 0x475c7eu, 0x471280u, 0x1c0 }, { 0x475ca5u, 0x471280u, 0x188 }, { 0x475cb3u, 0x471280u, 0x1a4 },
    { 0x475cbdu, 0x471280u, 0x1b0 }, { 0x475ccbu, 0x471280u, 0x188 }, { 0x475d4fu, 0x471280u, 0x188 }, { 0x475dd6u, 0x471280u, 0x188 },
    { 0x475ec6u, 0x471280u, 0x188 }, { 0x475eceu, 0x471280u, 0x188 }, { 0x475efbu, 0x471280u, 0x188 }, { 0x475fccu, 0x471280u, 0x188 },
    { 0x475fd1u, 0x471280u, 0x188 }, { 0x475fe9u, 0x471280u, 0x188 }, { 0x47601fu, 0x471280u, 0x188 }, { 0x476074u, 0x471280u, 0x188 },
    { 0x4760bbu, 0x471280u, 0x188 }, { 0x4761a3u, 0x471280u, 0x188 }, { 0x476228u, 0x471280u, 0x188 }, { 0x476322u, 0x471280u, 0x188 },
    { 0x476471u, 0x471280u, 0x188 }, { 0x476487u, 0x471280u, 0x188 }, { 0x4764fau, 0x471280u, 0x188 }, { 0x47656bu, 0x471280u, 0x188 },
    { 0x4765c4u, 0x471280u, 0x188 }, { 0x476657u, 0x471280u, 0x188 }, { 0x4766abu, 0x471280u, 0x188 }, { 0x47671cu, 0x471280u, 0x188 },
    { 0x476771u, 0x471280u, 0x188 }, { 0x4767d4u, 0x471280u, 0x188 }, { 0x476837u, 0x471280u, 0x188 }, { 0x476848u, 0x471280u, 0x188 },
    { 0x476866u, 0x471280u, 0x188 }, { 0x476892u, 0x471280u, 0x188 }, { 0x4768bdu, 0x471280u, 0x188 }, { 0x4768e0u, 0x471280u, 0x188 },
    { 0x4768eau, 0x471280u, 0x190 }, { 0x476987u, 0x471280u, 0x188 }, { 0x476a3bu, 0x471280u, 0x188 }, { 0x476a64u, 0x471280u, 0x188 },
    { 0x476a7au, 0x471280u, 0x188 }, { 0x476a82u, 0x471280u, 0x188 }, { 0x476a8au, 0x471280u, 0x188 }, { 0x476a92u, 0x471280u, 0x188 },
    { 0x476ac1u, 0x471280u, 0x188 }, { 0x476b65u, 0x471280u, 0x188 },
    /* batch 84 */
    { 0x407a1cu, 0x4079f0u, 0x168 }, { 0x407a2eu, 0x4079f0u, 0x168 }, { 0x407b95u, 0x4079f0u, 0x168 }, { 0x407beau, 0x4079f0u, 0x178 },
    { 0x407c60u, 0x4079f0u, 0x168 }, { 0x407c7au, 0x4079f0u, 0x178 }, { 0x407d05u, 0x4079f0u, 0x168 }, { 0x407d17u, 0x4079f0u, 0x168 },
    { 0x407e80u, 0x4079f0u, 0x168 }, { 0x407e88u, 0x4079f0u, 0x168 }, { 0x407fbau, 0x4079f0u, 0x168 }, { 0x407fd4u, 0x4079f0u, 0x168 },
    { 0x408095u, 0x4079f0u, 0x168 }, { 0x40809du, 0x4079f0u, 0x168 }, { 0x40820bu, 0x4079f0u, 0x168 }, { 0x40826au, 0x4079f0u, 0x178 },
    { 0x408272u, 0x4079f0u, 0x168 }, { 0x4082d5u, 0x4079f0u, 0x168 }, { 0x40849bu, 0x4079f0u, 0x168 }, { 0x4084dcu, 0x4079f0u, 0x168 },
    { 0x4085bfu, 0x4079f0u, 0x168 }, { 0x4085c7u, 0x4079f0u, 0x168 }, { 0x40863au, 0x4079f0u, 0x168 }, { 0x40871cu, 0x4079f0u, 0x168 },
    { 0x408724u, 0x4079f0u, 0x168 }, { 0x408841u, 0x4079f0u, 0x168 }, { 0x408853u, 0x4079f0u, 0x168 }, { 0x4088b1u, 0x4079f0u, 0x168 },
    { 0x408927u, 0x4079f0u, 0x168 }, { 0x4089b5u, 0x4079f0u, 0x168 }, { 0x408a0bu, 0x4079f0u, 0x178 }, { 0x408a61u, 0x4079f0u, 0x188 },
    { 0x408ad3u, 0x4079f0u, 0x168 }, { 0x408b38u, 0x4079f0u, 0x178 }, { 0x408b8eu, 0x4079f0u, 0x188 }, { 0x408bb3u, 0x4079f0u, 0x168 },
    { 0x408bbbu, 0x4079f0u, 0x168 }, { 0x408c5cu, 0x4079f0u, 0x168 }, { 0x408cfau, 0x4079f0u, 0x168 }, { 0x408d9du, 0x4079f0u, 0x168 },
    { 0x408e16u, 0x4079f0u, 0x168 }, { 0x408e1eu, 0x4079f0u, 0x168 }, { 0x408ec5u, 0x4079f0u, 0x168 }, { 0x408fddu, 0x4079f0u, 0x168 },
    { 0x408fe5u, 0x4079f0u, 0x168 }, { 0x409160u, 0x4079f0u, 0x168 }, { 0x4092ccu, 0x4079f0u, 0x168 }, { 0x4092d8u, 0x4079f0u, 0x168 },
    { 0x40934cu, 0x4079f0u, 0x168 }, { 0x40936eu, 0x4079f0u, 0x168 }, { 0x40945cu, 0x4079f0u, 0x168 }, { 0x4094b1u, 0x4079f0u, 0x178 },
    { 0x409555u, 0x4079f0u, 0x168 }, { 0x4095aau, 0x4079f0u, 0x178 }, { 0x409758u, 0x4079f0u, 0x168 }, { 0x4097efu, 0x4079f0u, 0x168 },
    { 0x409806u, 0x4079f0u, 0x168 }, { 0x409950u, 0x4079f0u, 0x168 }, { 0x4099b8u, 0x4079f0u, 0x178 }, { 0x409a2eu, 0x4079f0u, 0x168 },
    { 0x409a8du, 0x4079f0u, 0x168 }, { 0x409aefu, 0x4079f0u, 0x168 }, { 0x409b4au, 0x4079f0u, 0x178 }, { 0x409be5u, 0x4079f0u, 0x168 },
    { 0x409bfeu, 0x4079f0u, 0x168 }, { 0x409c1au, 0x4079f0u, 0x168 }, { 0x409cc4u, 0x4079f0u, 0x168 }, { 0x409d58u, 0x4079f0u, 0x168 },
    { 0x409d74u, 0x4079f0u, 0x168 }, { 0x409dd6u, 0x4079f0u, 0x168 }, { 0x409eb3u, 0x4079f0u, 0x168 }, { 0x409f1cu, 0x4079f0u, 0x168 },
    { 0x409f24u, 0x4079f0u, 0x168 }, { 0x40a003u, 0x4079f0u, 0x168 }, { 0x40a058u, 0x4079f0u, 0x178 }, { 0x40a060u, 0x4079f0u, 0x168 },
    { 0x40a11au, 0x4079f0u, 0x168 }, { 0x40a122u, 0x4079f0u, 0x168 }, { 0x40a1f6u, 0x4079f0u, 0x168 }, { 0x40a1feu, 0x4079f0u, 0x168 },
    { 0x40a36au, 0x4079f0u, 0x168 }, { 0x40a385u, 0x4079f0u, 0x168 }, { 0x40a403u, 0x4079f0u, 0x168 }, { 0x40a51cu, 0x4079f0u, 0x168 },
    { 0x40a67au, 0x4079f0u, 0x168 }, { 0x40a694u, 0x4079f0u, 0x168 }, { 0x40a737u, 0x4079f0u, 0x168 }, { 0x40a73fu, 0x4079f0u, 0x168 },
    /* batch 83 */
    { 0x43b148u, 0x43b020u, 0x334 }, { 0x43b272u, 0x43b020u, 0x334 }, { 0x43b3bcu, 0x43b020u, 0x334 }, { 0x43b3d8u, 0x43b020u, 0x334 },
    { 0x43b526u, 0x43b020u, 0x334 }, { 0x43b5dbu, 0x43b020u, 0x334 }, { 0x43b6d2u, 0x43b020u, 0x334 }, { 0x43b711u, 0x43b020u, 0x334 },
    { 0x43b79bu, 0x43b020u, 0x334 }, { 0x43b7ffu, 0x43b020u, 0x334 }, { 0x43b8dfu, 0x43b020u, 0x334 }, { 0x43b93au, 0x43b020u, 0x334 },
    { 0x43b97du, 0x43b020u, 0x334 }, { 0x43b9b9u, 0x43b020u, 0x334 }, { 0x43b9f5u, 0x43b020u, 0x334 }, { 0x43ba22u, 0x43b020u, 0x334 },
    { 0x43ba74u, 0x43b020u, 0x334 }, { 0x43ba8bu, 0x43b020u, 0x334 }, { 0x43baa4u, 0x43b020u, 0x334 }, { 0x43bacau, 0x43b020u, 0x334 },
    { 0x43bc0cu, 0x43b020u, 0x334 }, { 0x43bc31u, 0x43b020u, 0x334 }, { 0x43bc7bu, 0x43b020u, 0x334 }, { 0x43bc96u, 0x43b020u, 0x334 },
    { 0x43bcfbu, 0x43b020u, 0x334 }, { 0x43bd75u, 0x43b020u, 0x334 }, { 0x43bda2u, 0x43b020u, 0x334 }, { 0x43bdeeu, 0x43b020u, 0x334 },
    { 0x43beffu, 0x43b020u, 0x334 }, { 0x43bfb4u, 0x43b020u, 0x334 }, { 0x43c048u, 0x43b020u, 0x334 }, { 0x43c0b1u, 0x43b020u, 0x334 },
    { 0x43c148u, 0x43b020u, 0x334 }, { 0x43c1b8u, 0x43b020u, 0x334 }, { 0x43c1d4u, 0x43b020u, 0x334 }, { 0x43c251u, 0x43b020u, 0x334 },
    { 0x43c2b7u, 0x43b020u, 0x334 }, { 0x43c2d3u, 0x43b020u, 0x334 }, { 0x43c2efu, 0x43b020u, 0x334 }, { 0x43c332u, 0x43b020u, 0x334 },
    { 0x43c339u, 0x43b020u, 0x338 }, { 0x43c349u, 0x43b020u, 0x33c }, { 0x43c365u, 0x43b020u, 0x34c }, { 0x43c38eu, 0x43b020u, 0x334 },
    { 0x43c3b6u, 0x43b020u, 0x334 }, { 0x43c3deu, 0x43b020u, 0x334 }, { 0x43c3ffu, 0x43b020u, 0x350 }, { 0x43c42cu, 0x43b020u, 0x334 },
    { 0x43c459u, 0x43b020u, 0x334 }, { 0x43c476u, 0x43b020u, 0x334 }, { 0x43c504u, 0x43b020u, 0x334 }, { 0x43c520u, 0x43b020u, 0x334 },
    { 0x43c53cu, 0x43b020u, 0x334 }, { 0x43c57fu, 0x43b020u, 0x334 }, { 0x43c592u, 0x43b020u, 0x334 }, { 0x43c5abu, 0x43b020u, 0x334 },
    { 0x43c5b2u, 0x43b020u, 0x338 }, { 0x43c5c2u, 0x43b020u, 0x33c }, { 0x43c5eau, 0x43b020u, 0x334 }, { 0x43c607u, 0x43b020u, 0x350 },
    { 0x43c630u, 0x43b020u, 0x334 }, { 0x43c659u, 0x43b020u, 0x334 }, { 0x43c746u, 0x43b020u, 0x334 }, { 0x43c7b5u, 0x43b020u, 0x334 },
    { 0x43c7ecu, 0x43b020u, 0x334 }, { 0x43c863u, 0x43b020u, 0x334 }, { 0x43c9a1u, 0x43b020u, 0x334 }, { 0x43c9bcu, 0x43b020u, 0x334 },
    { 0x43ca04u, 0x43b020u, 0x334 }, { 0x43ca4au, 0x43b020u, 0x334 }, { 0x43cabcu, 0x43b020u, 0x334 }, { 0x43cad1u, 0x43b020u, 0x334 },
    { 0x43cb42u, 0x43b020u, 0x334 }, { 0x43cb5eu, 0x43b020u, 0x334 }, { 0x43cc41u, 0x43b020u, 0x334 }, { 0x43cc92u, 0x43b020u, 0x334 },
    { 0x43cde4u, 0x43b020u, 0x334 }, { 0x43ce4bu, 0x43b020u, 0x334 }, { 0x43ced8u, 0x43b020u, 0x334 }, { 0x43cf20u, 0x43b020u, 0x334 },
    { 0x43cf76u, 0x43b020u, 0x334 }, { 0x43cf8eu, 0x43b020u, 0x334 }, { 0x43cff7u, 0x43b020u, 0x334 }, { 0x43d094u, 0x43b020u, 0x334 },
    { 0x43d0ccu, 0x43b020u, 0x334 }, { 0x43d0ddu, 0x43b020u, 0x334 }, { 0x43d107u, 0x43b020u, 0x334 }, { 0x43d14cu, 0x43b020u, 0x334 },
    { 0x43d1cau, 0x43b020u, 0x334 }, { 0x43d2aau, 0x43b020u, 0x334 }, { 0x43d2e8u, 0x43b020u, 0x334 }, { 0x43d49du, 0x43b020u, 0x334 },
    { 0x43d4cbu, 0x43b020u, 0x334 }, { 0x43d509u, 0x43b020u, 0x334 }, { 0x43d556u, 0x43b020u, 0x334 }, { 0x43d59du, 0x43b020u, 0x334 },
    { 0x43d5dcu, 0x43b020u, 0x334 }, { 0x43d61bu, 0x43b020u, 0x334 }, { 0x43d645u, 0x43b020u, 0x334 }, { 0x43d661u, 0x43b020u, 0x350 },
    { 0x43d67du, 0x43b020u, 0x36c }, { 0x43d690u, 0x43b020u, 0x334 }, { 0x43d69au, 0x43b020u, 0x344 }, { 0x43d6bcu, 0x43b020u, 0x334 },
    { 0x43d759u, 0x43b020u, 0x334 }, { 0x43d7cbu, 0x43b020u, 0x334 }, { 0x43d7e6u, 0x43b020u, 0x350 }, { 0x43d80fu, 0x43b020u, 0x334 },
    { 0x43d832u, 0x43b020u, 0x334 }, { 0x43d865u, 0x43b020u, 0x334 }, { 0x43d898u, 0x43b020u, 0x334 }, { 0x43d8cbu, 0x43b020u, 0x334 },
    { 0x43d8d5u, 0x43b020u, 0x350 }, { 0x43d8e5u, 0x43b020u, 0x354 }, { 0x43d99du, 0x43b020u, 0x334 }, { 0x43d9d8u, 0x43b020u, 0x334 },
    { 0x43da0bu, 0x43b020u, 0x334 }, { 0x43da4fu, 0x43b020u, 0x334 }, { 0x43daacu, 0x43b020u, 0x334 }, { 0x43db49u, 0x43b020u, 0x334 },
    { 0x43dc08u, 0x43b020u, 0x334 }, { 0x43dc30u, 0x43b020u, 0x334 }, { 0x43dc3eu, 0x43b020u, 0x334 }, { 0x43dc52u, 0x43b020u, 0x334 },
    { 0x43dc68u, 0x43b020u, 0x334 }, { 0x43dd75u, 0x43b020u, 0x334 }, { 0x43ddebu, 0x43b020u, 0x334 }, { 0x43ddf1u, 0x43b020u, 0x350 },
    { 0x43e157u, 0x43b020u, 0x334 }, { 0x43e166u, 0x43b020u, 0x334 }, { 0x43e1a0u, 0x43b020u, 0x334 }, { 0x43e1c8u, 0x43b020u, 0x334 },
    { 0x43e23cu, 0x43b020u, 0x334 }, { 0x43e266u, 0x43b020u, 0x334 }, { 0x43e297u, 0x43b020u, 0x334 }, { 0x43e2e2u, 0x43b020u, 0x334 },
    { 0x43e2e9u, 0x43b020u, 0x338 }, { 0x43e2f9u, 0x43b020u, 0x33c }, { 0x43e317u, 0x43b020u, 0x34c }, { 0x43e341u, 0x43b020u, 0x334 },
    { 0x43e36bu, 0x43b020u, 0x334 }, { 0x43e38du, 0x43b020u, 0x350 }, { 0x43e3bbu, 0x43b020u, 0x334 }, { 0x43e3e9u, 0x43b020u, 0x334 },
    { 0x43e406u, 0x43b020u, 0x334 }, { 0x43e500u, 0x43b020u, 0x334 }, { 0x43e50bu, 0x43b020u, 0x334 }, { 0x43e5c9u, 0x43b020u, 0x334 },
    { 0x43e69du, 0x43b020u, 0x334 }, { 0x43e6edu, 0x43b020u, 0x334 }, { 0x43e73eu, 0x43b020u, 0x338 }, { 0x43e753u, 0x43b020u, 0x354 },
    { 0x43e75bu, 0x43b020u, 0x334 },
    /* batch 82 */
    { 0x40d3fau, 0x40d2e0u, 0x37c }, { 0x40d4f8u, 0x40d2e0u, 0x37c }, { 0x40d53fu, 0x40d2e0u, 0x37c }, { 0x40d6c6u, 0x40d2e0u, 0x37c },
    { 0x40d6d0u, 0x40d2e0u, 0x398 }, { 0x40d6edu, 0x40d2e0u, 0x37c }, { 0x40d802u, 0x40d2e0u, 0x37c }, { 0x40dc96u, 0x40d2e0u, 0x37c },
    { 0x40dcaau, 0x40d2e0u, 0x37c }, { 0x40dcc4u, 0x40d2e0u, 0x37c }, { 0x40dcd8u, 0x40d2e0u, 0x37c }, { 0x40dcf2u, 0x40d2e0u, 0x37c },
    { 0x40dd06u, 0x40d2e0u, 0x37c }, { 0x40dd20u, 0x40d2e0u, 0x37c }, { 0x40dd38u, 0x40d2e0u, 0x37c }, { 0x40dd52u, 0x40d2e0u, 0x37c },
    { 0x40e079u, 0x40d2e0u, 0x37c }, { 0x40e08du, 0x40d2e0u, 0x37c }, { 0x40e0aau, 0x40d2e0u, 0x37c }, { 0x40e0beu, 0x40d2e0u, 0x37c },
    { 0x40e0dbu, 0x40d2e0u, 0x37c }, { 0x40e0efu, 0x40d2e0u, 0x37c }, { 0x40e10cu, 0x40d2e0u, 0x37c }, { 0x40e167u, 0x40d2e0u, 0x37c },
    { 0x40e1b1u, 0x40d2e0u, 0x37c }, { 0x40e1c5u, 0x40d2e0u, 0x37c }, { 0x40e1dcu, 0x40d2e0u, 0x37c }, { 0x40e1f0u, 0x40d2e0u, 0x37c },
    { 0x40e207u, 0x40d2e0u, 0x37c }, { 0x40e21bu, 0x40d2e0u, 0x37c }, { 0x40e232u, 0x40d2e0u, 0x37c }, { 0x40e431u, 0x40d2e0u, 0x37c },
    { 0x40e7bfu, 0x40d2e0u, 0x37c }, { 0x40e7d7u, 0x40d2e0u, 0x37c }, { 0x40f5feu, 0x40d2e0u, 0x37c }, { 0x40f61du, 0x40d2e0u, 0x37c },
    { 0x40f820u, 0x40d2e0u, 0x37c },
    /* batch 80 (0x438480: below its aligned frame, gate_base) */
    { 0x4387ccu, 0x438480u, 0x158 }, { 0x438a8bu, 0x438480u, 0x158 }, { 0x438b33u, 0x438480u, 0x158 }, { 0x438be3u, 0x438480u, 0x158 },
    { 0x439057u, 0x438480u, 0x158 }, { 0x4390f0u, 0x438480u, 0x158 }, { 0x439148u, 0x438480u, 0x158 }, { 0x43916fu, 0x438480u, 0x158 },
    { 0x43947bu, 0x438480u, 0x158 }, { 0x4394dfu, 0x438480u, 0x158 }, { 0x43956fu, 0x438480u, 0x158 }, { 0x439574u, 0x438480u, 0x15c },
    { 0x439593u, 0x438480u, 0x15c }, { 0x4395e3u, 0x438480u, 0x158 }, { 0x439606u, 0x438480u, 0x158 }, { 0x439633u, 0x438480u, 0x158 },
    { 0x43967cu, 0x438480u, 0x158 }, { 0x4396a5u, 0x438480u, 0x158 }, { 0x4396d5u, 0x438480u, 0x158 }, { 0x4396ecu, 0x438480u, 0x174 },
    { 0x43970eu, 0x438480u, 0x158 }, { 0x439728u, 0x438480u, 0x158 }, { 0x439738u, 0x438480u, 0x158 }, { 0x43974au, 0x438480u, 0x158 },
    { 0x43975cu, 0x438480u, 0x158 }, { 0x43977au, 0x438480u, 0x158 }, { 0x439794u, 0x438480u, 0x158 }, { 0x439832u, 0x438480u, 0x158 },
    { 0x43984cu, 0x438480u, 0x158 }, { 0x439854u, 0x438480u, 0x158 }, { 0x43986bu, 0x438480u, 0x158 }, { 0x43987fu, 0x438480u, 0x158 },
    { 0x439894u, 0x438480u, 0x158 }, { 0x4398b0u, 0x438480u, 0x158 }, { 0x4398c9u, 0x438480u, 0x158 }, { 0x4398d8u, 0x438480u, 0x158 },
    { 0x4398e7u, 0x438480u, 0x158 }, { 0x4399deu, 0x438480u, 0x158 }, { 0x439b82u, 0x438480u, 0x158 }, { 0x439ba4u, 0x438480u, 0x158 },
    { 0x439bdbu, 0x438480u, 0x158 }, { 0x439c45u, 0x438480u, 0x158 }, { 0x439e64u, 0x438480u, 0x158 }, { 0x439ee4u, 0x438480u, 0x158 },
    { 0x43a147u, 0x438480u, 0x158 }, { 0x43a1c2u, 0x438480u, 0x158 }, { 0x43a212u, 0x438480u, 0x158 }, { 0x43a259u, 0x438480u, 0x158 },
    { 0x43a27bu, 0x438480u, 0x158 }, { 0x43a28eu, 0x438480u, 0x174 }, { 0x43a4c9u, 0x438480u, 0x158 }, { 0x43a506u, 0x438480u, 0x158 },
    { 0x43a525u, 0x438480u, 0x158 }, { 0x43a53cu, 0x438480u, 0x158 }, { 0x43a568u, 0x438480u, 0x158 }, { 0x43a5c4u, 0x438480u, 0x158 },
    { 0x43a5ceu, 0x438480u, 0x174 }, { 0x43a5e9u, 0x438480u, 0x158 }, { 0x43a639u, 0x438480u, 0x158 }, { 0x43a672u, 0x438480u, 0x158 },
    { 0x43a73du, 0x438480u, 0x158 }, { 0x43a767u, 0x438480u, 0x158 }, { 0x43a797u, 0x438480u, 0x158 }, { 0x43a7acu, 0x438480u, 0x158 },
    { 0x43a7c2u, 0x438480u, 0x158 }, { 0x43a7deu, 0x438480u, 0x158 }, { 0x43a80au, 0x438480u, 0x158 }, { 0x43a821u, 0x438480u, 0x158 },
    { 0x43a835u, 0x438480u, 0x158 }, { 0x43a84fu, 0x438480u, 0x160 }, { 0x43a872u, 0x438480u, 0x158 }, { 0x43a89cu, 0x438480u, 0x158 },
    { 0x43a8c5u, 0x438480u, 0x158 },
    /* batch 79 */
    { 0x447f1bu, 0x447eb0u, 0x138 }, { 0x447f35u, 0x447eb0u, 0x138 }, { 0x447f53u, 0x447eb0u, 0x138 }, { 0x447f84u, 0x447eb0u, 0x144 },
    { 0x447f9eu, 0x447eb0u, 0x138 }, { 0x447fc0u, 0x447eb0u, 0x144 }, { 0x447fdbu, 0x447eb0u, 0x138 }, { 0x448012u, 0x447eb0u, 0x138 },
    { 0x448026u, 0x447eb0u, 0x144 }, { 0x448071u, 0x447eb0u, 0x138 }, { 0x44807bu, 0x447eb0u, 0x154 }, { 0x448085u, 0x447eb0u, 0x158 },
    { 0x44808bu, 0x447eb0u, 0x15c }, { 0x4480a1u, 0x447eb0u, 0x138 }, { 0x4480d0u, 0x447eb0u, 0x138 }, { 0x4481a3u, 0x447eb0u, 0x138 },
    { 0x4481e6u, 0x447eb0u, 0x138 }, { 0x4481ffu, 0x447eb0u, 0x138 }, { 0x448214u, 0x447eb0u, 0x13c }, { 0x44821bu, 0x447eb0u, 0x14c },
    { 0x448253u, 0x447eb0u, 0x138 }, { 0x448287u, 0x447eb0u, 0x138 }, { 0x44832bu, 0x447eb0u, 0x138 }, { 0x448340u, 0x447eb0u, 0x138 },
    { 0x44834bu, 0x447eb0u, 0x13c }, { 0x4483a1u, 0x447eb0u, 0x138 }, { 0x4483bau, 0x447eb0u, 0x144 }, { 0x4483ceu, 0x447eb0u, 0x15c },
    { 0x448443u, 0x447eb0u, 0x138 }, { 0x448484u, 0x447eb0u, 0x138 }, { 0x44849bu, 0x447eb0u, 0x138 }, { 0x4484afu, 0x447eb0u, 0x138 },
    { 0x448625u, 0x447eb0u, 0x138 }, { 0x44866du, 0x447eb0u, 0x138 }, { 0x448686u, 0x447eb0u, 0x138 }, { 0x44869bu, 0x447eb0u, 0x13c },
    { 0x4486a2u, 0x447eb0u, 0x14c }, { 0x4486b7u, 0x447eb0u, 0x138 }, { 0x4487a6u, 0x447eb0u, 0x138 }, { 0x4487bdu, 0x447eb0u, 0x138 },
    { 0x448829u, 0x447eb0u, 0x138 }, { 0x448866u, 0x447eb0u, 0x138 }, { 0x448896u, 0x447eb0u, 0x138 }, { 0x4488c6u, 0x447eb0u, 0x138 },
    { 0x4488d8u, 0x447eb0u, 0x138 }, { 0x4488ddu, 0x447eb0u, 0x13c }, { 0x4488e5u, 0x447eb0u, 0x13c }, { 0x4488fcu, 0x447eb0u, 0x138 },
    { 0x4489aau, 0x447eb0u, 0x138 }, { 0x4489c4u, 0x447eb0u, 0x138 }, { 0x448a08u, 0x447eb0u, 0x138 }, { 0x448a4au, 0x447eb0u, 0x138 },
    { 0x448a6bu, 0x447eb0u, 0x138 }, { 0x448a70u, 0x447eb0u, 0x138 }, { 0x448a78u, 0x447eb0u, 0x138 }, { 0x448a89u, 0x447eb0u, 0x138 },
    { 0x448afcu, 0x447eb0u, 0x138 }, { 0x448b7eu, 0x447eb0u, 0x138 }, { 0x448b87u, 0x447eb0u, 0x144 }, { 0x448ba0u, 0x447eb0u, 0x150 },
    { 0x448beau, 0x447eb0u, 0x138 }, { 0x448c0au, 0x447eb0u, 0x138 }, { 0x448cddu, 0x447eb0u, 0x138 }, { 0x448cf6u, 0x447eb0u, 0x138 },
    { 0x448d0fu, 0x447eb0u, 0x144 }, { 0x448d23u, 0x447eb0u, 0x138 }, { 0x448d4cu, 0x447eb0u, 0x138 }, { 0x448db2u, 0x447eb0u, 0x138 },
    { 0x448dbbu, 0x447eb0u, 0x138 }, { 0x448dcau, 0x447eb0u, 0x138 }, { 0x448dd2u, 0x447eb0u, 0x138 }, { 0x448df5u, 0x447eb0u, 0x138 },
    { 0x448fbau, 0x447eb0u, 0x138 }, { 0x4490a2u, 0x447eb0u, 0x138 }, { 0x4490f4u, 0x447eb0u, 0x138 }, { 0x44912cu, 0x447eb0u, 0x138 },
    { 0x449158u, 0x447eb0u, 0x138 }, { 0x44917bu, 0x447eb0u, 0x138 }, { 0x449185u, 0x447eb0u, 0x140 }, { 0x449237u, 0x447eb0u, 0x138 },
    { 0x4492efu, 0x447eb0u, 0x138 }, { 0x4492f4u, 0x447eb0u, 0x13c }, { 0x4492fau, 0x447eb0u, 0x13c }, { 0x449318u, 0x447eb0u, 0x138 },
    /* batch 78 */
    { 0x44b546u, 0x44b520u, 0x0 }, { 0x44b57eu, 0x44b550u, 0x0 }, { 0x44b5a0u, 0x44b550u, 0x0 }, { 0x44b5f3u, 0x44b5b0u, 0x0 },
    { 0x44b628u, 0x44b610u, 0x0 }, { 0x44b658u, 0x44b640u, 0x0 }, { 0x44b688u, 0x44b670u, 0x0 }, { 0x44b6c8u, 0x44b6a0u, 0x0 },
    { 0x44b6f8u, 0x44b6e0u, 0x0 }, { 0x44b728u, 0x44b710u, 0x0 }, { 0x44b758u, 0x44b740u, 0x0 }, { 0x46e9f7u, 0x46e9d0u, 0x4 },
    { 0x46ea06u, 0x46e9d0u, 0x4 }, { 0x46ea2fu, 0x46e9d0u, 0x4 }, { 0x46ea3eu, 0x46e9d0u, 0x4 }, { 0x4710ebu, 0x471060u, 0x0 },
    { 0x471101u, 0x471060u, 0x1c }, { 0x47111au, 0x471060u, 0x38 }, { 0x471136u, 0x471060u, 0x0 }, { 0x47114fu, 0x471060u, 0x1c },
    { 0x471159u, 0x471060u, 0x38 }, { 0x471163u, 0x471060u, 0x3c }, { 0x471189u, 0x471170u, 0x4 }, { 0x4711d0u, 0x471170u, 0x4 },
    { 0x401232u, 0x4011f0u, 0x0 }, { 0x401282u, 0x401240u, 0x0 }, { 0x401323u, 0x4012e0u, 0x0 }, { 0x40136cu, 0x4012e0u, 0x0 },
    { 0x4013c2u, 0x401380u, 0x0 }, { 0x4015d8u, 0x4015a0u, 0x0 }, { 0x420f64u, 0x420f00u, 0x0 }, { 0x421028u, 0x420f70u, 0x4 },
    { 0x421795u, 0x421740u, 0x8 }, { 0x424b8au, 0x424b70u, 0x4 }, { 0x424bc1u, 0x424b70u, 0x4 }, { 0x479511u, 0x479510u, 0x4 },
    { 0x479528u, 0x479510u, 0x4 }, { 0x479530u, 0x479510u, 0x4 }, { 0x438010u, 0x437ef0u, 0x8 }, { 0x438097u, 0x437ef0u, 0x8 },
    { 0x43809fu, 0x437ef0u, 0x8 }, { 0x438219u, 0x437ef0u, 0xc }, { 0x438244u, 0x437ef0u, 0xc },
    { 0x446b40u, 0x446ad0u, -4 },                                  /* the tail jmp: at entry + 4 */
    /* batch 77 */
    { 0x45688fu, 0x4567e0u, 0x120 }, { 0x4568c3u, 0x4567e0u, 0x120 }, { 0x4568e1u, 0x4567e0u, 0x120 }, { 0x456936u, 0x4567e0u, 0x120 },
    { 0x456a2cu, 0x4567e0u, 0x120 }, { 0x456b29u, 0x4567e0u, 0x128 }, { 0x456b2fu, 0x4567e0u, 0x120 }, { 0x456b37u, 0x4567e0u, 0x120 },
    { 0x456c6au, 0x4567e0u, 0x120 }, { 0x456cc1u, 0x4567e0u, 0x124 }, { 0x456cd3u, 0x4567e0u, 0x140 }, { 0x456d7bu, 0x4567e0u, 0x120 },
    { 0x456e37u, 0x4567e0u, 0x120 }, { 0x456e4du, 0x4567e0u, 0x13c }, { 0x456e57u, 0x4567e0u, 0x158 }, { 0x456ea7u, 0x4567e0u, 0x120 },
    { 0x456ebcu, 0x4567e0u, 0x124 }, { 0x456ed4u, 0x4567e0u, 0x120 }, { 0x456f6cu, 0x4567e0u, 0x120 }, { 0x456fc1u, 0x4567e0u, 0x120 },
    { 0x45703eu, 0x4567e0u, 0x120 }, { 0x457183u, 0x4567e0u, 0x120 }, { 0x4571b8u, 0x4567e0u, 0x120 }, { 0x457364u, 0x4567e0u, 0x120 },
    { 0x457382u, 0x4567e0u, 0x120 }, { 0x4573aau, 0x4567e0u, 0x120 }, { 0x4573d3u, 0x4567e0u, 0x120 }, { 0x457434u, 0x4567e0u, 0x120 },
    { 0x457465u, 0x4567e0u, 0x120 }, { 0x457483u, 0x4567e0u, 0x13c }, { 0x4574a1u, 0x4567e0u, 0x158 }, { 0x4574c2u, 0x4567e0u, 0x120 },
    { 0x4574e0u, 0x4567e0u, 0x13c }, { 0x4574feu, 0x4567e0u, 0x158 }, { 0x45750bu, 0x4567e0u, 0x120 }, { 0x457515u, 0x4567e0u, 0x124 },
    { 0x4575e8u, 0x4567e0u, 0x120 }, { 0x45763fu, 0x4567e0u, 0x120 }, { 0x45768eu, 0x4567e0u, 0x130 }, { 0x4576ebu, 0x4567e0u, 0x120 },
    { 0x45775du, 0x4567e0u, 0x120 }, { 0x4577d2u, 0x4567e0u, 0x120 }, { 0x4577ebu, 0x4567e0u, 0x120 }, { 0x457806u, 0x4567e0u, 0x120 },
    { 0x45781cu, 0x4567e0u, 0x120 }, { 0x457831u, 0x4567e0u, 0x120 }, { 0x457839u, 0x4567e0u, 0x120 }, { 0x4578a1u, 0x4567e0u, 0x128 },
    { 0x4578a7u, 0x4567e0u, 0x120 }, { 0x4578afu, 0x4567e0u, 0x120 }, { 0x4578ceu, 0x4567e0u, 0x120 }, { 0x4578d6u, 0x4567e0u, 0x120 },
    /* batch 76 */
    { 0x454e0au, 0x454db0u, 0x18 }, { 0x454f8eu, 0x454db0u, 0x18 }, { 0x454fa7u, 0x454db0u, 0x18 }, { 0x454fccu, 0x454db0u, 0x18 },
    { 0x455020u, 0x454db0u, 0x24 }, { 0x455089u, 0x454db0u, 0x18 }, { 0x45509eu, 0x454db0u, 0x18 }, { 0x455169u, 0x454db0u, 0x18 },
    { 0x455182u, 0x454db0u, 0x1c }, { 0x45519du, 0x454db0u, 0x18 }, { 0x4551aeu, 0x454db0u, 0x1c }, { 0x4551ddu, 0x454db0u, 0x18 },
    { 0x4551e7u, 0x454db0u, 0x28 }, { 0x4552beu, 0x454db0u, 0x20 }, { 0x4552c4u, 0x454db0u, 0x18 }, { 0x4552ccu, 0x454db0u, 0x18 },
    { 0x45530du, 0x454db0u, 0x18 }, { 0x455315u, 0x454db0u, 0x18 }, { 0x4553bdu, 0x454db0u, 0x18 }, { 0x4553d5u, 0x454db0u, 0x24 },
    { 0x455473u, 0x454db0u, 0x18 }, { 0x45547du, 0x454db0u, 0x28 }, { 0x4554cau, 0x454db0u, 0x18 }, { 0x4554d2u, 0x454db0u, 0x18 },
    { 0x455944u, 0x4558b0u, 0x14 }, { 0x45596bu, 0x4558b0u, 0x14 }, { 0x455996u, 0x4558b0u, 0x14 }, { 0x455a5bu, 0x4558b0u, 0x14 },
    { 0x455a62u, 0x4558b0u, 0x1c }, { 0x455bc4u, 0x4558b0u, 0x14 }, { 0x455bf3u, 0x4558b0u, 0x14 }, { 0x455c58u, 0x4558b0u, 0x14 },
    { 0x455c7cu, 0x4558b0u, 0x14 }, { 0x455cb2u, 0x4558b0u, 0x1c }, { 0x455cb8u, 0x4558b0u, 0x14 }, { 0x455cc0u, 0x4558b0u, 0x14 },
    { 0x455ce6u, 0x4558b0u, 0x14 }, { 0x455ceeu, 0x4558b0u, 0x14 }, { 0x455d34u, 0x4558b0u, 0x14 }, { 0x455fd0u, 0x455f70u, 0x14 },
    { 0x456056u, 0x455f70u, 0x14 }, { 0x456086u, 0x455f70u, 0x14 }, { 0x4560bdu, 0x455f70u, 0x14 }, { 0x45612cu, 0x455f70u, 0x14 },
    { 0x456144u, 0x455f70u, 0x14 }, { 0x45616cu, 0x455f70u, 0x18 }, { 0x456187u, 0x455f70u, 0x14 }, { 0x45619cu, 0x455f70u, 0x18 },
    { 0x4561a3u, 0x455f70u, 0x28 }, { 0x4561adu, 0x455f70u, 0x30 }, { 0x4561c8u, 0x455f70u, 0x14 }, { 0x456296u, 0x455f70u, 0x14 },
    { 0x456338u, 0x455f70u, 0x14 }, { 0x456348u, 0x455f70u, 0x14 }, { 0x456381u, 0x455f70u, 0x14 }, { 0x456592u, 0x455f70u, 0x14 },
    { 0x456599u, 0x455f70u, 0x1c }, { 0x45661fu, 0x455f70u, 0x14 }, { 0x456656u, 0x455f70u, 0x14 },
    /* batch 75 */
    { 0x44e0a9u, 0x44e070u, 0x18 }, { 0x44e0f3u, 0x44e070u, 0x20 }, { 0x44e0f9u, 0x44e070u, 0x18 }, { 0x44e101u, 0x44e070u, 0x18 },
    { 0x44e19eu, 0x44e070u, 0x18 }, { 0x44e1bau, 0x44e070u, 0x18 }, { 0x44e230u, 0x44e070u, 0x18 }, { 0x44e3a8u, 0x44e070u, 0x18 },
    { 0x44e3c3u, 0x44e070u, 0x18 }, { 0x44e41du, 0x44e070u, 0x18 }, { 0x44e45au, 0x44e070u, 0x18 }, { 0x44e464u, 0x44e070u, 0x28 },
    { 0x44e47fu, 0x44e070u, 0x18 }, { 0x44e4ccu, 0x44e070u, 0x1c }, { 0x44e571u, 0x44e070u, 0x1c }, { 0x44e5c9u, 0x44e070u, 0x20 },
    { 0x44e5dcu, 0x44e070u, 0x3c }, { 0x44e600u, 0x44e070u, 0x1c }, { 0x44e617u, 0x44e070u, 0x1c }, { 0x44e642u, 0x44e070u, 0x1c },
    { 0x44e685u, 0x44e070u, 0x18 }, { 0x44e6e7u, 0x44e070u, 0x18 }, { 0x453eceu, 0x453e30u, 0xc }, { 0x453efdu, 0x453e30u, 0xc },
    { 0x4538beu, 0x453840u, 0x24 }, { 0x4538c4u, 0x453840u, 0x1c }, { 0x4538ccu, 0x453840u, 0x1c }, { 0x453911u, 0x453840u, 0x1c },
    { 0x45392fu, 0x453840u, 0x2c }, { 0x453a03u, 0x453840u, 0x1c }, { 0x453a6du, 0x453840u, 0x1c }, { 0x453aacu, 0x453840u, 0x1c },
    { 0x453b48u, 0x453840u, 0x1c }, { 0x453b80u, 0x453840u, 0x1c }, { 0x453c12u, 0x453840u, 0x1c }, { 0x453c6au, 0x453840u, 0x20 },
    { 0x453c7du, 0x453840u, 0x3c }, { 0x453ca0u, 0x453840u, 0x1c }, { 0x453cbbu, 0x453840u, 0x1c }, { 0x453ce6u, 0x453840u, 0x1c },
    { 0x453d53u, 0x453840u, 0x1c }, { 0x453d8au, 0x453840u, 0x1c }, { 0x453e1du, 0x453840u, 0x1c }, { 0x453f9au, 0x453f50u, 0xc },
    { 0x453fd2u, 0x453f50u, 0xc }, { 0x45401au, 0x453f50u, 0xc }, { 0x4540d8u, 0x453f50u, 0xc }, { 0x45414cu, 0x453f50u, 0xc },
    { 0x454164u, 0x453f50u, 0xc }, { 0x4541bdu, 0x453f50u, 0xc }, { 0x45421du, 0x453f50u, 0xc }, { 0x45425cu, 0x453f50u, 0xc },
    { 0x454274u, 0x453f50u, 0xc }, { 0x454279u, 0x453f50u, 0xc }, { 0x454294u, 0x453f50u, 0xc }, { 0x4542a4u, 0x453f50u, 0xc },
    { 0x4542b3u, 0x453f50u, 0xc },
    /* batch 74 */
    { 0x44766fu, 0x447600u, 0x124 }, { 0x447675u, 0x447600u, 0x11c }, { 0x44767du, 0x447600u, 0x11c }, { 0x4476b2u, 0x447600u, 0x11c },
    { 0x4476cbu, 0x447600u, 0x11c }, { 0x4476e4u, 0x447600u, 0x11c }, { 0x4476fdu, 0x447600u, 0x11c }, { 0x447716u, 0x447600u, 0x11c },
    { 0x44772fu, 0x447600u, 0x11c }, { 0x447744u, 0x447600u, 0x120 }, { 0x44774eu, 0x447600u, 0x130 }, { 0x447763u, 0x447600u, 0x11c },
    { 0x4477dau, 0x447600u, 0x11c }, { 0x4477e5u, 0x447600u, 0x120 }, { 0x4477feu, 0x447600u, 0x11c }, { 0x44780eu, 0x447600u, 0x120 },
    { 0x447861u, 0x447600u, 0x11c }, { 0x4478b7u, 0x447600u, 0x11c }, { 0x4478ebu, 0x447600u, 0x11c }, { 0x44794au, 0x447600u, 0x11c },
    { 0x44796bu, 0x447600u, 0x11c }, { 0x447975u, 0x447600u, 0x120 }, { 0x4479cau, 0x447600u, 0x11c }, { 0x4479f5u, 0x447600u, 0x11c },
    { 0x447a4du, 0x447600u, 0x120 }, { 0x447a60u, 0x447600u, 0x13c }, { 0x447a85u, 0x447600u, 0x11c }, { 0x447a96u, 0x447600u, 0x11c },
    { 0x447b33u, 0x447600u, 0x11c }, { 0x447bb8u, 0x447600u, 0x11c }, { 0x44def8u, 0x44de20u, 0x14 },
    /* batch 73 */
    { 0x4513e9u, 0x4512f0u, 0x10 }, { 0x451471u, 0x4512f0u, 0xc }, { 0x4516a2u, 0x4512f0u, 0x14 }, { 0x4516a8u, 0x4512f0u, 0xc },
    { 0x4516b0u, 0x4512f0u, 0xc }, { 0x4516e6u, 0x4512f0u, 0xc }, { 0x4516eeu, 0x4512f0u, 0xc }, { 0x451759u, 0x4512f0u, 0xc },
    { 0x451761u, 0x4512f0u, 0xc }, { 0x44e835u, 0x44e7c0u, 0x11c }, { 0x44e83bu, 0x44e7c0u, 0x114 }, { 0x44e843u, 0x44e7c0u, 0x114 },
    { 0x44e85bu, 0x44e7c0u, 0x114 }, { 0x44e889u, 0x44e7c0u, 0x114 }, { 0x44e8a4u, 0x44e7c0u, 0x114 }, { 0x44e8edu, 0x44e7c0u, 0x114 },
    { 0x44e8f4u, 0x44e7c0u, 0x11c }, { 0x44e9a5u, 0x44e7c0u, 0x114 }, { 0x44e9f1u, 0x44e7c0u, 0x114 }, { 0x44ea08u, 0x44e7c0u, 0x114 },
    { 0x44ea3bu, 0x44e7c0u, 0x114 }, { 0x44ea84u, 0x44e7c0u, 0x114 }, { 0x44eb09u, 0x44e7c0u, 0x114 }, { 0x44eb22u, 0x44e7c0u, 0x114 },
    /* batch 72 */
    { 0x451a65u, 0x451970u, 0xc }, { 0x451a6fu, 0x451970u, 0x1c }, { 0x451ac2u, 0x451970u, 0xc }, { 0x451ad0u, 0x451970u, 0xc },
    { 0x451b67u, 0x451970u, 0x14 }, { 0x451b6du, 0x451970u, 0xc }, { 0x451b75u, 0x451970u, 0xc }, { 0x451bc1u, 0x451970u, 0xc },
    { 0x451bc9u, 0x451970u, 0xc }, { 0x451c3bu, 0x451970u, 0xc }, { 0x451c43u, 0x451970u, 0xc }, { 0x452cb4u, 0x452bb0u, 0xc },
    { 0x452cbeu, 0x452bb0u, 0x1c }, { 0x452d33u, 0x452bb0u, 0xc }, { 0x452d9bu, 0x452bb0u, 0x14 }, { 0x452da1u, 0x452bb0u, 0xc },
    { 0x452da9u, 0x452bb0u, 0xc }, { 0x452dd7u, 0x452bb0u, 0xc }, { 0x452ddfu, 0x452bb0u, 0xc }, { 0x452e43u, 0x452bb0u, 0xc },
    { 0x452e4bu, 0x452bb0u, 0xc }, { 0x457af1u, 0x457990u, 0xc }, { 0x457b0du, 0x457990u, 0xc }, { 0x457b29u, 0x457990u, 0xc },
    { 0x457b4fu, 0x457990u, 0x14 }, { 0x457b58u, 0x457990u, 0xc }, { 0x457b60u, 0x457990u, 0xc }, { 0x457b7eu, 0x457990u, 0xc },
    { 0x457b99u, 0x457990u, 0xc }, { 0x457bafu, 0x457990u, 0xc }, { 0x457bbcu, 0x457990u, 0xc },
    /* batch 71 */
    { 0x44f6f1u, 0x44f600u, 0x14 }, { 0x44f818u, 0x44f600u, 0x14 }, { 0x44f822u, 0x44f600u, 0x30 }, { 0x44f832u, 0x44f600u, 0x34 },
    { 0x44f84eu, 0x44f600u, 0x44 }, { 0x44f8e4u, 0x44f600u, 0x1c }, { 0x44f8eau, 0x44f600u, 0x14 }, { 0x44f8f2u, 0x44f600u, 0x14 },
    { 0x44f925u, 0x44f600u, 0x14 }, { 0x44f92du, 0x44f600u, 0x14 }, { 0x44f9a5u, 0x44f600u, 0x14 }, { 0x44f9adu, 0x44f600u, 0x14 },
    { 0x44fd01u, 0x44fbe0u, 0x1c }, { 0x44fd07u, 0x44fbe0u, 0x14 }, { 0x44fd0fu, 0x44fbe0u, 0x14 }, { 0x44fd36u, 0x44fbe0u, 0x14 },
    { 0x44fd3eu, 0x44fbe0u, 0x14 }, { 0x44fdadu, 0x44fbe0u, 0x14 }, { 0x44fe37u, 0x44fbe0u, 0x14 }, { 0x44fe41u, 0x44fbe0u, 0x24 },
    { 0x44fed9u, 0x44fbe0u, 0x10 }, { 0x44fee1u, 0x44fbe0u, 0x10 }, { 0x44ff12u, 0x44fbe0u, 0x10 }, { 0x44ff92u, 0x44fbe0u, 0x10 },
    { 0x45457eu, 0x454480u, 0x11c }, { 0x4545b9u, 0x454480u, 0x114 }, { 0x4545e9u, 0x454480u, 0x114 }, { 0x4546d9u, 0x454480u, 0x11c },
    { 0x4546dfu, 0x454480u, 0x114 }, { 0x4546e7u, 0x454480u, 0x114 }, { 0x45471eu, 0x454480u, 0x114 }, { 0x454726u, 0x454480u, 0x114 },
    { 0x454782u, 0x454480u, 0x114 }, { 0x45478bu, 0x454480u, 0x114 }, { 0x45479au, 0x454480u, 0x114 }, { 0x4547a2u, 0x454480u, 0x114 },
    { 0x4547dbu, 0x454480u, 0x114 },
    /* batch 70 */
    { 0x45063eu, 0x4505f0u, 0xc }, { 0x450702u, 0x4505f0u, 0xc }, { 0x450753u, 0x4505f0u, 0x14 }, { 0x450759u, 0x4505f0u, 0xc },
    { 0x450761u, 0x4505f0u, 0xc }, { 0x450790u, 0x4505f0u, 0xc }, { 0x450798u, 0x4505f0u, 0xc }, { 0x450814u, 0x4505f0u, 0xc },
    { 0x45081du, 0x4505f0u, 0xc }, { 0x45082cu, 0x4505f0u, 0xc }, { 0x450834u, 0x4505f0u, 0xc }, { 0x45085fu, 0x4505f0u, 0xc },
    { 0x4531dfu, 0x453180u, 0xc }, { 0x453282u, 0x453180u, 0x14 }, { 0x453288u, 0x453180u, 0xc }, { 0x453290u, 0x453180u, 0xc },
    { 0x4532c6u, 0x453180u, 0xc }, { 0x4532ceu, 0x453180u, 0xc }, { 0x453338u, 0x453180u, 0xc }, { 0x453340u, 0x453180u, 0xc },
    { 0x454a6fu, 0x454980u, 0xc }, { 0x454ac4u, 0x454980u, 0x14 }, { 0x454acau, 0x454980u, 0xc }, { 0x454ad2u, 0x454980u, 0xc },
    { 0x454b08u, 0x454980u, 0xc }, { 0x454b10u, 0x454980u, 0xc }, { 0x454b7au, 0x454980u, 0xc }, { 0x454b82u, 0x454980u, 0xc },
    /* batch 69 */
    { 0x44ed7eu, 0x44ed30u, 0xc }, { 0x44edf6u, 0x44ed30u, 0x10 }, { 0x44eeb0u, 0x44ed30u, 0xc }, { 0x44ef2au, 0x44ed30u, 0x14 },
    { 0x44ef30u, 0x44ed30u, 0xc }, { 0x44ef38u, 0x44ed30u, 0xc }, { 0x44ef67u, 0x44ed30u, 0xc }, { 0x44ef6fu, 0x44ed30u, 0xc },
    { 0x44efc3u, 0x44ed30u, 0xc }, { 0x44efccu, 0x44ed30u, 0xc }, { 0x44efdbu, 0x44ed30u, 0xc }, { 0x44efe3u, 0x44ed30u, 0xc },
    { 0x44f00eu, 0x44ed30u, 0xc }, { 0x4502b4u, 0x4501a0u, 0x10 }, { 0x45037bu, 0x4501a0u, 0x18 }, { 0x450381u, 0x4501a0u, 0x10 },
    { 0x450389u, 0x4501a0u, 0x10 }, { 0x4503c3u, 0x4501a0u, 0x10 }, { 0x4503cbu, 0x4501a0u, 0x10 }, { 0x45043fu, 0x4501a0u, 0x10 },
    { 0x450447u, 0x4501a0u, 0x10 }, { 0x45231fu, 0x4522d0u, 0x10 }, { 0x4523b4u, 0x4522d0u, 0x10 }, { 0x452421u, 0x4522d0u, 0x10 },
    { 0x4524b1u, 0x4522d0u, 0x18 }, { 0x4524b7u, 0x4522d0u, 0x10 }, { 0x4524bfu, 0x4522d0u, 0x10 }, { 0x4524f0u, 0x4522d0u, 0x10 },
    { 0x4524f8u, 0x4522d0u, 0x10 }, { 0x45254bu, 0x4522d0u, 0x10 }, { 0x452554u, 0x4522d0u, 0x10 }, { 0x452563u, 0x4522d0u, 0x10 },
    { 0x45256bu, 0x4522d0u, 0x10 }, { 0x452598u, 0x4522d0u, 0x10 },
    /* batch 68 */
    { 0x449befu, 0x449b80u, 0x10 }, { 0x449c8au, 0x449b80u, 0xc }, { 0x449d05u, 0x449b80u, 0x14 }, { 0x449d0bu, 0x449b80u, 0xc },
    { 0x449d13u, 0x449b80u, 0xc }, { 0x449d42u, 0x449b80u, 0xc }, { 0x449d4au, 0x449b80u, 0xc }, { 0x449d89u, 0x449b80u, 0xc },
    { 0x449d92u, 0x449b80u, 0xc }, { 0x449da1u, 0x449b80u, 0xc }, { 0x449da9u, 0x449b80u, 0xc }, { 0x449df5u, 0x449b80u, 0xc },
    { 0x44a130u, 0x44a010u, 0x18 }, { 0x44a136u, 0x44a010u, 0x10 }, { 0x44a13eu, 0x44a010u, 0x10 }, { 0x44a16cu, 0x44a010u, 0x10 },
    { 0x44a174u, 0x44a010u, 0x10 }, { 0x44a241u, 0x44a010u, 0x10 }, { 0x44a24bu, 0x44a010u, 0x20 }, { 0x44a29eu, 0x44a010u, 0xc },
    { 0x44a2a6u, 0x44a010u, 0xc },
    /* batch 67 */
    { 0x449529u, 0x4494b0u, 0x114 }, { 0x449542u, 0x4494b0u, 0x114 }, { 0x449549u, 0x4494b0u, 0x118 }, { 0x4495fbu, 0x4494b0u, 0x114 },
    { 0x44962au, 0x4494b0u, 0x114 }, { 0x449657u, 0x4494b0u, 0x114 }, { 0x44965du, 0x4494b0u, 0x114 }, { 0x4496b3u, 0x4494b0u, 0x114 },
    { 0x4496b8u, 0x4494b0u, 0x114 }, { 0x4496c0u, 0x4494b0u, 0x114 }, { 0x44975du, 0x4494b0u, 0x114 }, { 0x449774u, 0x4494b0u, 0x114 },
    { 0x44978fu, 0x4494b0u, 0x114 }, { 0x4497a2u, 0x4494b0u, 0x114 }, { 0x4497beu, 0x4494b0u, 0x114 }, { 0x4497e2u, 0x4494b0u, 0x12c },
    { 0x44986du, 0x4494b0u, 0x114 }, { 0x449880u, 0x4494b0u, 0x114 }, { 0x44988du, 0x4494b0u, 0x114 }, { 0x44989cu, 0x4494b0u, 0x114 },
    { 0x4498a4u, 0x4494b0u, 0x114 }, { 0x44995du, 0x4494b0u, 0x114 }, { 0x449965u, 0x4494b0u, 0x114 }, { 0x449975u, 0x4494b0u, 0x114 },
    { 0x4499cfu, 0x4494b0u, 0x114 },
    /* batch 66 */
    { 0x44b7dau, 0x44b7c0u, 0x134 }, { 0x44b7fdu, 0x44b7c0u, 0x14c }, { 0x44b827u, 0x44b7c0u, 0x164 }, { 0x44b857u, 0x44b7c0u, 0x134 },
    { 0x44b87bu, 0x44b7c0u, 0x14c }, { 0x44b93eu, 0x44b7c0u, 0x134 }, { 0x44b9b5u, 0x44b7c0u, 0x134 }, { 0x44b9dau, 0x44b7c0u, 0x134 },
    { 0x44ba12u, 0x44b7c0u, 0x134 }, { 0x44ba28u, 0x44b7c0u, 0x134 }, { 0x44ba58u, 0x44b7c0u, 0x134 }, { 0x44ba67u, 0x44b7c0u, 0x134 },
    { 0x44ba6fu, 0x44b7c0u, 0x134 }, { 0x44baaeu, 0x44b7c0u, 0x134 }, { 0x44baccu, 0x44b7c0u, 0x134 }, { 0x44bbbfu, 0x44b7c0u, 0x134 },
    { 0x44bbdcu, 0x44b7c0u, 0x134 }, { 0x44bc80u, 0x44b7c0u, 0x134 }, { 0x44bc96u, 0x44b7c0u, 0x134 }, { 0x44bca4u, 0x44b7c0u, 0x134 },
    { 0x44bccbu, 0x44b7c0u, 0x134 }, { 0x44bceeu, 0x44b7c0u, 0x134 }, { 0x44bcf8u, 0x44b7c0u, 0x13c }, { 0x44be12u, 0x44bd90u, 0x1c },
    { 0x44bf51u, 0x44bd90u, 0x14 },
    /* batch 65 */
    { 0x441579u, 0x441450u, 0xb4 }, { 0x4417c9u, 0x441450u, 0xb4 }, { 0x4418a3u, 0x441450u, 0xb4 }, { 0x441a19u, 0x441450u, 0xb4 },
    /* batch 64 */
    { 0x46fbc5u, 0x46fbb0u, 0x10 }, { 0x46fbe6u, 0x46fbb0u, 0x10 }, { 0x46fbf3u, 0x46fbb0u, 0x14 }, { 0x46fc17u, 0x46fbb0u, 0x10 },
    { 0x46fc39u, 0x46fbb0u, 0x10 }, { 0x46fc52u, 0x46fbb0u, 0x10 }, { 0x46fc66u, 0x46fbb0u, 0x10 }, { 0x46fc73u, 0x46fbb0u, 0x14 },
    { 0x46fc97u, 0x46fbb0u, 0x10 }, { 0x46fcb9u, 0x46fbb0u, 0x10 }, { 0x46fcd2u, 0x46fbb0u, 0x10 }, { 0x46fce6u, 0x46fbb0u, 0x10 },
    { 0x46fcf7u, 0x46fbb0u, 0x14 }, { 0x46fd1bu, 0x46fbb0u, 0x10 }, { 0x46fd3cu, 0x46fbb0u, 0x10 }, { 0x46fd55u, 0x46fbb0u, 0x10 },
    { 0x46fd69u, 0x46fbb0u, 0x10 }, { 0x46fd76u, 0x46fbb0u, 0x14 }, { 0x46fd9au, 0x46fbb0u, 0x10 }, { 0x46fdbcu, 0x46fbb0u, 0x10 },
    { 0x46fdd5u, 0x46fbb0u, 0x10 }, { 0x46fde9u, 0x46fbb0u, 0x10 }, { 0x46fdf6u, 0x46fbb0u, 0x14 }, { 0x46fe1au, 0x46fbb0u, 0x10 },
    { 0x46fe3cu, 0x46fbb0u, 0x10 }, { 0x46fe55u, 0x46fbb0u, 0x10 }, { 0x46fe73u, 0x46fbb0u, 0x10 }, { 0x46ff0cu, 0x46fbb0u, 0x10 },
    { 0x46ff3cu, 0x46fbb0u, 0x10 }, { 0x46ff6bu, 0x46fbb0u, 0x10 }, { 0x46ff9bu, 0x46fbb0u, 0x10 }, { 0x46ffcau, 0x46fbb0u, 0x10 },
    { 0x46fffau, 0x46fbb0u, 0x10 }, { 0x470029u, 0x46fbb0u, 0x10 }, { 0x47003cu, 0x46fbb0u, 0x10 }, { 0x470060u, 0x46fbb0u, 0x10 },
    { 0x470081u, 0x46fbb0u, 0x10 }, { 0x47009au, 0x46fbb0u, 0x10 }, { 0x4700aeu, 0x46fbb0u, 0x10 }, { 0x4700bbu, 0x46fbb0u, 0x14 },
    { 0x4700dfu, 0x46fbb0u, 0x10 }, { 0x470101u, 0x46fbb0u, 0x10 }, { 0x47011au, 0x46fbb0u, 0x10 }, { 0x47012eu, 0x46fbb0u, 0x10 },
    { 0x47013bu, 0x46fbb0u, 0x14 }, { 0x47015fu, 0x46fbb0u, 0x10 }, { 0x470181u, 0x46fbb0u, 0x10 }, { 0x47019au, 0x46fbb0u, 0x10 },
    { 0x4701b1u, 0x46fbb0u, 0x10 }, { 0x4701d5u, 0x46fbb0u, 0x10 }, { 0x4701f7u, 0x46fbb0u, 0x10 }, { 0x470210u, 0x46fbb0u, 0x10 },
    { 0x470227u, 0x46fbb0u, 0x10 }, { 0x47024bu, 0x46fbb0u, 0x10 }, { 0x47026du, 0x46fbb0u, 0x10 }, { 0x470286u, 0x46fbb0u, 0x10 },
    { 0x47029au, 0x46fbb0u, 0x10 }, { 0x4702a7u, 0x46fbb0u, 0x14 }, { 0x4702cbu, 0x46fbb0u, 0x10 }, { 0x4702edu, 0x46fbb0u, 0x10 },
    { 0x470306u, 0x46fbb0u, 0x10 }, { 0x470335u, 0x46fbb0u, 0x10 }, { 0x470383u, 0x46fbb0u, 0x10 }, { 0x4703a6u, 0x46fbb0u, 0x2c },
    { 0x4703b0u, 0x46fbb0u, 0x48 }, { 0x4703dau, 0x46fbb0u, 0x10 }, { 0x4703fbu, 0x46fbb0u, 0x10 }, { 0x470414u, 0x46fbb0u, 0x10 },
    { 0x470425u, 0x46fbb0u, 0x10 }, { 0x470449u, 0x46fbb0u, 0x10 }, { 0x47046bu, 0x46fbb0u, 0x10 }, { 0x470484u, 0x46fbb0u, 0x10 },
    { 0x470499u, 0x46fbb0u, 0x10 }, { 0x4704bdu, 0x46fbb0u, 0x10 }, { 0x4704deu, 0x46fbb0u, 0x10 }, { 0x4704f7u, 0x46fbb0u, 0x10 },
    { 0x470508u, 0x46fbb0u, 0x10 }, { 0x47052cu, 0x46fbb0u, 0x10 }, { 0x47054eu, 0x46fbb0u, 0x10 }, { 0x470567u, 0x46fbb0u, 0x10 },
    { 0x470578u, 0x46fbb0u, 0x10 }, { 0x470598u, 0x46fbb0u, 0x10 }, { 0x4705bau, 0x46fbb0u, 0x10 }, { 0x4705d3u, 0x46fbb0u, 0x10 },
    /* batch 63 (0x46ce40: below its aligned frame, gate_base) */
    { 0x46ceddu, 0x46ce40u, 0x290 }, { 0x46cf29u, 0x46ce40u, 0x290 }, { 0x46cf59u, 0x46ce40u, 0x290 }, { 0x46cf89u, 0x46ce40u, 0x290 },
    { 0x46cfb9u, 0x46ce40u, 0x290 }, { 0x46cfddu, 0x46ce40u, 0x290 }, { 0x46d001u, 0x46ce40u, 0x290 }, { 0x46d031u, 0x46ce40u, 0x290 },
    { 0x46d061u, 0x46ce40u, 0x290 }, { 0x46d151u, 0x46ce40u, 0x290 }, { 0x46d20fu, 0x46ce40u, 0x290 }, { 0x46d252u, 0x46ce40u, 0x290 },
    { 0x46d332u, 0x46ce40u, 0x290 }, { 0x46d3dbu, 0x46ce40u, 0x290 }, { 0x46d41bu, 0x46ce40u, 0x290 }, { 0x46d4b3u, 0x46ce40u, 0x290 },
    { 0x46d5bbu, 0x46ce40u, 0x290 }, { 0x46d741u, 0x46ce40u, 0x290 }, { 0x46d81cu, 0x46ce40u, 0x290 }, { 0x46d97au, 0x46ce40u, 0x290 },
    { 0x46da60u, 0x46ce40u, 0x290 }, { 0x46da8cu, 0x46ce40u, 0x290 }, { 0x46dac7u, 0x46ce40u, 0x290 }, { 0x46dafbu, 0x46ce40u, 0x290 },
    { 0x46dbb6u, 0x46ce40u, 0x290 }, { 0x46dd0fu, 0x46ce40u, 0x290 }, { 0x46ce16u, 0x46cdb0u, 0x8 },
    /* batch 62 */
    { 0x470669u, 0x470630u, 0x18 }, { 0x4706eeu, 0x470630u, 0x18 }, { 0x4425fbu, 0x442580u, 0x54 }, { 0x442614u, 0x442580u, 0x54 },
    { 0x44261fu, 0x442580u, 0x54 }, { 0x44262bu, 0x442580u, 0x54 },
    /* batch 61 */
    { 0x404b5bu, 0x404ae0u, 0xa0 }, { 0x404c22u, 0x404ae0u, 0xa0 }, { 0x404c36u, 0x404ae0u, 0xa0 }, { 0x401416u, 0x4013d0u, 0x0 },
    { 0x40145au, 0x4013d0u, 0x0 }, { 0x401487u, 0x4013d0u, 0x0 }, { 0x4014d5u, 0x4013d0u, 0x0 }, { 0x401516u, 0x4013d0u, 0x0 },
    { 0x401534u, 0x4013d0u, 0x0 }, { 0x4078a0u, 0x407830u, 0x28 }, { 0x407906u, 0x407830u, 0x38 }, { 0x40797cu, 0x407830u, 0x28 },
    { 0x4079dbu, 0x407830u, 0x28 }, { 0x46eb44u, 0x46eab0u, 0x68 }, { 0x46ec3au, 0x46eab0u, 0x68 }, { 0x42fc2eu, 0x42fb10u, 0x8 },
    { 0x42fc64u, 0x42fb10u, 0x8 },
    /* batch 60 */
    { 0x45b278u, 0x45b270u, 0xdc }, { 0x45b375u, 0x45b270u, 0xdc }, { 0x45b39eu, 0x45b270u, 0xdc }, { 0x45b3e5u, 0x45b270u, 0xdc },
    { 0x45b401u, 0x45b270u, 0xdc }, { 0x45b418u, 0x45b270u, 0xdc }, { 0x45b442u, 0x45b270u, 0xdc }, { 0x45b4deu, 0x45b270u, 0xdc },
    { 0x45b580u, 0x45b270u, 0xdc }, { 0x45b601u, 0x45b270u, 0xec }, { 0x45b682u, 0x45b270u, 0xfc }, { 0x45b68au, 0x45b270u, 0xdc },
    { 0x45b746u, 0x45b270u, 0xdc }, { 0x45b74eu, 0x45b270u, 0xdc }, { 0x45b8d2u, 0x45b270u, 0xe4 }, { 0x45b8fcu, 0x45b270u, 0xe4 },
    { 0x45b904u, 0x45b270u, 0xe4 }, { 0x45b998u, 0x45b270u, 0xe4 }, { 0x45baabu, 0x45b270u, 0xe4 }, { 0x45bb3au, 0x45b270u, 0xe4 },
    { 0x45bba0u, 0x45b270u, 0xf4 }, { 0x45bc49u, 0x45b270u, 0xe4 }, { 0x45bca9u, 0x45b270u, 0xf4 }, { 0x45bd14u, 0x45b270u, 0x104 },
    { 0x45bd1cu, 0x45b270u, 0xe4 }, { 0x45be27u, 0x45b270u, 0xe4 }, { 0x45be2fu, 0x45b270u, 0xe4 }, { 0x45bebau, 0x45b270u, 0xe4 },
    { 0x45bfa1u, 0x45b270u, 0xe4 }, { 0x45c0fdu, 0x45b270u, 0xdc }, { 0x45c105u, 0x45b270u, 0xdc },
    /* batch 59 */
    { 0x459b05u, 0x459a90u, 0x2c }, { 0x459bc0u, 0x459a90u, 0x2c }, { 0x459cbcu, 0x459a90u, 0x2c }, { 0x459cc4u, 0x459a90u, 0x2c },
    { 0x459e05u, 0x459a90u, 0x2c }, { 0x459e92u, 0x459a90u, 0x2c }, { 0x459eaau, 0x459a90u, 0x2c }, { 0x459f8du, 0x459a90u, 0x2c },
    { 0x459f95u, 0x459a90u, 0x2c }, { 0x45a02eu, 0x459a90u, 0x2c }, { 0x45a06du, 0x459a90u, 0x3c }, { 0x45a075u, 0x459a90u, 0x2c },
    { 0x45a0e0u, 0x459a90u, 0x2c }, { 0x45a169u, 0x459a90u, 0x2c }, { 0x45a171u, 0x459a90u, 0x2c },
    { 0x401674u, 0x401640u, 0x94 }, { 0x40168eu, 0x401640u, 0x94 }, { 0x4016a2u, 0x401640u, 0x94 },
    /* batch 58 */
    { 0x43eb34u, 0x43e790u, 0x290 }, { 0x43ed67u, 0x43e790u, 0x290 }, { 0x43ed9bu, 0x43e790u, 0x290 }, { 0x43edd0u, 0x43e790u, 0x290 },
    { 0x43edffu, 0x43e790u, 0x290 }, { 0x43eea8u, 0x43e790u, 0x290 }, { 0x43ef5eu, 0x43e790u, 0x290 }, { 0x43ef72u, 0x43e790u, 0x290 },
    { 0x43f03fu, 0x43e790u, 0x290 }, { 0x43f089u, 0x43e790u, 0x294 }, { 0x43f09du, 0x43e790u, 0x294 }, { 0x43f0b7u, 0x43e790u, 0x294 },
    { 0x43f147u, 0x43e790u, 0x290 }, { 0x43f236u, 0x43e790u, 0x290 },
    /* batch 57 */
    { 0x401d97u, 0x401a30u, 0x108 }, { 0x401db4u, 0x401a30u, 0x108 }, { 0x401ec9u, 0x401a30u, 0x108 }, { 0x401f0cu, 0x401a30u, 0x108 },
    { 0x401f1eu, 0x401a30u, 0x108 }, { 0x401f3bu, 0x401a30u, 0x108 }, { 0x4020e0u, 0x401a30u, 0x108 }, { 0x4020fdu, 0x401a30u, 0x108 },
    { 0x40212bu, 0x401a30u, 0x108 }, { 0x402148u, 0x401a30u, 0x108 }, { 0x40518au, 0x405160u, 0x8 }, { 0x4051aeu, 0x405160u, 0x8 },
    { 0x4051c0u, 0x405160u, 0x8 }, { 0x4051d2u, 0x405160u, 0x8 },
    /* batch 56 */
    { 0x40461au, 0x404570u, 0x124 }, { 0x404644u, 0x404570u, 0x120 }, { 0x40538cu, 0x4052a0u, 0x14c }, { 0x4053a7u, 0x4052a0u, 0x14c },
    { 0x4053cdu, 0x4052a0u, 0x150 }, { 0x4053e3u, 0x4052a0u, 0x150 }, { 0x405410u, 0x4052a0u, 0x150 }, { 0x405426u, 0x4052a0u, 0x150 },
    { 0x4054c9u, 0x4052a0u, 0x150 }, { 0x40551cu, 0x4054f0u, 0x4 }, { 0x40523bu, 0x4051f0u, 0x10 }, { 0x405267u, 0x4051f0u, 0x10 },
    { 0x40469fu, 0x404680u, 0x10 }, { 0x4046aau, 0x404680u, 0x10 }, { 0x4046bcu, 0x404680u, 0x10 }, { 0x404701u, 0x4046e0u, 0x4 },
    /* batch 55 */
    { 0x40f906u, 0x40f850u, 0x2e4 }, { 0x40f922u, 0x40f850u, 0x2e4 }, { 0x40f939u, 0x40f850u, 0x2e4 }, { 0x40f956u, 0x40f850u, 0x2e4 },
    { 0x40f96du, 0x40f850u, 0x2e4 }, { 0x40fa35u, 0x40f850u, 0x2e4 }, { 0x40fa51u, 0x40f850u, 0x2e4 }, { 0x40fa68u, 0x40f850u, 0x2e4 },
    { 0x40fb00u, 0x40f850u, 0x2e4 }, { 0x40fb1du, 0x40f850u, 0x2e4 }, { 0x40fb34u, 0x40f850u, 0x2e4 }, { 0x40fb4du, 0x40f850u, 0x2e4 },
    { 0x40fb64u, 0x40f850u, 0x2e4 }, { 0x40fd0au, 0x40f850u, 0x2e4 }, { 0x40fd7du, 0x40f850u, 0x2e4 }, { 0x40fd94u, 0x40f850u, 0x2e4 },
    { 0x40fda8u, 0x40f850u, 0x2e4 }, { 0x40ffefu, 0x40f850u, 0x2e4 }, { 0x410020u, 0x40f850u, 0x2e4 }, { 0x410037u, 0x40f850u, 0x2e4 },
    { 0x41004bu, 0x40f850u, 0x2e4 }, { 0x41026bu, 0x40f850u, 0x2e4 }, { 0x4102deu, 0x40f850u, 0x2e4 }, { 0x4102f5u, 0x40f850u, 0x2e4 },
    { 0x410309u, 0x40f850u, 0x2e4 }, { 0x410481u, 0x40f850u, 0x2e4 }, { 0x4104f4u, 0x40f850u, 0x2e4 }, { 0x41050bu, 0x40f850u, 0x2e4 },
    { 0x41051fu, 0x40f850u, 0x2e4 }, { 0x410687u, 0x40f850u, 0x2e4 }, { 0x41069bu, 0x40f850u, 0x2e4 }, { 0x4106b2u, 0x40f850u, 0x2e4 },
    { 0x4106c6u, 0x40f850u, 0x2e4 }, { 0x4106dau, 0x40f850u, 0x2e4 }, { 0x4106f1u, 0x40f850u, 0x2e4 }, { 0x4107e1u, 0x40f850u, 0x2e4 },
    { 0x4107f2u, 0x40f850u, 0x2e4 }, { 0x410806u, 0x40f850u, 0x2e4 }, { 0x410838u, 0x40f850u, 0x2e4 }, { 0x41084fu, 0x40f850u, 0x2e4 },
    { 0x410863u, 0x40f850u, 0x2e4 }, { 0x41087au, 0x40f850u, 0x2e4 }, { 0x41091au, 0x40f850u, 0x2e4 }, { 0x41092eu, 0x40f850u, 0x2e4 },
    { 0x410945u, 0x40f850u, 0x2e4 }, { 0x4109e7u, 0x40f850u, 0x2e4 }, { 0x4109fbu, 0x40f850u, 0x2e4 }, { 0x410a12u, 0x40f850u, 0x2e4 },
    { 0x410a26u, 0x40f850u, 0x2e4 }, { 0x410a3au, 0x40f850u, 0x2e4 }, { 0x410a51u, 0x40f850u, 0x2e4 }, { 0x410b26u, 0x40f850u, 0x2e4 },
    { 0x410b3au, 0x40f850u, 0x2e4 }, { 0x410b51u, 0x40f850u, 0x2e4 }, { 0x410b65u, 0x40f850u, 0x2e4 }, { 0x410b79u, 0x40f850u, 0x2e4 },
    { 0x410b90u, 0x40f850u, 0x2e4 }, { 0x410c92u, 0x40f850u, 0x2e4 }, { 0x410ca6u, 0x40f850u, 0x2e4 }, { 0x410cbdu, 0x40f850u, 0x2e4 },
    { 0x410cd1u, 0x40f850u, 0x2e4 }, { 0x410ce8u, 0x40f850u, 0x2e4 }, { 0x410cfcu, 0x40f850u, 0x2e4 }, { 0x410d13u, 0x40f850u, 0x2e4 },
    { 0x410d27u, 0x40f850u, 0x2e4 }, { 0x410d3eu, 0x40f850u, 0x2e4 }, { 0x410dc1u, 0x40f850u, 0x2e4 }, { 0x410dd5u, 0x40f850u, 0x2e4 },
    { 0x410decu, 0x40f850u, 0x2e4 }, { 0x410e00u, 0x40f850u, 0x2e4 }, { 0x410e17u, 0x40f850u, 0x2e4 }, { 0x410e2bu, 0x40f850u, 0x2e4 },
    { 0x410e42u, 0x40f850u, 0x2e4 }, { 0x410e56u, 0x40f850u, 0x2e4 }, { 0x410e6du, 0x40f850u, 0x2e4 },
    /* batch 54 */
    { 0x436716u, 0x4360f0u, 0x27c }, { 0x436733u, 0x4360f0u, 0x27c }, { 0x43674au, 0x4360f0u, 0x27c }, { 0x43675eu, 0x4360f0u, 0x27c },
    { 0x436775u, 0x4360f0u, 0x27c }, { 0x436791u, 0x4360f0u, 0x27c }, { 0x4367a8u, 0x4360f0u, 0x27c }, { 0x436833u, 0x4360f0u, 0x27c },
    { 0x436850u, 0x4360f0u, 0x27c }, { 0x436867u, 0x4360f0u, 0x27c }, { 0x43687bu, 0x4360f0u, 0x27c }, { 0x436892u, 0x4360f0u, 0x27c },
    { 0x4368a8u, 0x4360f0u, 0x27c }, { 0x4368d6u, 0x4360f0u, 0x27c }, { 0x4368edu, 0x4360f0u, 0x27c }, { 0x4369eau, 0x4360f0u, 0x27c },
    { 0x436b44u, 0x4360f0u, 0x27c }, { 0x436b92u, 0x4360f0u, 0x27c }, { 0x436bacu, 0x4360f0u, 0x27c }, { 0x436bc3u, 0x4360f0u, 0x27c },
    { 0x436bf0u, 0x4360f0u, 0x27c }, { 0x436bf7u, 0x4360f0u, 0x27c }, { 0x436c03u, 0x4360f0u, 0x27c }, { 0x436c0au, 0x4360f0u, 0x27c },
    { 0x436ca7u, 0x4360f0u, 0x27c }, { 0x436e24u, 0x4360f0u, 0x27c }, { 0x436e5au, 0x4360f0u, 0x27c }, { 0x436e74u, 0x4360f0u, 0x27c },
    { 0x436ea2u, 0x4360f0u, 0x27c }, { 0x436eb9u, 0x4360f0u, 0x27c }, { 0x436ecdu, 0x4360f0u, 0x27c }, { 0x436ee4u, 0x4360f0u, 0x27c },
    { 0x436f09u, 0x4360f0u, 0x27c }, { 0x436f12u, 0x4360f0u, 0x27c }, { 0x436f19u, 0x4360f0u, 0x27c }, { 0x436f95u, 0x4360f0u, 0x27c },
    { 0x4370b2u, 0x4360f0u, 0x27c }, { 0x4370dfu, 0x4360f0u, 0x27c }, { 0x4370f6u, 0x4360f0u, 0x27c }, { 0x43710du, 0x4360f0u, 0x27c },
    { 0x437250u, 0x4360f0u, 0x27c }, { 0x43727fu, 0x4360f0u, 0x27c }, { 0x4372a8u, 0x4360f0u, 0x27c }, { 0x4372bfu, 0x4360f0u, 0x27c },
    { 0x4372d6u, 0x4360f0u, 0x27c }, { 0x437399u, 0x4360f0u, 0x27c }, { 0x4373dfu, 0x4360f0u, 0x27c }, { 0x4373f3u, 0x4360f0u, 0x27c },
    { 0x43740au, 0x4360f0u, 0x27c }, { 0x437421u, 0x4360f0u, 0x27c }, { 0x437471u, 0x4360f0u, 0x27c }, { 0x437585u, 0x4360f0u, 0x27c },
    { 0x43759du, 0x4360f0u, 0x27c }, { 0x4375b4u, 0x4360f0u, 0x27c }, { 0x4375cbu, 0x4360f0u, 0x27c }, { 0x437653u, 0x4360f0u, 0x27c },
    /* batch 53 */
    { 0x434e25u, 0x434af0u, 0x1c0 }, { 0x434e42u, 0x434af0u, 0x1c0 }, { 0x434e59u, 0x434af0u, 0x1c0 }, { 0x434ea7u, 0x434af0u, 0x1c0 },
    { 0x434ec1u, 0x434af0u, 0x1c0 }, { 0x434ed8u, 0x434af0u, 0x1c0 }, { 0x435042u, 0x434af0u, 0x1c0 }, { 0x43505fu, 0x434af0u, 0x1c0 },
    { 0x435076u, 0x434af0u, 0x1c0 }, { 0x4350bbu, 0x434af0u, 0x1c0 }, { 0x4350d5u, 0x434af0u, 0x1c0 }, { 0x4350ecu, 0x434af0u, 0x1c0 },
    { 0x4352f0u, 0x434af0u, 0x1c0 }, { 0x43530du, 0x434af0u, 0x1c0 }, { 0x435324u, 0x434af0u, 0x1c0 }, { 0x4354a8u, 0x434af0u, 0x1c0 },
    { 0x4354c5u, 0x434af0u, 0x1c0 }, { 0x4354dcu, 0x434af0u, 0x1c0 }, { 0x43552du, 0x434af0u, 0x1c0 }, { 0x43554au, 0x434af0u, 0x1c0 },
    { 0x435561u, 0x434af0u, 0x1c0 }, { 0x4356a5u, 0x434af0u, 0x1c0 }, { 0x4356c2u, 0x434af0u, 0x1c0 }, { 0x4356d9u, 0x434af0u, 0x1c0 },
    { 0x43572au, 0x434af0u, 0x1c0 }, { 0x435747u, 0x434af0u, 0x1c0 }, { 0x43575eu, 0x434af0u, 0x1c0 }, { 0x4358c0u, 0x434af0u, 0x1c0 },
    { 0x4358ddu, 0x434af0u, 0x1c0 }, { 0x4358f4u, 0x434af0u, 0x1c0 }, { 0x43593cu, 0x434af0u, 0x1c0 }, { 0x435959u, 0x434af0u, 0x1c0 },
    { 0x435970u, 0x434af0u, 0x1c0 }, { 0x435a08u, 0x434af0u, 0x1c0 }, { 0x435a25u, 0x434af0u, 0x1c0 }, { 0x435a3cu, 0x434af0u, 0x1c0 },
    { 0x435a84u, 0x434af0u, 0x1c0 }, { 0x435aa1u, 0x434af0u, 0x1c0 }, { 0x435ab8u, 0x434af0u, 0x1c0 }, { 0x435aceu, 0x434af0u, 0x1c0 },
    { 0x435ae5u, 0x434af0u, 0x1c0 }, { 0x435b01u, 0x434af0u, 0x1c0 }, { 0x435b18u, 0x434af0u, 0x1c0 }, { 0x435c3au, 0x434af0u, 0x1c0 },
    { 0x435c57u, 0x434af0u, 0x1c0 }, { 0x435c6eu, 0x434af0u, 0x1c0 }, { 0x435cb6u, 0x434af0u, 0x1c0 }, { 0x435cd3u, 0x434af0u, 0x1c0 },
    { 0x435ceau, 0x434af0u, 0x1c0 }, { 0x435e1au, 0x434af0u, 0x1c0 }, { 0x435e37u, 0x434af0u, 0x1c0 }, { 0x435e4eu, 0x434af0u, 0x1c0 },
    { 0x435e96u, 0x434af0u, 0x1c0 }, { 0x435eb3u, 0x434af0u, 0x1c0 }, { 0x435ecau, 0x434af0u, 0x1c0 }, { 0x436007u, 0x434af0u, 0x1c0 },
    { 0x43601bu, 0x434af0u, 0x1c0 }, { 0x436038u, 0x434af0u, 0x1c0 }, { 0x436057u, 0x434af0u, 0x1c0 }, { 0x436074u, 0x434af0u, 0x1c0 },
    /* batch 52 */
    { 0x406a86u, 0x4069f0u, 0x128 }, { 0x406bffu, 0x4069f0u, 0x138 }, { 0x406c13u, 0x4069f0u, 0x138 }, { 0x406c18u, 0x4069f0u, 0x138 },
    { 0x406c70u, 0x4069f0u, 0x138 }, { 0x406c78u, 0x4069f0u, 0x138 }, { 0x406ca3u, 0x406ca0u, 0x3c }, { 0x406d74u, 0x406ca0u, 0x3c },
    { 0x406e28u, 0x406ca0u, 0x3c }, { 0x406fdcu, 0x406ca0u, 0x3c }, { 0x406fe4u, 0x406ca0u, 0x3c }, { 0x478cabu, 0x478c80u, 0x1c },
    { 0x478d78u, 0x478d70u, 0xc }, { 0x478d8fu, 0x478d70u, 0xc }, { 0x478d3du, 0x478d00u, 0x34 },
    { 0x4327afu, 0x432780u, 0x560 }, { 0x4327c8u, 0x432780u, 0x560 }, { 0x4327d4u, 0x432780u, 0x560 }, { 0x432df5u, 0x432780u, 0x560 },
    { 0x432dfcu, 0x432780u, 0x564 },
    /* batch 51 */
    { 0x431bd4u, 0x431ad0u, 0xa8 }, { 0x431da6u, 0x431ad0u, 0xac }, { 0x431deeu, 0x431ad0u, 0xac }, { 0x431e08u, 0x431ad0u, 0xac },
    { 0x431e1cu, 0x431ad0u, 0xac }, { 0x431f50u, 0x431ad0u, 0xac }, { 0x431f98u, 0x431ad0u, 0xac }, { 0x431fb2u, 0x431ad0u, 0xac },
    { 0x431fc6u, 0x431ad0u, 0xac }, { 0x43201cu, 0x431ad0u, 0xac }, { 0x432022u, 0x431ad0u, 0xac }, { 0x4320a6u, 0x431ad0u, 0xac },
    { 0x4320eeu, 0x431ad0u, 0xac }, { 0x432124u, 0x431ad0u, 0xac }, { 0x432138u, 0x431ad0u, 0xac }, { 0x432152u, 0x431ad0u, 0xac },
    { 0x432166u, 0x431ad0u, 0xac }, { 0x432189u, 0x431ad0u, 0xac }, { 0x43219du, 0x431ad0u, 0xac }, { 0x4321b5u, 0x431ad0u, 0xac },
    { 0x4321d0u, 0x431ad0u, 0xac }, { 0x4321e4u, 0x431ad0u, 0xac }, { 0x4321fcu, 0x431ad0u, 0xac }, { 0x432210u, 0x431ad0u, 0xac },
    { 0x432266u, 0x431ad0u, 0xac }, { 0x43226cu, 0x431ad0u, 0xac }, { 0x43228au, 0x431ad0u, 0xac }, { 0x4322a4u, 0x431ad0u, 0xac },
    /* batch 50 */
    { 0x432417u, 0x432330u, 0x158 }, { 0x432443u, 0x432330u, 0x158 }, { 0x432457u, 0x432330u, 0x158 }, { 0x43246eu, 0x432330u, 0x158 },
    { 0x432527u, 0x432330u, 0x158 }, { 0x432554u, 0x432330u, 0x158 }, { 0x432568u, 0x432330u, 0x158 }, { 0x43257fu, 0x432330u, 0x158 },
    { 0x432596u, 0x432330u, 0x158 }, { 0x4325d6u, 0x432330u, 0x158 }, { 0x43270du, 0x432330u, 0x160 }, { 0x433bcfu, 0x433a60u, 0x10 },
    { 0x433c0eu, 0x433a60u, 0x10 }, { 0x433c5bu, 0x433a60u, 0x10 }, { 0x433c6cu, 0x433a60u, 0x10 }, { 0x433c80u, 0x433a60u, 0x10 },
    { 0x433ca5u, 0x433a60u, 0x10 }, { 0x433caeu, 0x433a60u, 0x10 }, { 0x433cb5u, 0x433a60u, 0x10 }, { 0x433d48u, 0x433a60u, 0x10 },
    { 0x433daeu, 0x433a60u, 0x10 }, { 0x433ddfu, 0x433a60u, 0x10 }, { 0x433debu, 0x433a60u, 0x10 }, { 0x433dfcu, 0x433a60u, 0x10 },
    { 0x433e08u, 0x433a60u, 0x10 }, { 0x433e1cu, 0x433a60u, 0x10 }, { 0x433e2bu, 0x433a60u, 0x10 }, { 0x433e3fu, 0x433a60u, 0x10 },
    { 0x433e4eu, 0x433a60u, 0x10 },
    /* batch 49 */
    { 0x4341b7u, 0x434000u, 0x80 }, { 0x434202u, 0x434000u, 0x80 }, { 0x43421bu, 0x434000u, 0x80 }, { 0x43422fu, 0x434000u, 0x80 },
    { 0x434280u, 0x434000u, 0x80 }, { 0x4343e1u, 0x434000u, 0x80 }, { 0x4344e0u, 0x434000u, 0x80 }, { 0x4344e5u, 0x434000u, 0x80 },
    { 0x4344eau, 0x434000u, 0x80 }, { 0x434537u, 0x434000u, 0x80 }, { 0x43453cu, 0x434000u, 0x80 }, { 0x434541u, 0x434000u, 0x80 },
    { 0x43454bu, 0x434000u, 0x80 }, { 0x434564u, 0x434000u, 0x80 }, { 0x434598u, 0x434000u, 0x80 }, { 0x4345b2u, 0x434000u, 0x80 },
    { 0x4345dbu, 0x434000u, 0x80 }, { 0x434609u, 0x434000u, 0x80 }, { 0x434632u, 0x434000u, 0x80 }, { 0x43464cu, 0x434000u, 0x80 },
    { 0x434675u, 0x434000u, 0x80 }, { 0x4346b6u, 0x434000u, 0x80 }, { 0x433fe2u, 0x433fe0u, 0x0 }, { 0x433ff2u, 0x433ff0u, 0x0 },
    { 0x433330u, 0x4332f0u, 0x62c }, { 0x433349u, 0x4332f0u, 0x62c }, { 0x433355u, 0x4332f0u, 0x62c }, { 0x4335d9u, 0x4332f0u, 0x62c },
    { 0x4335fau, 0x4332f0u, 0x62c }, { 0x433611u, 0x4332f0u, 0x62c }, { 0x43362du, 0x4332f0u, 0x62c }, { 0x433644u, 0x4332f0u, 0x62c },
    { 0x4337ccu, 0x433790u, 0x560 }, { 0x4337e5u, 0x433790u, 0x560 }, { 0x4337f1u, 0x433790u, 0x560 }, { 0x431a06u, 0x4317f0u, 0x4e4 },
    { 0x431a1eu, 0x4317f0u, 0x4e4 }, { 0x431a32u, 0x4317f0u, 0x4e4 }, { 0x431a49u, 0x4317f0u, 0x4e4 }, { 0x431aa0u, 0x4317f0u, 0x4e4 },
    /* batch 48 */
    { 0x479b7eu, 0x479b50u, 0x114 }, { 0x479b88u, 0x479b50u, 0x114 }, { 0x479becu, 0x479b50u, 0x114 }, { 0x479c51u, 0x479b50u, 0x114 },
    { 0x479c7bu, 0x479b50u, 0x114 }, { 0x479c9bu, 0x479b50u, 0x114 }, { 0x479ccbu, 0x479b50u, 0x114 }, { 0x479cfbu, 0x479b50u, 0x114 },
    { 0x479d17u, 0x479b50u, 0x114 }, { 0x479d1eu, 0x479b50u, 0x118 }, { 0x479dadu, 0x479b50u, 0x114 }, { 0x479e13u, 0x479b50u, 0x114 },
    { 0x479e8cu, 0x479b50u, 0x114 }, { 0x479f31u, 0x479b50u, 0x114 }, { 0x479f41u, 0x479b50u, 0x118 }, { 0x479ff2u, 0x479b50u, 0x114 },
    { 0x47a10cu, 0x479b50u, 0x114 }, { 0x47a123u, 0x479b50u, 0x114 }, { 0x47a1b8u, 0x479b50u, 0x114 }, { 0x47a1cfu, 0x479b50u, 0x114 },
    { 0x47a1e2u, 0x479b50u, 0x114 }, { 0x47a1ebu, 0x479b50u, 0x114 }, { 0x47a230u, 0x479b50u, 0x114 }, { 0x47a264u, 0x479b50u, 0x118 },
    { 0x47a26eu, 0x479b50u, 0x124 }, { 0x47a2c7u, 0x479b50u, 0x114 }, { 0x47a2d9u, 0x479b50u, 0x114 }, { 0x47a2efu, 0x479b50u, 0x118 },
    { 0x47a2f9u, 0x479b50u, 0x124 }, { 0x47a39cu, 0x479b50u, 0x114 }, { 0x47a3c1u, 0x479b50u, 0x114 }, { 0x47a424u, 0x479b50u, 0x114 },
    { 0x47a476u, 0x479b50u, 0x114 }, { 0x47a4aeu, 0x479b50u, 0x114 }, { 0x47a4d9u, 0x479b50u, 0x12c }, { 0x47a4fdu, 0x479b50u, 0x144 },
    { 0x47a532u, 0x479b50u, 0x114 }, { 0x47a57eu, 0x479b50u, 0x114 }, { 0x47a69du, 0x479b50u, 0x114 }, { 0x4797c2u, 0x479570u, 0x13c },
    /* batch 47 */
    { 0x47a6f8u, 0x47a6d0u, 0x234 }, { 0x47a772u, 0x47a6d0u, 0x234 }, { 0x47a77au, 0x47a6d0u, 0x234 }, { 0x47a899u, 0x47a6d0u, 0x234 },
    { 0x47a8a5u, 0x47a6d0u, 0x244 }, { 0x47a912u, 0x47a6d0u, 0x244 }, { 0x47a968u, 0x47a6d0u, 0x254 }, { 0x47a9d0u, 0x47a6d0u, 0x264 },
    { 0x47aa52u, 0x47a6d0u, 0x244 }, { 0x47aa5au, 0x47a6d0u, 0x244 }, { 0x47ab7cu, 0x47a6d0u, 0x244 }, { 0x47ac39u, 0x47a6d0u, 0x244 },
    { 0x47acadu, 0x47a6d0u, 0x244 }, { 0x47ad1bu, 0x47a6d0u, 0x244 }, { 0x47adffu, 0x47a6d0u, 0x244 }, { 0x47ae1bu, 0x47a6d0u, 0x244 },
    { 0x47ae46u, 0x47a6d0u, 0x244 }, { 0x47aedcu, 0x47a6d0u, 0x244 }, { 0x47aef9u, 0x47a6d0u, 0x244 }, { 0x47af12u, 0x47a6d0u, 0x250 },
    { 0x47af96u, 0x47a6d0u, 0x244 }, { 0x47af9eu, 0x47a6d0u, 0x244 }, { 0x47b036u, 0x47a6d0u, 0x244 }, { 0x47b055u, 0x47a6d0u, 0x258 },
    { 0x47b1d0u, 0x47a6d0u, 0x244 }, { 0x47b1ecu, 0x47a6d0u, 0x244 }, { 0x47b206u, 0x47a6d0u, 0x244 }, { 0x47b227u, 0x47a6d0u, 0x250 },
    { 0x47b2a4u, 0x47a6d0u, 0x244 }, { 0x47b2acu, 0x47a6d0u, 0x244 }, { 0x47b2b1u, 0x47a6d0u, 0x244 }, { 0x47b2b6u, 0x47a6d0u, 0x244 },
    /* batch 46 */
    { 0x467c08u, 0x467be0u, 0x12c }, { 0x467d28u, 0x467be0u, 0x12c }, { 0x467d30u, 0x467be0u, 0x12c }, { 0x467e2fu, 0x467be0u, 0x12c },
    { 0x467e37u, 0x467be0u, 0x12c }, { 0x467eeeu, 0x467be0u, 0x12c }, { 0x467ef6u, 0x467be0u, 0x12c }, { 0x467fc3u, 0x467be0u, 0x12c },
    { 0x467fd1u, 0x467be0u, 0x138 }, { 0x468057u, 0x467be0u, 0x12c }, { 0x46805fu, 0x467be0u, 0x12c }, { 0x468138u, 0x467be0u, 0x12c },
    { 0x468146u, 0x467be0u, 0x138 }, { 0x4681ccu, 0x467be0u, 0x12c }, { 0x4681d4u, 0x467be0u, 0x12c }, { 0x4681f3u, 0x467be0u, 0x28 },
    { 0x468280u, 0x467be0u, 0x28 }, { 0x468288u, 0x467be0u, 0x28 }, { 0x468323u, 0x467be0u, 0x30 }, { 0x46832bu, 0x467be0u, 0x30 },
    { 0x468413u, 0x467be0u, 0x30 }, { 0x46841bu, 0x467be0u, 0x30 }, { 0x46851du, 0x467be0u, 0x30 }, { 0x468525u, 0x467be0u, 0x30 },
    /* batch 45 */
    { 0x47d3eau, 0x47d3e0u, 0x150 }, { 0x47d40eu, 0x47d3e0u, 0x150 }, { 0x47d46au, 0x47d3e0u, 0x150 }, { 0x47d472u, 0x47d3e0u, 0x150 },
    { 0x47d4ffu, 0x47d3e0u, 0x150 }, { 0x47d507u, 0x47d3e0u, 0x150 }, { 0x47d5c8u, 0x47d3e0u, 0x150 }, { 0x47d5d0u, 0x47d3e0u, 0x150 },
    { 0x47d63cu, 0x47d3e0u, 0x150 }, { 0x47d766u, 0x47d3e0u, 0x150 }, { 0x47d7adu, 0x47d3e0u, 0x150 }, { 0x47d7d5u, 0x47d3e0u, 0x15c },
    { 0x47d806u, 0x47d3e0u, 0x150 }, { 0x47d81cu, 0x47d3e0u, 0x15c }, { 0x47d84du, 0x47d3e0u, 0x150 }, { 0x47d863u, 0x47d3e0u, 0x15c },
    { 0x47d89bu, 0x47d3e0u, 0x150 }, { 0x47d8b1u, 0x47d3e0u, 0x15c }, { 0x47d8e6u, 0x47d3e0u, 0x150 }, { 0x47d8fcu, 0x47d3e0u, 0x15c },
    { 0x47d9a8u, 0x47d3e0u, 0x150 }, { 0x47d9ceu, 0x47d3e0u, 0x150 }, { 0x47da83u, 0x47d3e0u, 0x150 }, { 0x47daa9u, 0x47d3e0u, 0x150 },
    { 0x47db23u, 0x47d3e0u, 0x150 }, { 0x47dba9u, 0x47d3e0u, 0x150 }, { 0x47dc0bu, 0x47d3e0u, 0x150 }, { 0x47dcf5u, 0x47d3e0u, 0x150 },
    { 0x47dddeu, 0x47d3e0u, 0x150 }, { 0x47dde6u, 0x47d3e0u, 0x150 }, { 0x47de12u, 0x47d3e0u, 0x150 }, { 0x47de4cu, 0x47d3e0u, 0x150 },
    { 0x47de68u, 0x47d3e0u, 0x164 }, { 0x47de72u, 0x47d3e0u, 0x150 }, { 0x47de77u, 0x47d3e0u, 0x150 }, { 0x47de7cu, 0x47d3e0u, 0x150 },
    /* batch 44 */
    { 0x477b8cu, 0x477b60u, 0x254 }, { 0x477ce2u, 0x477b60u, 0x254 }, { 0x477ceau, 0x477b60u, 0x254 }, { 0x477db3u, 0x477b60u, 0x254 },
    { 0x477dbbu, 0x477b60u, 0x254 }, { 0x477dc0u, 0x477b60u, 0x254 }, { 0x477eb7u, 0x477b60u, 0x254 }, { 0x477f82u, 0x477b60u, 0x254 },
    { 0x477fb9u, 0x477b60u, 0x254 }, { 0x477fe5u, 0x477b60u, 0x254 }, { 0x478006u, 0x477b60u, 0x254 }, { 0x47802cu, 0x477b60u, 0x254 },
    { 0x478049u, 0x477b60u, 0x254 }, { 0x47806fu, 0x477b60u, 0x254 }, { 0x4780dcu, 0x477b60u, 0x254 }, { 0x4781e7u, 0x477b60u, 0x254 },
    { 0x478200u, 0x477b60u, 0x254 }, { 0x47821au, 0x477b60u, 0x254 }, { 0x4782b8u, 0x477b60u, 0x254 }, { 0x478322u, 0x477b60u, 0x254 },
    { 0x478390u, 0x477b60u, 0x254 }, { 0x478398u, 0x477b60u, 0x254 }, { 0x4783b3u, 0x477b60u, 0x254 }, { 0x4783cdu, 0x477b60u, 0x254 },
    { 0x4783ffu, 0x477b60u, 0x254 }, { 0x478437u, 0x477b60u, 0x254 }, { 0x478454u, 0x477b60u, 0x254 }, { 0x47851bu, 0x477b60u, 0x254 },
    { 0x478543u, 0x477b60u, 0x268 }, { 0x47856au, 0x477b60u, 0x274 }, { 0x4785a3u, 0x477b60u, 0x254 }, { 0x478632u, 0x477b60u, 0x254 },
    { 0x47863au, 0x477b60u, 0x254 }, { 0x478674u, 0x477b60u, 0x254 },
    /* batch 43 */
    { 0x407477u, 0x4072a0u, 0x38 }, { 0x407537u, 0x4072a0u, 0x38 }, { 0x407553u, 0x4072a0u, 0x38 }, { 0x407634u, 0x4072a0u, 0x38 },
    { 0x407657u, 0x4072a0u, 0x38 }, { 0x477832u, 0x477800u, 0x110 }, { 0x47784cu, 0x477800u, 0x110 }, { 0x477866u, 0x477800u, 0x110 },
    { 0x4778e9u, 0x477800u, 0x110 }, { 0x47798du, 0x477800u, 0x110 }, { 0x4779cau, 0x477800u, 0x114 }, { 0x4779d4u, 0x477800u, 0x124 },
    { 0x4779eau, 0x477800u, 0x110 }, { 0x477a2bu, 0x477800u, 0x110 }, { 0x477a38u, 0x477800u, 0x110 }, { 0x477abdu, 0x477800u, 0x110 },
    { 0x477aefu, 0x477800u, 0x110 }, { 0x477af9u, 0x477800u, 0x118 }, { 0x477b05u, 0x477800u, 0x110 }, { 0x477b0du, 0x477800u, 0x110 },
    /* batch 42 */
    { 0x46b2f0u, 0x46b230u, 0x138 }, { 0x46b2f8u, 0x46b230u, 0x138 }, { 0x46b3d7u, 0x46b230u, 0x13c }, { 0x46b3dfu, 0x46b230u, 0x13c },
    { 0x46b465u, 0x46b230u, 0x13c }, { 0x46b48bu, 0x46b230u, 0x13c }, { 0x46b4bau, 0x46b230u, 0x13c }, { 0x46b5abu, 0x46b230u, 0x138 },
    { 0x46b5c7u, 0x46b230u, 0x138 }, { 0x46b672u, 0x46b230u, 0x12c }, { 0x46b677u, 0x46b230u, 0x13c }, { 0x469e87u, 0x469da0u, 0x1a0 },
    { 0x469e8cu, 0x469da0u, 0x1b0 }, { 0x469f00u, 0x469da0u, 0x1b0 }, { 0x469f05u, 0x469da0u, 0x1c0 }, { 0x469f7cu, 0x469da0u, 0x1c0 },
    { 0x469f84u, 0x469da0u, 0x1a0 }, { 0x46a073u, 0x469da0u, 0x1a0 }, { 0x46a125u, 0x469da0u, 0x1a0 }, { 0x46a12du, 0x469da0u, 0x1a0 },
    { 0x46a2d7u, 0x469da0u, 0x1a0 }, { 0x46a38cu, 0x469da0u, 0x1a0 }, { 0x46a415u, 0x469da0u, 0x1a0 }, { 0x46a468u, 0x469da0u, 0x1a0 },
    { 0x46a49du, 0x469da0u, 0x1a0 }, { 0x46a51eu, 0x469da0u, 0x1a0 }, { 0x46a53bu, 0x469da0u, 0x1b4 }, { 0x46a561u, 0x469da0u, 0x1a0 },
    { 0x46a586u, 0x469da0u, 0x1a0 }, { 0x46a5ddu, 0x469da0u, 0x1a0 }, { 0x46a61du, 0x469da0u, 0x1a0 }, { 0x46a730u, 0x469da0u, 0x1a0 },
    { 0x46a822u, 0x469da0u, 0x1a0 }, { 0x46a842u, 0x469da0u, 0x1a0 }, { 0x46a8a9u, 0x469da0u, 0x1a0 }, { 0x46a973u, 0x469da0u, 0x190 },
    { 0x46a978u, 0x469da0u, 0x1a0 }, { 0x46a995u, 0x469da0u, 0x1a0 },
    /* batch 41 */
    { 0x46a9ffu, 0x46a9b0u, 0x40 }, { 0x46aabdu, 0x46a9b0u, 0x40 }, { 0x46aaeau, 0x46a9b0u, 0x40 }, { 0x46ab36u, 0x46a9b0u, 0x40 },
    { 0x46abf7u, 0x46a9b0u, 0x30 }, { 0x46abfcu, 0x46a9b0u, 0x40 }, { 0x46ac60u, 0x46ac10u, 0x134 }, { 0x46aca0u, 0x46ac10u, 0x134 },
    { 0x46acd1u, 0x46ac10u, 0x134 }, { 0x46acfau, 0x46ac10u, 0x140 }, { 0x46ad12u, 0x46ac10u, 0x154 }, { 0x46ad29u, 0x46ac10u, 0x160 },
    { 0x46ad44u, 0x46ac10u, 0x134 }, { 0x46ad5bu, 0x46ac10u, 0x140 }, { 0x46ad7au, 0x46ac10u, 0x154 }, { 0x46ad91u, 0x46ac10u, 0x160 },
    { 0x46adb3u, 0x46ac10u, 0x134 }, { 0x46adcau, 0x46ac10u, 0x140 }, { 0x46ae79u, 0x46ac10u, 0x12c }, { 0x46ae7eu, 0x46ac10u, 0x13c },
    { 0x46af7bu, 0x46ae90u, 0x14c }, { 0x46afaau, 0x46ae90u, 0x14c }, { 0x46b0a0u, 0x46ae90u, 0x14c }, { 0x46b0a8u, 0x46ae90u, 0x14c },
    { 0x46b132u, 0x46ae90u, 0x14c }, { 0x46b159u, 0x46ae90u, 0x14c }, { 0x46b19au, 0x46ae90u, 0x14c }, { 0x46b1b5u, 0x46ae90u, 0x160 },
    { 0x46b1d8u, 0x46ae90u, 0x14c }, { 0x46b21bu, 0x46ae90u, 0x14c },
    /* batch 40 */
    { 0x46ba7bu, 0x46ba50u, 0x174 }, { 0x46bb50u, 0x46ba50u, 0x178 }, { 0x46bb58u, 0x46ba50u, 0x178 }, { 0x46bbd2u, 0x46ba50u, 0x178 },
    { 0x46bbdau, 0x46ba50u, 0x178 }, { 0x46bbf9u, 0x46ba50u, 0x178 }, { 0x46bc05u, 0x46ba50u, 0x178 }, { 0x46bc11u, 0x46ba50u, 0x178 },
    { 0x46bc16u, 0x46ba50u, 0x178 }, { 0x46bc1du, 0x46ba50u, 0x178 }, { 0x46bce4u, 0x46ba50u, 0x178 }, { 0x46bcecu, 0x46ba50u, 0x178 },
    { 0x46bd48u, 0x46ba50u, 0x178 }, { 0x46bda5u, 0x46ba50u, 0x178 }, { 0x46bde0u, 0x46ba50u, 0x178 }, { 0x46be53u, 0x46ba50u, 0x178 },
    { 0x46be69u, 0x46ba50u, 0x178 }, { 0x46bef1u, 0x46ba50u, 0x178 }, { 0x46bef9u, 0x46ba50u, 0x178 }, { 0x46c104u, 0x46ba50u, 0x178 },
    { 0x46c143u, 0x46ba50u, 0x178 }, { 0x46c183u, 0x46ba50u, 0x174 }, { 0x46c1d5u, 0x46ba50u, 0x174 }, { 0x46c213u, 0x46ba50u, 0x174 },
    { 0x46c297u, 0x46ba50u, 0x174 }, { 0x46c2cdu, 0x46ba50u, 0x188 }, { 0x46c2ebu, 0x46ba50u, 0x198 }, { 0x46c330u, 0x46ba50u, 0x174 },
    { 0x46c34eu, 0x46ba50u, 0x174 }, { 0x46c381u, 0x46ba50u, 0x174 }, { 0x46c3cau, 0x46ba50u, 0x174 }, { 0x46c406u, 0x46ba50u, 0x174 },
    { 0x46c425u, 0x46ba50u, 0x188 }, { 0x46c44eu, 0x46ba50u, 0x174 }, { 0x46c45du, 0x46ba50u, 0x17c }, { 0x46c47eu, 0x46ba50u, 0x184 },
    { 0x46c4b8u, 0x46ba50u, 0x174 }, { 0x46c4e0u, 0x46ba50u, 0x174 }, { 0x46c50bu, 0x46ba50u, 0x188 }, { 0x46c5cbu, 0x46ba50u, 0x174 },
    { 0x46c5d3u, 0x46ba50u, 0x174 }, { 0x46c630u, 0x46ba50u, 0x174 }, { 0x46c64du, 0x46ba50u, 0x174 }, { 0x46c6e9u, 0x46ba50u, 0x174 },
    { 0x46c6f1u, 0x46ba50u, 0x174 }, { 0x46c76bu, 0x46ba50u, 0x174 }, { 0x46c789u, 0x46ba50u, 0x174 },
    /* batch 39 */
    { 0x46703du, 0x466ee0u, 0x188 }, { 0x4671c0u, 0x466ee0u, 0x188 }, { 0x4673a0u, 0x467330u, 0x28 }, { 0x467536u, 0x467330u, 0x28 },
    { 0x46753cu, 0x467330u, 0x28 },
    /* batch 38 */
    { 0x457df9u, 0x457d60u, 0x23c }, { 0x457e2eu, 0x457d60u, 0x23c }, { 0x457e41u, 0x457d60u, 0x248 }, { 0x457e68u, 0x457d60u, 0x23c },
    { 0x457e74u, 0x457d60u, 0x248 }, { 0x457eaeu, 0x457d60u, 0x23c }, { 0x457ebbu, 0x457d60u, 0x248 }, { 0x457f20u, 0x457d60u, 0x23c },
    { 0x457fe2u, 0x457d60u, 0x23c }, { 0x458083u, 0x457d60u, 0x23c }, { 0x4580e8u, 0x457d60u, 0x24c }, { 0x4581a9u, 0x457d60u, 0x23c },
    { 0x45822eu, 0x457d60u, 0x23c }, { 0x458293u, 0x457d60u, 0x23c }, { 0x458300u, 0x457d60u, 0x23c }, { 0x458308u, 0x457d60u, 0x23c },
    /* batch 37 */
    { 0x46901bu, 0x468fd0u, 0x18 }, { 0x4690b8u, 0x468fd0u, 0x18 }, { 0x4690efu, 0x468fd0u, 0x18 }, { 0x469178u, 0x468fd0u, 0x18 },
    { 0x469182u, 0x468fd0u, 0x20 }, { 0x4691d9u, 0x468fd0u, 0x18 }, { 0x4691e3u, 0x468fd0u, 0x20 }, { 0x4691f9u, 0x468fd0u, 0x18 },
    { 0x46921fu, 0x468fd0u, 0x18 }, { 0x4693afu, 0x468fd0u, 0x18 }, { 0x4693d9u, 0x468fd0u, 0x18 }, { 0x469430u, 0x468fd0u, 0x18 },
    { 0x469455u, 0x468fd0u, 0x18 }, { 0x4694adu, 0x468fd0u, 0x18 },
    /* batch 36 */
    { 0x46b693u, 0x46b690u, 0x34 }, { 0x46b760u, 0x46b690u, 0x34 }, { 0x46b7beu, 0x46b690u, 0x44 }, { 0x46b81cu, 0x46b690u, 0x54 },
    { 0x46b87au, 0x46b690u, 0x64 }, { 0x46b8d6u, 0x46b690u, 0x34 }, { 0x46b92cu, 0x46b690u, 0x44 }, { 0x46b98au, 0x46b690u, 0x54 },
    { 0x46b9e0u, 0x46b690u, 0x64 }, { 0x46ba3cu, 0x46b690u, 0x34 }, { 0x46ba41u, 0x46b690u, 0x44 }, { 0x46ba46u, 0x46b690u, 0x44 },
    { 0x430b18u, 0x430af0u, 0x140 }, { 0x430b31u, 0x430af0u, 0x140 }, { 0x430b4au, 0x430af0u, 0x150 }, { 0x430c3cu, 0x430af0u, 0x140 },
    { 0x430c44u, 0x430af0u, 0x140 }, { 0x430c75u, 0x430af0u, 0x140 }, { 0x430cb6u, 0x430af0u, 0x140 }, { 0x430d2fu, 0x430af0u, 0x140 },
    { 0x430da0u, 0x430af0u, 0x140 }, { 0x430dcbu, 0x430af0u, 0x154 }, { 0x430dd5u, 0x430af0u, 0x140 }, { 0x430e36u, 0x430e30u, 0x120 },
    { 0x430ea3u, 0x430e30u, 0x120 }, { 0x430eabu, 0x430e30u, 0x120 }, { 0x430f18u, 0x430e30u, 0x120 }, { 0x430f20u, 0x430e30u, 0x120 },
    { 0x430f44u, 0x430e30u, 0x120 }, { 0x430f61u, 0x430e30u, 0x134 }, { 0x430f8bu, 0x430e30u, 0x120 }, { 0x430fc9u, 0x430e30u, 0x120 },
    { 0x430fe4u, 0x430e30u, 0x12c }, { 0x431011u, 0x430e30u, 0x140 }, { 0x43102cu, 0x430e30u, 0x14c }, { 0x431049u, 0x430e30u, 0x120 },
    { 0x431064u, 0x430e30u, 0x12c }, { 0x431081u, 0x430e30u, 0x140 }, { 0x431090u, 0x430e30u, 0x120 }, { 0x431100u, 0x430e30u, 0x120 },
    { 0x431105u, 0x430e30u, 0x130 }, { 0x43110au, 0x430e30u, 0x130 }, { 0x43110fu, 0x430e30u, 0x130 },
    /* batch 35 */
    { 0x459940u, 0x459790u, 0x28 }, { 0x459948u, 0x459790u, 0x28 }, { 0x458422u, 0x458320u, 0x12c }, { 0x458440u, 0x458320u, 0x13c },
    { 0x4584bcu, 0x458320u, 0x12c }, { 0x4584d9u, 0x458320u, 0x12c }, { 0x4786b2u, 0x478690u, 0x30 }, { 0x47872bu, 0x478690u, 0x30 },
    { 0x478733u, 0x478690u, 0x30 }, { 0x4787bbu, 0x478690u, 0x30 }, { 0x4787c3u, 0x478690u, 0x30 }, { 0x4788b2u, 0x478690u, 0x38 },
    { 0x4788cdu, 0x478690u, 0x30 }, { 0x4788d2u, 0x478690u, 0x30 }, { 0x468e4bu, 0x468e10u, 0xc }, { 0x468ea2u, 0x468e10u, 0xc },
    { 0x468ef4u, 0x468e10u, 0xc }, { 0x468f1au, 0x468e10u, 0xc }, { 0x468f6fu, 0x468e10u, 0xc }, { 0x468b4au, 0x468b30u, 0x8 },
    { 0x468b94u, 0x468b30u, 0x8 }, { 0x468c02u, 0x468b30u, 0x8 }, { 0x468c3bu, 0x468b30u, 0x8 }, { 0x468cadu, 0x468b30u, 0x8 },
    { 0x468cd4u, 0x468b30u, 0x8 }, { 0x468d29u, 0x468b30u, 0x8 }, { 0x468d4eu, 0x468b30u, 0x8 }, { 0x468da4u, 0x468b30u, 0x8 },
    { 0x4616f1u, 0x4616f0u, 0x4 }, { 0x4616f6u, 0x4616f0u, 0x4 }, { 0x4616fdu, 0x4616f0u, 0x4 }, { 0x461704u, 0x4616f0u, 0x8 },
    { 0x46170bu, 0x4616f0u, 0xc }, { 0x461712u, 0x4616f0u, 0x10 }, { 0x461719u, 0x4616f0u, 0x14 }, { 0x461720u, 0x4616f0u, 0x18 },
    { 0x461727u, 0x4616f0u, 0x1c }, { 0x46172eu, 0x4616f0u, 0x20 }, { 0x461735u, 0x4616f0u, 0x24 }, { 0x46173cu, 0x4616f0u, 0x28 },
    { 0x461743u, 0x4616f0u, 0x2c }, { 0x46174au, 0x4616f0u, 0x30 }, { 0x461751u, 0x4616f0u, 0x34 },
    /* batch 34 */
    { 0x466d64u, 0x466d00u, 0x28 }, { 0x466de4u, 0x466d00u, 0x34 }, { 0x466e8du, 0x466d00u, 0x34 }, { 0x466e95u, 0x466d00u, 0x34 },
    { 0x467760u, 0x4676e0u, 0x40 }, { 0x467857u, 0x4676e0u, 0x40 }, { 0x46785fu, 0x4676e0u, 0x40 },
    /* batch 33 */
    { 0x405906u, 0x4058d0u, 0x10 }, { 0x40596eu, 0x405910u, 0x10 }, { 0x4675ddu, 0x467550u, 0x14 }, { 0x46760cu, 0x467550u, 0x14 },
    { 0x467664u, 0x467550u, 0xc }, { 0x4676c5u, 0x467550u, 0xc }, { 0x40a7deu, 0x40a750u, 0x10c },
    /* batch 32 */
    { 0x406124u, 0x4060d0u, 0x0 }, { 0x406422u, 0x4063d0u, 0x4 }, { 0x406480u, 0x4063d0u, 0x4 }, { 0x406920u, 0x4068d0u, 0x100 },
    { 0x406936u, 0x4068d0u, 0x100 }, { 0x406944u, 0x4068d0u, 0x10c }, { 0x430890u, 0x4307f0u, 0x24 }, { 0x430895u, 0x4307f0u, 0x34 },
    { 0x430df2u, 0x430df0u, 0x0 }, { 0x430dfau, 0x430df0u, 0x0 }, { 0x44683bu, 0x4467c0u, 0x14 }, { 0x446850u, 0x4467c0u, 0x30 },
    { 0x446865u, 0x4467c0u, 0x4c }, { 0x4473d5u, 0x4473a0u, 0x8 }, { 0x459963u, 0x459960u, 0x20 }, { 0x459975u, 0x459960u, 0x20 },
    { 0x459a7bu, 0x459960u, 0x20 }, { 0x459a83u, 0x459960u, 0x20 }, { 0x464f20u, 0x464ec0u, 0x8 }, { 0x464f25u, 0x464ec0u, 0x8 },
    { 0x477461u, 0x477430u, 0x18 }, { 0x4774b6u, 0x477430u, 0x18 }, { 0x47751du, 0x477510u, 0x0 }, { 0x479afau, 0x479a40u, 0x28 },
    { 0x479affu, 0x479a40u, 0x38 }, { 0x479b22u, 0x479a40u, 0x38 }, { 0x479b3cu, 0x479a40u, 0x4c }, { 0x479b46u, 0x479a40u, 0x28 },
    { 0x47e045u, 0x47e040u, 0x2c }, { 0x47e0abu, 0x47e040u, 0x2c }, { 0x47e0b3u, 0x47e040u, 0x2c }, { 0x47e0efu, 0x47e040u, 0x2c },
    { 0x47e110u, 0x47e040u, 0x2c }, { 0x47e115u, 0x47e040u, 0x2c },
    /* batch 31 */
    { 0x446be1u, 0x446bd0u, 0x0 }, { 0x44ad49u, 0x44ad00u, 0x18 }, { 0x44ad6eu, 0x44ad00u, 0x18 }, { 0x44b00au, 0x44afc0u, 0x18 },
    { 0x451ce0u, 0x451c50u, 0x20 }, { 0x451d75u, 0x451c50u, 0x20 }, { 0x44b130u, 0x44b0f0u, 0x1c }, { 0x44b32cu, 0x44b2b0u, 0x1c },
    { 0x44bfe6u, 0x44bf60u, 0x0 }, { 0x44c688u, 0x44c5d0u, 0x1c }, { 0x44c6b0u, 0x44c5d0u, 0x1c }, { 0x44c73fu, 0x44c5d0u, 0x1c },
    { 0x44caa8u, 0x44c9f0u, 0x1c }, { 0x44cad0u, 0x44c9f0u, 0x1c }, { 0x44cb62u, 0x44c9f0u, 0x1c }, { 0x44ce2eu, 0x44cd60u, 0x1c },
    { 0x44ce53u, 0x44cd60u, 0x1c }, { 0x44d1aeu, 0x44d100u, 0x1c }, { 0x44d1d6u, 0x44d100u, 0x1c }, { 0x44d268u, 0x44d100u, 0x1c },
    { 0x44d52fu, 0x44d450u, 0x18 },
    /* batch 30 */
    { 0x452208u, 0x452150u, 0x1c }, { 0x452297u, 0x452150u, 0x1c }, { 0x4522bdu, 0x452150u, 0x18 }, { 0x452674u, 0x4525b0u, 0x1c },
    { 0x452700u, 0x4525b0u, 0x1c }, { 0x452729u, 0x4525b0u, 0x18 }, { 0x452a3du, 0x452980u, 0x20 }, { 0x452a80u, 0x452980u, 0x2c },
    { 0x452b44u, 0x452980u, 0x18 }, { 0x452b94u, 0x452980u, 0x20 }, { 0x453056u, 0x452e60u, 0xb0 }, { 0x4530a6u, 0x452e60u, 0xb0 },
    { 0x45313fu, 0x452e60u, 0xac }, { 0x45316au, 0x452e60u, 0xac }, { 0x453414u, 0x453350u, 0x1c }, { 0x4534a3u, 0x453350u, 0x1c },
    { 0x4534c9u, 0x453350u, 0x18 }, { 0x45382du, 0x453710u, 0x18 }, { 0x4543bbu, 0x4542d0u, 0x24 }, { 0x454470u, 0x4542d0u, 0x24 },
    { 0x4548b4u, 0x4547f0u, 0x1c }, { 0x45494au, 0x4547f0u, 0x1c }, { 0x454973u, 0x4547f0u, 0x18 }, { 0x454c6bu, 0x454ba0u, 0x24 },
    { 0x454c82u, 0x454ba0u, 0x34 }, { 0x454cc7u, 0x454ba0u, 0x44 }, { 0x454d94u, 0x454ba0u, 0x24 }, { 0x455630u, 0x455540u, 0x20 },
    { 0x455e35u, 0x455d40u, 0x20 }, { 0x455e78u, 0x455d40u, 0x2c }, { 0x455e90u, 0x455d40u, 0x3c }, { 0x455ea2u, 0x455d40u, 0x4c },
    { 0x455ebdu, 0x455d40u, 0x5c }, { 0x455ed6u, 0x455d40u, 0x20 }, { 0x455ee9u, 0x455d40u, 0x30 },
    /* batch 29 */
    { 0x447e11u, 0x447db0u, 0x1c }, { 0x447e58u, 0x447db0u, 0x2c }, { 0x447e95u, 0x447db0u, 0x3c }, { 0x449376u, 0x449340u, 0x1c },
    { 0x4493d5u, 0x449340u, 0x1c }, { 0x449409u, 0x449340u, 0x1c }, { 0x44949bu, 0x449340u, 0x1c }, { 0x449ab8u, 0x449a00u, 0x20 },
    { 0x449addu, 0x449a00u, 0x20 }, { 0x449b68u, 0x449a00u, 0x20 }, { 0x449ec0u, 0x449e10u, 0x1c }, { 0x449ed8u, 0x449e10u, 0x2c },
    { 0x449f1eu, 0x449e10u, 0x3c }, { 0x449f46u, 0x449e10u, 0x1c }, { 0x44a371u, 0x44a2c0u, 0x1c }, { 0x44a396u, 0x44a2c0u, 0x1c },
    { 0x44a425u, 0x44a2c0u, 0x1c }, { 0x44a6deu, 0x44a630u, 0x1c }, { 0x44a703u, 0x44a630u, 0x1c }, { 0x44a792u, 0x44a630u, 0x1c },
    { 0x44aa4eu, 0x44a9a0u, 0x1c }, { 0x44aa79u, 0x44a9a0u, 0x1c }, { 0x44ab08u, 0x44a9a0u, 0x1c }, { 0x447564u, 0x4474d0u, 0x20 },
    { 0x4475c6u, 0x4474d0u, 0x1c }, { 0x4475e7u, 0x4474d0u, 0x1c }, { 0x44ec58u, 0x44eb60u, 0x1c }, { 0x44ecedu, 0x44eb60u, 0x1c },
    { 0x44ed15u, 0x44eb60u, 0x1c }, { 0x44f0dau, 0x44f020u, 0x1c }, { 0x44f16cu, 0x44f020u, 0x1c }, { 0x44f198u, 0x44f020u, 0x18 },
    { 0x44f533u, 0x44f460u, 0x20 }, { 0x44f5c6u, 0x44f460u, 0x20 }, { 0x44f5eeu, 0x44f460u, 0x20 }, { 0x44fa90u, 0x44f9c0u, 0x1c },
    { 0x44faa8u, 0x44f9c0u, 0x2c }, { 0x44faeeu, 0x44f9c0u, 0x3c }, { 0x44fb13u, 0x44f9c0u, 0x1c }, { 0x4500cfu, 0x450020u, 0x20 },
    { 0x45016bu, 0x450020u, 0x1c }, { 0x450190u, 0x450020u, 0x1c }, { 0x44e056u, 0x44df40u, 0x20 }, { 0x450524u, 0x450460u, 0x1c },
    { 0x4505b0u, 0x450460u, 0x1c }, { 0x4505d9u, 0x450460u, 0x18 }, { 0x450930u, 0x450870u, 0x24 }, { 0x450973u, 0x450870u, 0x30 },
    { 0x450a40u, 0x450870u, 0x20 }, { 0x450deeu, 0x450d20u, 0x1c }, { 0x450e80u, 0x450d20u, 0x1c }, { 0x450eafu, 0x450d20u, 0x18 },
    { 0x45121bu, 0x451160u, 0x20 }, { 0x4512b7u, 0x451160u, 0x1c }, { 0x4512dfu, 0x451160u, 0x1c }, { 0x45183fu, 0x451780u, 0x20 },
    { 0x45188cu, 0x451780u, 0x2c }, { 0x451958u, 0x451780u, 0x18 }, { 0x44e7a9u, 0x44e700u, 0x18 }, { 0x456717u, 0x4566d0u, 0x1c },
    { 0x45672fu, 0x4566d0u, 0x2c }, { 0x456745u, 0x4566d0u, 0x3c }, { 0x45675bu, 0x4566d0u, 0x4c }, { 0x4567c7u, 0x4566d0u, 0x1c },
    /* batch 28 */
    { 0x458dacu, 0x458cb0u, 0x20 }, { 0x458db1u, 0x458cb0u, 0x30 }, { 0x458e10u, 0x458cb0u, 0x30 }, { 0x40ae06u, 0x40ade0u, 0x40 },
    { 0x40b072u, 0x40ade0u, 0x40 }, { 0x40b20bu, 0x40b0d0u, 0x38 }, { 0x40b213u, 0x40b0d0u, 0x38 }, { 0x40b221u, 0x40b0d0u, 0x38 },
    { 0x40b279u, 0x40b0d0u, 0x38 }, { 0x40b2cbu, 0x40b0d0u, 0x38 }, { 0x40b388u, 0x40b0d0u, 0x38 }, { 0x40b390u, 0x40b0d0u, 0x38 },
    { 0x40a967u, 0x40a800u, 0x3c }, { 0x40aa3au, 0x40a800u, 0x3c }, { 0x40aa42u, 0x40a800u, 0x3c }, { 0x40aa76u, 0x40a800u, 0x48 },
    { 0x40abc7u, 0x40a800u, 0x48 }, { 0x40abecu, 0x40a800u, 0x48 }, { 0x40ad75u, 0x40a800u, 0x48 }, { 0x40adaeu, 0x40a800u, 0x48 },
    { 0x41b2a6u, 0x41b280u, 0x134 }, { 0x41b343u, 0x41b280u, 0x134 }, { 0x41b34eu, 0x41b280u, 0x140 }, { 0x41b401u, 0x41b280u, 0x140 },
    { 0x41b409u, 0x41b280u, 0x140 }, { 0x41b4f9u, 0x41b280u, 0x140 }, { 0x41b501u, 0x41b280u, 0x140 }, { 0x41b5d0u, 0x41b280u, 0x140 },
    { 0x41b5d8u, 0x41b280u, 0x140 }, { 0x41b694u, 0x41b280u, 0x140 }, { 0x41b69cu, 0x41b280u, 0x140 }, { 0x41b6d5u, 0x41b280u, 0x140 },
    { 0x41b6e3u, 0x41b280u, 0x14c }, { 0x41b6fau, 0x41b280u, 0x134 }, { 0x41b6ffu, 0x41b280u, 0x134 }, { 0x45f659u, 0x45f650u, 0x10c },
    { 0x45f65eu, 0x45f650u, 0x10c }, { 0x45f6afu, 0x45f650u, 0x10c }, { 0x45f6cau, 0x45f650u, 0x120 }, { 0x45f6e2u, 0x45f650u, 0x134 },
    { 0x45f6fau, 0x45f650u, 0x148 }, { 0x45f719u, 0x45f650u, 0x10c }, { 0x45f72du, 0x45f650u, 0x118 }, { 0x45f743u, 0x45f650u, 0x12c },
    { 0x45f773u, 0x45f650u, 0x10c }, { 0x45f78eu, 0x45f650u, 0x120 }, { 0x45f7a9u, 0x45f650u, 0x134 }, { 0x45f7c4u, 0x45f650u, 0x148 },
    { 0x45f7e2u, 0x45f650u, 0x10c }, { 0x45f7fdu, 0x45f650u, 0x120 }, { 0x45f818u, 0x45f650u, 0x134 }, { 0x45f833u, 0x45f650u, 0x148 },
    { 0x45f851u, 0x45f650u, 0x10c }, { 0x45f86cu, 0x45f650u, 0x120 }, { 0x45f887u, 0x45f650u, 0x134 }, { 0x45f8a2u, 0x45f650u, 0x148 },
    { 0x45f8c0u, 0x45f650u, 0x10c }, { 0x45f8dbu, 0x45f650u, 0x120 }, { 0x45f8f8u, 0x45f650u, 0x10c }, { 0x45f90fu, 0x45f650u, 0x118 },
    /* batch 27 */
    { 0x42a276u, 0x42a210u, 0x88 }, { 0x42a2b4u, 0x42a210u, 0x88 }, { 0x42a309u, 0x42a210u, 0x88 }, { 0x42a342u, 0x42a210u, 0x88 },
    { 0x42a369u, 0x42a210u, 0x88 }, { 0x42a392u, 0x42a210u, 0x88 }, { 0x42a6afu, 0x42a210u, 0x88 }, { 0x42a6fau, 0x42a210u, 0x88 },
    { 0x42a712u, 0x42a210u, 0x88 }, { 0x46fa29u, 0x46f950u, 0xc }, { 0x46fa80u, 0x46f950u, 0x14 }, { 0x46faaeu, 0x46f950u, 0x18 },
    { 0x46fad2u, 0x46f950u, 0x34 }, { 0x46e55bu, 0x46e510u, 0x4 },
    { 0x429f22u, 0x429e80u, 0x20 }, { 0x42a01bu, 0x429e80u, 0x20 }, { 0x42a15cu, 0x429e80u, 0x20 },
    { 0x45f9c2u, 0x45f9c0u, 0x0 }, { 0x45fef2u, 0x45fef0u, 0x0 }, { 0x45abf0u, 0x45abf0u, 0x0 }, { 0x478905u, 0x4788e0u, 0xc },
    { 0x4413d2u, 0x4413c0u, 0x0 }, { 0x441410u, 0x4413c0u, 0x0 }, { 0x441430u, 0x4413c0u, 0x0 }, { 0x4012c8u, 0x401290u, 0x0 },
    { 0x45abf5u, 0x45abf0u, -4 },
    /* batch 26 */
    { 0x47c674u, 0x47c650u, 0x14 }, { 0x47c686u, 0x47c650u, 0x14 }, { 0x47c68bu, 0x47c650u, 0x14 }, { 0x47c69fu, 0x47c650u, 0x14 },
    { 0x47c712u, 0x47c650u, 0x14 }, { 0x47c781u, 0x47c650u, 0x14 }, { 0x47c7a0u, 0x47c650u, 0x14 }, { 0x47c7a5u, 0x47c650u, 0x14 },
    { 0x47c7adu, 0x47c650u, 0x14 }, { 0x47c7b5u, 0x47c650u, 0x14 }, { 0x47c896u, 0x47c650u, 0x14 }, { 0x47c8bau, 0x47c650u, 0x14 },
    { 0x47c916u, 0x47c650u, 0x14 }, { 0x47c91cu, 0x47c650u, 0x18 }, { 0x47c923u, 0x47c650u, 0x1c }, { 0x47c92du, 0x47c650u, 0x20 },
    { 0x47c93cu, 0x47c650u, 0x14 }, { 0x47c96au, 0x47c650u, 0x14 }, { 0x47c97cu, 0x47c650u, 0x14 }, { 0x47c9c2u, 0x47c650u, 0x14 },
    { 0x47c9f7u, 0x47c650u, 0x14 }, { 0x47ca11u, 0x47c650u, 0x14 }, { 0x47ca3eu, 0x47c650u, 0x14 }, { 0x47ca69u, 0x47c650u, 0x14 },
    { 0x47ca70u, 0x47c650u, 0x18 }, { 0x47ca7fu, 0x47c650u, 0x14 }, { 0x47cacfu, 0x47c650u, 0x14 }, { 0x47cb0cu, 0x47c650u, 0x14 },
    { 0x47cb48u, 0x47c650u, 0x14 }, { 0x47cb68u, 0x47c650u, 0x14 }, { 0x47cb8cu, 0x47c650u, 0x14 }, { 0x47cba3u, 0x47c650u, 0x14 },
    { 0x47cbaau, 0x47c650u, 0x18 }, { 0x47cc22u, 0x47c650u, 0x14 }, { 0x47cc4bu, 0x47c650u, 0x14 }, { 0x47cc55u, 0x47c650u, 0x1c },
    { 0x47cc67u, 0x47c650u, 0x14 }, { 0x47ccedu, 0x47c650u, 0x14 }, { 0x47cd11u, 0x47c650u, 0x14 }, { 0x47cd40u, 0x47c650u, 0x14 },
    { 0x47cd64u, 0x47c650u, 0x14 }, { 0x47cda5u, 0x47c650u, 0x14 }, { 0x47cdcfu, 0x47c650u, 0x14 }, { 0x47cdfcu, 0x47c650u, 0x14 },
    { 0x47ce29u, 0x47c650u, 0x14 }, { 0x47ce75u, 0x47c650u, 0x14 }, { 0x47ce9fu, 0x47c650u, 0x14 }, { 0x47cecdu, 0x47c650u, 0x14 },
    { 0x47cefbu, 0x47c650u, 0x14 }, { 0x47cf23u, 0x47c650u, 0x14 }, { 0x47cf63u, 0x47c650u, 0x14 }, { 0x47cf95u, 0x47c650u, 0x14 },
    { 0x47cfbeu, 0x47c650u, 0x14 }, { 0x47cfdfu, 0x47c650u, 0x14 }, { 0x47d00eu, 0x47c650u, 0x14 }, { 0x47d040u, 0x47c650u, 0x14 },
    { 0x47d06cu, 0x47c650u, 0x14 }, { 0x47d096u, 0x47c650u, 0x14 }, { 0x47d118u, 0x47c650u, 0x14 }, { 0x47d131u, 0x47c650u, 0x14 },
    { 0x47d14cu, 0x47c650u, 0x18 }, { 0x47d17eu, 0x47c650u, 0x14 }, { 0x47d1deu, 0x47c650u, 0x14 }, { 0x47d217u, 0x47c650u, 0x14 },
    { 0x47d25cu, 0x47c650u, 0x14 }, { 0x47d295u, 0x47c650u, 0x14 }, { 0x47d2aeu, 0x47c650u, 0x14 }, { 0x47d2d0u, 0x47c650u, 0x14 },
    { 0x45a182u, 0x45a180u, 0x8 }, { 0x45a3c8u, 0x45a180u, 0xc }, { 0x45a3d1u, 0x45a180u, 0xc }, { 0x45a3d6u, 0x45a180u, 0xc },
    { 0x45a3e0u, 0x45a180u, 0xc }, { 0x45a4a5u, 0x45a180u, 0xc }, { 0x45a4acu, 0x45a180u, 0xc }, { 0x45a4b1u, 0x45a180u, 0xc },
    { 0x45a4beu, 0x45a180u, 0xc }, { 0x45a4c3u, 0x45a180u, 0xc }, { 0x45a4d2u, 0x45a180u, 0xc }, { 0x45a4d9u, 0x45a180u, 0xc },
    { 0x45a4deu, 0x45a180u, 0xc }, { 0x45a4ebu, 0x45a180u, 0xc }, { 0x45a4f0u, 0x45a180u, 0xc }, { 0x45a4ffu, 0x45a180u, 0xc },
    { 0x45a506u, 0x45a180u, 0xc }, { 0x45a50bu, 0x45a180u, 0xc }, { 0x45a518u, 0x45a180u, 0xc }, { 0x45a51du, 0x45a180u, 0xc },
    { 0x45a526u, 0x45a180u, 0xc }, { 0x45a55au, 0x45a180u, 0xc }, { 0x45a56cu, 0x45a180u, 0xc }, { 0x45a573u, 0x45a180u, 0xc },
    { 0x45a578u, 0x45a180u, 0xc }, { 0x45a585u, 0x45a180u, 0xc }, { 0x45a58au, 0x45a180u, 0xc }, { 0x45a599u, 0x45a180u, 0xc },
    { 0x45a5a2u, 0x45a180u, 0xc }, { 0x45a5a9u, 0x45a180u, 0xc }, { 0x45a5aeu, 0x45a180u, 0xc }, { 0x45a5bbu, 0x45a180u, 0xc },
    { 0x45a5c0u, 0x45a180u, 0xc }, { 0x45a5cau, 0x45a180u, 0xc }, { 0x45a5d1u, 0x45a180u, 0xc }, { 0x45a5d6u, 0x45a180u, 0xc },
    { 0x45a5e7u, 0x45a180u, 0xc }, { 0x45a5ecu, 0x45a180u, 0xc }, { 0x45a5f6u, 0x45a180u, 0xc }, { 0x45a600u, 0x45a180u, 0xc },
    { 0x45a60au, 0x45a180u, 0xc }, { 0x45a61cu, 0x45a180u, 0xc }, { 0x45a625u, 0x45a180u, 0xc }, { 0x45a62au, 0x45a180u, 0xc },
    { 0x45a634u, 0x45a180u, 0xc }, { 0x45a63eu, 0x45a180u, 0xc }, { 0x45a648u, 0x45a180u, 0xc }, { 0x45a64du, 0x45a180u, 0xc },
    { 0x45a652u, 0x45a180u, 0xc }, { 0x45a65fu, 0x45a180u, 0xc }, { 0x45a67eu, 0x45a180u, 0xc }, { 0x45a68bu, 0x45a180u, 0xc },
    { 0x45a6eeu, 0x45a180u, 0xc }, { 0x45a711u, 0x45a180u, 0xc }, { 0x45a716u, 0x45a180u, 0xc }, { 0x45a71bu, 0x45a180u, 0xc },
    { 0x45a731u, 0x45a180u, 0xc }, { 0x45a743u, 0x45a180u, 0xc }, { 0x45a74au, 0x45a180u, 0xc }, { 0x45a751u, 0x45a180u, 0xc },
    { 0x45a758u, 0x45a180u, 0xc }, { 0x45a75fu, 0x45a180u, 0xc }, { 0x45a766u, 0x45a180u, 0xc }, { 0x45a76du, 0x45a180u, 0xc },
    { 0x45a772u, 0x45a180u, 0xc }, { 0x45a779u, 0x45a180u, 0xc }, { 0x45a780u, 0x45a180u, 0xc }, { 0x45a787u, 0x45a180u, 0xc },
    { 0x45a78eu, 0x45a180u, 0xc }, { 0x45a79bu, 0x45a180u, 0xc }, { 0x45a7a8u, 0x45a180u, 0xc }, { 0x45a7b5u, 0x45a180u, 0xc },
    /* batch 25 */
    { 0x424178u, 0x423ff0u, 0x124 }, { 0x424194u, 0x423ff0u, 0x124 }, { 0x4241a2u, 0x423ff0u, 0x134 }, { 0x4241aau, 0x423ff0u, 0x124 },
    { 0x424377u, 0x423ff0u, 0x124 }, { 0x4243b3u, 0x423ff0u, 0x124 }, { 0x424419u, 0x423ff0u, 0x124 }, { 0x424474u, 0x423ff0u, 0x124 },
    { 0x42448au, 0x423ff0u, 0x124 }, { 0x424494u, 0x423ff0u, 0x134 }, { 0x42449bu, 0x423ff0u, 0x138 }, { 0x4244e4u, 0x423ff0u, 0x124 },
    { 0x424515u, 0x423ff0u, 0x124 }, { 0x42453au, 0x423ff0u, 0x140 }, { 0x42454au, 0x423ff0u, 0x15c }, { 0x424557u, 0x423ff0u, 0x124 },
    { 0x42455eu, 0x423ff0u, 0x128 }, { 0x4245cdu, 0x423ff0u, 0x124 }, { 0x424623u, 0x423ff0u, 0x128 }, { 0x4246a5u, 0x423ff0u, 0x124 },
    { 0x4246bau, 0x423ff0u, 0x124 }, { 0x424721u, 0x423ff0u, 0x124 }, { 0x42472bu, 0x423ff0u, 0x130 }, { 0x4247c7u, 0x423ff0u, 0x124 },
    { 0x423b55u, 0x423800u, 0x30 }, { 0x423b5fu, 0x423800u, 0x3c }, { 0x423c68u, 0x423800u, 0x30 }, { 0x423dc9u, 0x423800u, 0x30 },
    { 0x423f56u, 0x423800u, 0x30 },
    { 0x4219f4u, 0x4217e0u, 0x138 }, { 0x421a15u, 0x4217e0u, 0x138 }, { 0x421a36u, 0x4217e0u, 0x138 }, { 0x421a5bu, 0x4217e0u, 0x138 },
    { 0x421a7cu, 0x4217e0u, 0x138 }, { 0x421aa7u, 0x4217e0u, 0x138 }, { 0x421b24u, 0x4217e0u, 0x138 }, { 0x421c10u, 0x4217e0u, 0x138 },
    { 0x421edcu, 0x4217e0u, 0x138 }, { 0x421ee3u, 0x4217e0u, 0x13c }, { 0x421eecu, 0x4217e0u, 0x140 }, { 0x421f10u, 0x4217e0u, 0x14c },
    { 0x421f34u, 0x4217e0u, 0x168 }, { 0x421ffau, 0x4217e0u, 0x138 }, { 0x422061u, 0x4217e0u, 0x138 }, { 0x422188u, 0x4217e0u, 0x138 },
    { 0x4221b2u, 0x4217e0u, 0x138 }, { 0x422208u, 0x4217e0u, 0x138 }, { 0x42225fu, 0x4217e0u, 0x138 }, { 0x4222d3u, 0x4217e0u, 0x138 },
    { 0x4222e9u, 0x4217e0u, 0x138 }, { 0x4223b5u, 0x4217e0u, 0x138 }, { 0x4227bau, 0x4217e0u, 0x138 }, { 0x4227f5u, 0x4217e0u, 0x138 },
    { 0x4228acu, 0x4217e0u, 0x138 }, { 0x422987u, 0x4217e0u, 0x138 }, { 0x422a98u, 0x4217e0u, 0x138 }, { 0x422aa6u, 0x4217e0u, 0x144 },
    { 0x422abcu, 0x4217e0u, 0x150 }, { 0x422acau, 0x4217e0u, 0x15c },
    /* batch 24 */
    { 0x421156u, 0x421040u, 0x114 }, { 0x4212b6u, 0x421040u, 0x114 }, { 0x42130du, 0x421040u, 0x114 }, { 0x421317u, 0x421040u, 0x120 },
    { 0x4213b1u, 0x421040u, 0x114 }, { 0x4213fcu, 0x421040u, 0x114 }, { 0x421439u, 0x421040u, 0x114 }, { 0x4215cbu, 0x421040u, 0x114 },
    { 0x4215d9u, 0x421040u, 0x120 }, { 0x421608u, 0x421040u, 0x114 }, { 0x421616u, 0x421040u, 0x120 }, { 0x421669u, 0x421040u, 0x114 },
    { 0x42167bu, 0x421040u, 0x114 },
    { 0x4279c5u, 0x4278c0u, 0x130 }, { 0x427b6bu, 0x4278c0u, 0x130 }, { 0x427ce3u, 0x4278c0u, 0x130 }, { 0x427d06u, 0x4278c0u, 0x134 },
    { 0x427d2au, 0x4278c0u, 0x150 }, { 0x427db8u, 0x4278c0u, 0x130 }, { 0x427e2bu, 0x4278c0u, 0x130 }, { 0x427ebeu, 0x4278c0u, 0x130 },
    { 0x427f49u, 0x4278c0u, 0x130 }, { 0x427f53u, 0x4278c0u, 0x13c }, { 0x428097u, 0x4278c0u, 0x130 }, { 0x4280a0u, 0x4278c0u, 0x134 },
    { 0x4280b6u, 0x4278c0u, 0x130 }, { 0x4280bfu, 0x4278c0u, 0x134 }, { 0x4281ceu, 0x4278c0u, 0x130 }, { 0x4281e4u, 0x4278c0u, 0x130 },
    { 0x42832au, 0x4278c0u, 0x130 }, { 0x428338u, 0x4278c0u, 0x140 }, { 0x4285ceu, 0x4278c0u, 0x124 }, { 0x4285dcu, 0x4278c0u, 0x134 },
    { 0x4285f7u, 0x4278c0u, 0x124 }, { 0x428605u, 0x4278c0u, 0x134 }, { 0x428620u, 0x4278c0u, 0x124 }, { 0x42862eu, 0x4278c0u, 0x134 },
    { 0x422fbau, 0x422db0u, 0x18 }, { 0x4230cbu, 0x422db0u, 0x18 }, { 0x4230f5u, 0x422db0u, 0x18 }, { 0x423117u, 0x422db0u, 0x18 },
    { 0x423121u, 0x422db0u, 0x1c }, { 0x423136u, 0x422db0u, 0x18 }, { 0x423146u, 0x422db0u, 0x1c }, { 0x42315au, 0x422db0u, 0x18 },
    { 0x423253u, 0x422db0u, 0x18 }, { 0x42327au, 0x422db0u, 0x18 }, { 0x423284u, 0x422db0u, 0x24 }, { 0x4232b2u, 0x422db0u, 0x18 },
    { 0x4232c1u, 0x422db0u, 0x18 }, { 0x4232cau, 0x422db0u, 0x1c }, { 0x4233b3u, 0x422db0u, 0x18 }, { 0x4233c9u, 0x422db0u, 0x18 },
    { 0x423444u, 0x422db0u, 0x18 }, { 0x4234c5u, 0x422db0u, 0x18 }, { 0x42358du, 0x422db0u, 0x18 },
    /* batch 23 */
    { 0x425133u, 0x424c00u, 0x12c }, { 0x425251u, 0x424c00u, 0x12c }, { 0x42525bu, 0x424c00u, 0x13c }, { 0x4252eau, 0x424c00u, 0x12c },
    { 0x4253a5u, 0x424c00u, 0x12c }, { 0x4253d4u, 0x424c00u, 0x12c }, { 0x42540fu, 0x424c00u, 0x12c }, { 0x425421u, 0x424c00u, 0x12c },
    { 0x4254d0u, 0x424c00u, 0x12c }, { 0x425506u, 0x424c00u, 0x12c }, { 0x425510u, 0x424c00u, 0x148 }, { 0x425520u, 0x424c00u, 0x14c },
    { 0x425636u, 0x424c00u, 0x12c }, { 0x425640u, 0x424c00u, 0x13c }, { 0x4256f9u, 0x424c00u, 0x12c }, { 0x42577fu, 0x424c00u, 0x12c },
    { 0x4258b7u, 0x424c00u, 0x124 }, { 0x4258d0u, 0x424c00u, 0x124 }, { 0x4258deu, 0x424c00u, 0x130 }, { 0x41d465u, 0x41d2e0u, 0x24 },
    { 0x41d59eu, 0x41d2e0u, 0x24 }, { 0x41d60du, 0x41d2e0u, 0x24 }, { 0x41d6aeu, 0x41d2e0u, 0x24 }, { 0x41d72au, 0x41d2e0u, 0x24 },
    { 0x41d78eu, 0x41d2e0u, 0x24 }, { 0x41d856u, 0x41d2e0u, 0x24 }, { 0x41d918u, 0x41d2e0u, 0x24 }, { 0x41d934u, 0x41d2e0u, 0x24 },
    { 0x41d93eu, 0x41d2e0u, 0x34 }, { 0x41d945u, 0x41d2e0u, 0x38 }, { 0x41d9d6u, 0x41d2e0u, 0x24 }, { 0x41da7bu, 0x41d2e0u, 0x24 },
    { 0x41da94u, 0x41d2e0u, 0x24 }, { 0x41daa4u, 0x41d2e0u, 0x30 }, { 0x41daaeu, 0x41d2e0u, 0x40 }, { 0x41dab5u, 0x41d2e0u, 0x44 },
    { 0x41dad8u, 0x41d2e0u, 0x48 }, { 0x41daffu, 0x41d2e0u, 0x24 }, { 0x41db22u, 0x41d2e0u, 0x40 }, { 0x41db51u, 0x41d2e0u, 0x24 },
    /* batch 22 */
    { 0x42d22au, 0x42d220u, 0xa0 }, { 0x42d463u, 0x42d220u, 0xa0 }, { 0x42d4d2u, 0x42d220u, 0xa0 }, { 0x42d542u, 0x42d220u, 0xa0 },
    { 0x42d5abu, 0x42d220u, 0xa0 }, { 0x42d5c2u, 0x42d220u, 0xa0 }, { 0x42d665u, 0x42d220u, 0xa0 }, { 0x42d671u, 0x42d220u, 0xa0 },
    { 0x42d684u, 0x42d220u, 0xa0 }, { 0x42d738u, 0x42d220u, 0xa0 }, { 0x42d797u, 0x42d220u, 0xa0 }, { 0x42d7a1u, 0x42d220u, 0xb0 },
    { 0x42d7a8u, 0x42d220u, 0xb4 }, { 0x42d8edu, 0x42d220u, 0xa0 }, { 0x42d90du, 0x42d220u, 0xbc }, { 0x42d95du, 0x42d220u, 0xa0 },
    { 0x42d9eeu, 0x42d220u, 0xa0 }, { 0x42da9cu, 0x42d220u, 0xa0 }, { 0x42dafbu, 0x42d220u, 0xa0 }, { 0x42db05u, 0x42d220u, 0xb0 },
    { 0x42db0cu, 0x42d220u, 0xb4 }, { 0x42decbu, 0x42d220u, 0xa0 }, { 0x42df41u, 0x42d220u, 0xa0 }, { 0x422c8bu, 0x422b00u, 0x20 },
    { 0x422d2au, 0x422b00u, 0x20 }, { 0x422d6eu, 0x422b00u, 0x20 },
    /* batch 21 */
    { 0x446e6cu, 0x446e40u, 0x8 }, { 0x446e8cu, 0x446e40u, 0x8 }, { 0x446ea7u, 0x446e40u, 0xc }, { 0x447007u, 0x446ff0u, 0xc },
    { 0x447119u, 0x446ff0u, 0x10 }, { 0x4471aau, 0x446ff0u, 0x10 }, { 0x447367u, 0x446ff0u, 0xc }, { 0x447389u, 0x446ff0u, 0xc },
    { 0x4556c3u, 0x4556b0u, 0x8 }, { 0x4556dau, 0x4556b0u, 0x8 }, { 0x4556f0u, 0x4556b0u, 0xc }, { 0x455714u, 0x4556b0u, 0x8 },
    { 0x455754u, 0x4556b0u, 0x8 }, { 0x455781u, 0x4556b0u, 0x18 }, { 0x447c4eu, 0x447bd0u, 0x8 }, { 0x447cadu, 0x447bd0u, 0x8 },
    { 0x447d04u, 0x447bd0u, 0x8 }, { 0x447d4eu, 0x447bd0u, 0x8 }, { 0x46e7c6u, 0x46e770u, 0x4 }, { 0x46e7ccu, 0x46e770u, 0x8 },
    { 0x46e7f4u, 0x46e770u, 0x4 }, { 0x46e818u, 0x46e770u, 0x18 }, { 0x46e83cu, 0x46e770u, 0x34 }, { 0x46e853u, 0x46e770u, 0x4 },
    { 0x46e859u, 0x46e770u, 0x8 }, { 0x46e86fu, 0x46e770u, 0x4 }, { 0x46e879u, 0x46e770u, 0xc }, { 0x46e89du, 0x46e770u, 0x10 },
    { 0x46e8c1u, 0x46e770u, 0x2c }, { 0x46e8d8u, 0x46e770u, 0x4 }, { 0x46e8deu, 0x46e770u, 0x8 }, { 0x46e91eu, 0x46e770u, 0x4 },
    { 0x46e927u, 0x46e770u, 0x4 }, { 0x46e92du, 0x46e770u, 0x8 }, { 0x46e942u, 0x46e770u, 0x4 }, { 0x46e9afu, 0x46e770u, 0x4 },
    { 0x46e9b9u, 0x46e770u, 0x18 }, { 0x4406dbu, 0x4406b0u, -4 }, { 0x4406e0u, 0x4406b0u, -4 }, { 0x4406e5u, 0x4406b0u, -4 },
    { 0x4406eau, 0x4406b0u, -4 }, { 0x4406efu, 0x4406b0u, -4 }, { 0x4406f9u, 0x4406b0u, -4 }, { 0x4406feu, 0x4406b0u, -4 },
    { 0x440703u, 0x4406b0u, -4 }, { 0x440708u, 0x4406b0u, -4 }, { 0x44072bu, 0x4406b0u, -4 }, { 0x440730u, 0x4406b0u, -4 },
    { 0x440735u, 0x4406b0u, -4 }, { 0x44073au, 0x4406b0u, -4 }, { 0x44073fu, 0x4406b0u, -4 }, { 0x440744u, 0x4406b0u, -4 },
    { 0x440749u, 0x4406b0u, -4 }, { 0x44074eu, 0x4406b0u, -4 }, { 0x440753u, 0x4406b0u, -4 }, { 0x440758u, 0x4406b0u, -4 },
    { 0x44075du, 0x4406b0u, -4 }, { 0x440762u, 0x4406b0u, -4 }, { 0x440767u, 0x4406b0u, -4 }, { 0x44076cu, 0x4406b0u, -4 },
    { 0x440771u, 0x4406b0u, -4 }, { 0x440776u, 0x4406b0u, -4 }, { 0x44077bu, 0x4406b0u, -4 }, { 0x440780u, 0x4406b0u, -4 },
    { 0x440785u, 0x4406b0u, -4 }, { 0x44078au, 0x4406b0u, -4 }, { 0x44078fu, 0x4406b0u, -4 }, { 0x440794u, 0x4406b0u, -4 },
    { 0x440799u, 0x4406b0u, -4 }, { 0x44079eu, 0x4406b0u, -4 }, { 0x4407a3u, 0x4406b0u, -4 }, { 0x4407a8u, 0x4406b0u, -4 },
    { 0x4407adu, 0x4406b0u, -4 }, { 0x4407b2u, 0x4406b0u, -4 }, { 0x4407b7u, 0x4406b0u, -4 }, { 0x4407bcu, 0x4406b0u, -4 },
    { 0x44070du, 0x4406b0u, -4 }, { 0x440712u, 0x4406b0u, -4 }, { 0x440717u, 0x4406b0u, -4 }, { 0x44071cu, 0x4406b0u, -4 },
    { 0x440721u, 0x4406b0u, -4 }, { 0x440726u, 0x4406b0u, -4 },
    /* batch 20 */
    { 0x4408b7u, 0x440890u, 0x174 }, { 0x4408d0u, 0x440890u, 0x174 }, { 0x4408e9u, 0x440890u, 0x174 }, { 0x44090cu, 0x440890u, 0x174 },
    { 0x440941u, 0x440890u, 0x174 }, { 0x44094bu, 0x440890u, 0x178 }, { 0x44096au, 0x440890u, 0x174 }, { 0x440974u, 0x440890u, 0x178 },
    { 0x440a09u, 0x440890u, 0x174 }, { 0x440a41u, 0x440890u, 0x174 }, { 0x440a75u, 0x440890u, 0x174 }, { 0x440a7au, 0x440890u, 0x174 },
    { 0x440a87u, 0x440890u, 0x174 }, { 0x440a97u, 0x440890u, 0x178 }, { 0x440a9fu, 0x440890u, 0x178 }, { 0x440accu, 0x440890u, 0x174 },
    { 0x440adbu, 0x440890u, 0x174 }, { 0x440ae3u, 0x440890u, 0x174 }, { 0x440b24u, 0x440890u, 0x174 }, { 0x440be8u, 0x440890u, 0x174 },
    { 0x440c22u, 0x440890u, 0x174 }, { 0x440c27u, 0x440890u, 0x174 }, { 0x440c34u, 0x440890u, 0x174 }, { 0x440c44u, 0x440890u, 0x178 },
    { 0x440c4cu, 0x440890u, 0x178 }, { 0x440c6bu, 0x440890u, 0x174 }, { 0x440c7au, 0x440890u, 0x174 }, { 0x440c82u, 0x440890u, 0x174 },
    { 0x440cf5u, 0x440890u, 0x174 }, { 0x440d08u, 0x440890u, 0x174 }, { 0x440d34u, 0x440890u, 0x174 }, { 0x440d49u, 0x440890u, 0x174 },
    { 0x440d54u, 0x440890u, 0x174 }, { 0x440d5cu, 0x440890u, 0x174 }, { 0x440d8bu, 0x440890u, 0x174 }, { 0x440de7u, 0x440890u, 0x174 },
    { 0x440decu, 0x440890u, 0x174 }, { 0x440df1u, 0x440890u, 0x174 }, { 0x440dfeu, 0x440890u, 0x174 }, { 0x440e03u, 0x440890u, 0x174 },
    { 0x440e08u, 0x440890u, 0x174 }, { 0x440e0du, 0x440890u, 0x174 }, { 0x44100au, 0x440890u, 0x174 }, { 0x4411b8u, 0x440890u, 0x174 },
    { 0x44125du, 0x440890u, 0x174 }, { 0x441289u, 0x440890u, 0x174 }, { 0x441292u, 0x440890u, 0x174 }, { 0x4412fbu, 0x440890u, 0x174 },
    { 0x441300u, 0x440890u, 0x174 }, { 0x441315u, 0x440890u, 0x174 }, { 0x441326u, 0x440890u, 0x180 }, { 0x441341u, 0x440890u, 0x174 },
    { 0x441352u, 0x440890u, 0x184 }, { 0x44136du, 0x440890u, 0x174 }, { 0x44137eu, 0x440890u, 0x184 }, { 0x441399u, 0x440890u, 0x174 },
    { 0x4413aau, 0x440890u, 0x184 },
    /* batch 19 */
    { 0x45e72cu, 0x45e6d0u, 0x3e4 }, { 0x45e759u, 0x45e6d0u, 0x3e8 }, { 0x45e80au, 0x45e6d0u, 0x3e8 }, { 0x45e938u, 0x45e6d0u, 0x3e8 },
    { 0x45e97au, 0x45e6d0u, 0x3e8 }, { 0x45e991u, 0x45e6d0u, 0x3e8 }, { 0x45e9a3u, 0x45e6d0u, 0x3e8 }, { 0x45e9bau, 0x45e6d0u, 0x3e8 },
    { 0x45e9d0u, 0x45e6d0u, 0x3e8 }, { 0x45ea1bu, 0x45e6d0u, 0x3e8 }, { 0x45ea7bu, 0x45e6d0u, 0x3e8 }, { 0x45ead9u, 0x45e6d0u, 0x3e8 },
    { 0x45eb6eu, 0x45e6d0u, 0x3e8 }, { 0x45ef30u, 0x45e6d0u, 0x3e8 }, { 0x45ef48u, 0x45e6d0u, 0x3e8 }, { 0x45ef5cu, 0x45e6d0u, 0x3ec },
    { 0x42e8d3u, 0x42e380u, 0x11c }, { 0x42e8e1u, 0x42e380u, 0x128 },
    /* batch 18 */
    { 0x460501u, 0x4604f0u, 0x1c }, { 0x460510u, 0x4604f0u, 0x1c }, { 0x460518u, 0x4604f0u, 0x20 }, { 0x460528u, 0x4604f0u, 0x24 },
    { 0x46052eu, 0x4604f0u, 0x34 }, { 0x46053du, 0x4604f0u, 0x1c }, { 0x460548u, 0x4604f0u, 0x20 }, { 0x460671u, 0x4604f0u, 0x1c },
    { 0x4607c6u, 0x460750u, 0x218 }, { 0x4607ceu, 0x460750u, 0x218 }, { 0x4607f4u, 0x460750u, 0x218 }, { 0x4607fbu, 0x460750u, 0x224 },
    { 0x460841u, 0x460750u, 0x218 }, { 0x46085cu, 0x460750u, 0x218 }, { 0x460882u, 0x460750u, 0x218 }, { 0x46090au, 0x460750u, 0x218 },
    { 0x460975u, 0x460750u, 0x218 }, { 0x46099cu, 0x460750u, 0x218 }, { 0x4609c8u, 0x460750u, 0x218 }, { 0x460a01u, 0x460750u, 0x218 },
    { 0x460a1eu, 0x460750u, 0x22c }, { 0x460a42u, 0x460750u, 0x218 }, { 0x460a78u, 0x460750u, 0x218 }, { 0x460a8fu, 0x460750u, 0x224 },
    { 0x460aa8u, 0x460750u, 0x238 }, { 0x460b26u, 0x460750u, 0x214 }, { 0x460b38u, 0x460750u, 0x214 }, { 0x460b4au, 0x460750u, 0x214 },
    { 0x460b5bu, 0x460750u, 0x214 }, { 0x460b6cu, 0x460750u, 0x220 }, { 0x460b86u, 0x460750u, 0x214 }, { 0x460b98u, 0x460750u, 0x214 },
    { 0x460baau, 0x460750u, 0x214 }, { 0x460bbbu, 0x460750u, 0x214 }, { 0x460bccu, 0x460750u, 0x220 }, { 0x460d0fu, 0x460750u, 0x214 },
    { 0x460d20u, 0x460750u, 0x220 }, { 0x460d39u, 0x460750u, 0x214 }, { 0x460d52u, 0x460750u, 0x214 }, { 0x460d6bu, 0x460750u, 0x214 },
    { 0x460d7cu, 0x460750u, 0x220 }, { 0x460dd1u, 0x460750u, 0x214 }, { 0x460de3u, 0x460750u, 0x214 }, { 0x460e07u, 0x460750u, 0x214 },
    { 0x460e19u, 0x460750u, 0x214 }, { 0x460e3du, 0x460750u, 0x214 }, { 0x460e4fu, 0x460750u, 0x214 }, { 0x460e72u, 0x460750u, 0x214 },
    { 0x460e83u, 0x460750u, 0x220 }, { 0x460e9cu, 0x460750u, 0x214 }, { 0x460eb5u, 0x460750u, 0x214 }, { 0x460ec6u, 0x460750u, 0x220 },
    { 0x460ed7u, 0x460750u, 0x22c }, { 0x460ee8u, 0x460750u, 0x238 }, { 0x460f01u, 0x460750u, 0x214 }, { 0x460f17u, 0x460750u, 0x214 },
    { 0x460f28u, 0x460750u, 0x220 }, { 0x460f3du, 0x460750u, 0x214 }, { 0x460f4fu, 0x460750u, 0x214 }, { 0x460f61u, 0x460750u, 0x214 },
    { 0x460f73u, 0x460750u, 0x214 }, { 0x4610f6u, 0x460750u, 0x208 },
    /* batch 17 */
    { 0x42e32au, 0x42e060u, 0x44 }, { 0x43aa95u, 0x43a990u, 0x10 }, { 0x43abd5u, 0x43a990u, 0x10 }, { 0x43acddu, 0x43a990u, 0x10 },
    { 0x43ad47u, 0x43a990u, 0x10 }, { 0x43adc2u, 0x43a990u, 0x10 }, { 0x43ae2cu, 0x43a990u, 0x10 }, { 0x43ae51u, 0x43a990u, 0x10 },
    { 0x43ae7cu, 0x43a990u, 0x10 }, { 0x43aeb1u, 0x43a990u, 0x10 }, { 0x43af4au, 0x43a990u, 0x10 }, { 0x43af99u, 0x43a990u, 0x10 },
    /* batch 16 */
    { 0x43774du, 0x437740u, 0x20 }, { 0x437b18u, 0x437740u, 0x20 }, { 0x437b1du, 0x437740u, 0x20 }, { 0x437b22u, 0x437740u, 0x20 },
    { 0x437b27u, 0x437740u, 0x20 }, { 0x437b2cu, 0x437740u, 0x20 }, { 0x437b33u, 0x437740u, 0x20 }, { 0x437b3bu, 0x437740u, 0x20 },
    { 0x437b45u, 0x437740u, 0x20 }, { 0x437bdau, 0x437740u, 0x20 }, { 0x437be4u, 0x437740u, 0x20 }, { 0x437beeu, 0x437740u, 0x20 },
    { 0x437bf8u, 0x437740u, 0x20 }, { 0x437c02u, 0x437740u, 0x20 }, { 0x437c16u, 0x437740u, 0x20 }, { 0x437c20u, 0x437740u, 0x20 },
    { 0x437c2au, 0x437740u, 0x20 }, { 0x437c34u, 0x437740u, 0x20 }, { 0x437c3eu, 0x437740u, 0x20 }, { 0x437c48u, 0x437740u, 0x20 },
    { 0x437c58u, 0x437740u, 0x20 }, { 0x437c68u, 0x437740u, 0x20 }, { 0x437c78u, 0x437740u, 0x20 }, { 0x437c88u, 0x437740u, 0x20 },
    { 0x437c98u, 0x437740u, 0x20 }, { 0x437ca2u, 0x437740u, 0x20 }, { 0x437cacu, 0x437740u, 0x20 }, { 0x437cb6u, 0x437740u, 0x20 },
    { 0x437cc0u, 0x437740u, 0x20 }, { 0x437ccau, 0x437740u, 0x20 }, { 0x437cd4u, 0x437740u, 0x20 }, { 0x437ce4u, 0x437740u, 0x20 },
    { 0x437ceeu, 0x437740u, 0x20 }, { 0x437cf8u, 0x437740u, 0x20 }, { 0x437d02u, 0x437740u, 0x20 }, { 0x437d0cu, 0x437740u, 0x20 },
    { 0x437d13u, 0x437740u, 0x20 }, { 0x437d1au, 0x437740u, 0x20 }, { 0x437d21u, 0x437740u, 0x20 }, { 0x437d28u, 0x437740u, 0x20 },
    { 0x437d2fu, 0x437740u, 0x20 }, { 0x437d36u, 0x437740u, 0x20 }, { 0x437d3du, 0x437740u, 0x20 }, { 0x437d44u, 0x437740u, 0x20 },
    { 0x437d4bu, 0x437740u, 0x20 }, { 0x437d52u, 0x437740u, 0x20 }, { 0x437d59u, 0x437740u, 0x20 }, { 0x437d60u, 0x437740u, 0x20 },
    { 0x437d67u, 0x437740u, 0x20 }, { 0x437d6eu, 0x437740u, 0x20 }, { 0x437d75u, 0x437740u, 0x20 }, { 0x437d7cu, 0x437740u, 0x20 },
    { 0x437d83u, 0x437740u, 0x20 }, { 0x437d8au, 0x437740u, 0x20 }, { 0x437e0bu, 0x437740u, 0x20 }, { 0x437e13u, 0x437740u, 0x20 },
    { 0x40d2b0u, 0x40d250u, -4 }, { 0x407053u, 0x407020u, 0x4 }, { 0x45efddu, 0x45efa0u, 0x144 }, { 0x45f063u, 0x45efa0u, 0x148 },
    { 0x45f07au, 0x45efa0u, 0x14c }, { 0x45f35fu, 0x45efa0u, 0x164 }, { 0x45f47cu, 0x45efa0u, 0x144 },
    /* batch 15 */
    { 0x40220bu, 0x4021b0u, 0x8 }, { 0x40221fu, 0x4021b0u, 0x8 }, { 0x403f5cu, 0x403ef0u, 0x10 }, { 0x403f89u, 0x403ef0u, 0x10 },
    { 0x403fa5u, 0x403ef0u, 0x10 }, { 0x403fc1u, 0x403ef0u, 0x10 }, { 0x403fddu, 0x403ef0u, 0x10 }, { 0x45e4bcu, 0x45e4b0u, 0x104 },
    { 0x45e4d4u, 0x45e4b0u, 0x104 }, { 0x45e50du, 0x45e4b0u, 0x10c }, { 0x45e521u, 0x45e4b0u, 0x10c }, { 0x45e559u, 0x45e4b0u, 0x10c },
    { 0x45e599u, 0x45e4b0u, 0x10c }, { 0x45e59fu, 0x45e4b0u, 0x10c }, { 0x45e5b3u, 0x45e4b0u, 0x110 }, { 0x45e5bfu, 0x45e4b0u, 0x114 },
    { 0x45e5c5u, 0x45e4b0u, 0x124 }, { 0x45e636u, 0x45e4b0u, 0x110 }, { 0x45e63du, 0x45e4b0u, 0x10c }, { 0x402eeau, 0x402ed0u, 0x130 },
    { 0x402f55u, 0x402ed0u, 0x130 }, { 0x402fd3u, 0x402ed0u, 0x130 }, { 0x40301eu, 0x402ed0u, 0x130 }, { 0x4030a5u, 0x402ed0u, 0x130 },
    { 0x4030c3u, 0x402ed0u, 0x130 }, { 0x4030eau, 0x402ed0u, 0x130 }, { 0x4030f0u, 0x402ed0u, 0x130 }, { 0x40316cu, 0x402ed0u, 0x130 },
    { 0x40317bu, 0x402ed0u, 0x134 }, { 0x403267u, 0x402ed0u, 0x130 }, { 0x403270u, 0x402ed0u, 0x138 }, { 0x40327du, 0x402ed0u, 0x13c },
    { 0x403283u, 0x402ed0u, 0x14c }, { 0x403289u, 0x402ed0u, 0x150 }, { 0x4032a0u, 0x402ed0u, 0x130 }, { 0x4032fbu, 0x402ed0u, 0x130 },
    { 0x403373u, 0x402ed0u, 0x130 },
    /* batch 14 */
    { 0x4027d1u, 0x4027c0u, 0x0 }, { 0x402c52u, 0x402bf0u, 0x28 }, { 0x402d00u, 0x402bf0u, 0x28 }, { 0x402d30u, 0x402bf0u, 0x28 },
    { 0x402d55u, 0x402bf0u, 0x28 }, { 0x402da8u, 0x402bf0u, 0x28 }, { 0x402e46u, 0x402bf0u, 0x28 }, { 0x4033c8u, 0x4033b0u, 0x20 },
    { 0x40341du, 0x4033b0u, 0x20 }, { 0x4034bau, 0x4033b0u, 0x20 }, { 0x40355eu, 0x403540u, 0x38 }, { 0x40358fu, 0x403540u, 0x38 },
    { 0x403670u, 0x403540u, 0x38 }, { 0x40370fu, 0x403540u, 0x38 }, { 0x40379bu, 0x403540u, 0x38 }, { 0x403836u, 0x403540u, 0x38 },
    { 0x4038d2u, 0x403540u, 0x38 }, { 0x403973u, 0x403540u, 0x38 }, { 0x4022a5u, 0x402280u, 0x68 }, { 0x4022c1u, 0x402280u, 0x68 },
    { 0x402342u, 0x402280u, 0x68 }, { 0x4023bau, 0x402280u, 0x68 }, { 0x402411u, 0x4023f0u, 0x68 }, { 0x402434u, 0x4023f0u, 0x68 },
    { 0x4024a6u, 0x4023f0u, 0x68 }, { 0x402548u, 0x4023f0u, 0x68 },
    /* batch 13 */
    { 0x4042b2u, 0x4040a0u, 0xf8 }, { 0x402855u, 0x402820u, 0x20 }, { 0x402878u, 0x402820u, 0x24 }, { 0x40287eu, 0x402820u, 0x24 },
    { 0x40288eu, 0x402820u, 0x24 }, { 0x4028fcu, 0x402820u, 0x24 }, { 0x4029a3u, 0x402820u, 0x24 }, { 0x4029d7u, 0x402820u, 0x24 },
    { 0x402a13u, 0x402820u, 0x24 }, { 0x402a1au, 0x402820u, 0x28 }, { 0x402a60u, 0x402820u, 0x24 }, { 0x402a6du, 0x402820u, 0x24 },
    { 0x402a90u, 0x402820u, 0x24 }, { 0x402adau, 0x402820u, 0x24 }, { 0x402b3bu, 0x402820u, 0x20 }, { 0x402b41u, 0x402820u, 0x20 },
    { 0x402b9au, 0x402b60u, 0x14 }, { 0x402bd1u, 0x402b60u, 0x10 }, { 0x405630u, 0x405620u, 0x8 }, { 0x405636u, 0x405620u, 0x8 },
    { 0x402640u, 0x402580u, 0x60 }, { 0x402721u, 0x402580u, 0x60 },
    /* batch 12 (0x428e90 runs inside 0x429410: its entry = that entry - 0xc) */
    { 0x428df5u, 0x428d60u, 0xc }, { 0x428ecau, 0x429410u, 0x14 }, { 0x428ed7u, 0x429410u, 0x14 }, { 0x428eedu, 0x429410u, 0x18 },
    { 0x428ef7u, 0x429410u, 0x28 }, { 0x428f11u, 0x429410u, 0x14 }, { 0x428f2au, 0x429410u, 0x14 }, { 0x428f34u, 0x429410u, 0x24 },
    { 0x428f4du, 0x429410u, 0x14 }, { 0x428f66u, 0x429410u, 0x14 }, { 0x428f70u, 0x429410u, 0x14 }, { 0x429003u, 0x429410u, 0x14 },
    { 0x42900du, 0x429410u, 0x30 }, { 0x429017u, 0x429410u, 0x34 }, { 0x42901eu, 0x429410u, 0x38 }, { 0x429036u, 0x429410u, 0x14 },
    { 0x429067u, 0x429410u, 0x14 }, { 0x4294d9u, 0x429410u, 0x4 }, { 0x4294e3u, 0x429410u, 0x20 }, { 0x4294edu, 0x429410u, 0x24 },
    { 0x4294f4u, 0x429410u, 0x28 }, { 0x42950du, 0x429410u, 0x4 }, { 0x42953eu, 0x429410u, 0x4 }, { 0x4291dbu, 0x4290d0u, 0x4 },
    { 0x4291e5u, 0x4290d0u, 0x20 }, { 0x4291efu, 0x4290d0u, 0x24 }, { 0x4291f6u, 0x4290d0u, 0x28 }, { 0x42920cu, 0x4290d0u, 0x4 },
    { 0x429216u, 0x4290d0u, 0x8 }, { 0x429335u, 0x4290d0u, 0x4 }, { 0x42933fu, 0x4290d0u, 0x20 }, { 0x429346u, 0x4290d0u, 0x24 },
    { 0x42935fu, 0x4290d0u, 0x4 }, { 0x429384u, 0x4290d0u, 0x8 }, { 0x42939au, 0x4290d0u, 0x4 }, { 0x429746u, 0x4295a0u, 0x138 },
    { 0x4297e8u, 0x4295a0u, 0x138 }, { 0x4298a5u, 0x4295a0u, 0x140 }, { 0x4298c5u, 0x4295a0u, 0x138 }, { 0x4299d0u, 0x4295a0u, 0x138 },
    { 0x4299e6u, 0x4295a0u, 0x138 }, { 0x4299f6u, 0x4295a0u, 0x144 }, { 0x429a00u, 0x4295a0u, 0x154 }, { 0x429a07u, 0x4295a0u, 0x158 },
    { 0x429a43u, 0x4295a0u, 0x140 }, { 0x429a7cu, 0x4295a0u, 0x138 }, { 0x429b5fu, 0x4295a0u, 0x138 }, { 0x429b69u, 0x4295a0u, 0x148 },
    { 0x429b70u, 0x4295a0u, 0x14c }, { 0x429c3au, 0x4295a0u, 0x138 }, { 0x429c79u, 0x4295a0u, 0x138 }, { 0x429c96u, 0x4295a0u, 0x154 },
    { 0x429cc3u, 0x4295a0u, 0x138 }, { 0x429cd1u, 0x4295a0u, 0x144 },
    /* batch 11 */
    { 0x442f58u, 0x4426c0u, 0x154 }, { 0x4438e4u, 0x4426c0u, 0x154 }, { 0x4438f2u, 0x4426c0u, 0x160 },
    { 0x446563u, 0x443b50u, 0x130 }, { 0x44644au, 0x443b50u, 0x130 }, { 0x446457u, 0x443b50u, 0x13c },
    { 0x41bd94u, 0x41bce0u, 0x48 }, { 0x41be9eu, 0x41bce0u, 0x44 }, { 0x41bfc5u, 0x41bec0u, 0x54 }, { 0x4286c8u, 0x428680u, 0xc },
    { 0x428790u, 0x428680u, 0xc }, { 0x4287ceu, 0x428680u, 0xc }, { 0x4287eeu, 0x428680u, 0xc }, { 0x428a6cu, 0x428970u, 0x18 },
    { 0x428b4fu, 0x428970u, 0x10 }, { 0x428b65u, 0x428970u, 0x10 }, { 0x41c2e5u, 0x41c0c0u, 0x18 }, { 0x41c2fau, 0x41c0c0u, 0x18 },
    { 0x4268e5u, 0x426800u, 0x10 }, { 0x426ca7u, 0x426c70u, 0xc }, { 0x41e72du, 0x41e610u, 0x8 }, { 0x41e027u, 0x41df10u, 0x10 },
    { 0x41e037u, 0x41df10u, 0x1c }, { 0x41e041u, 0x41df10u, 0x2c }, { 0x41e048u, 0x41df10u, 0x30 }, { 0x41e0c6u, 0x41df10u, 0x14 },
    /* batch 10 */
    { 0x41ea2cu, 0x41e840u, 0x24 }, { 0x41ea54u, 0x41e840u, 0x24 }, { 0x4276a9u, 0x427600u, 0xc },
    { 0x42604eu, 0x425fb0u, 0x14 }, { 0x41ec6au, 0x41ec20u, 0x24 }, { 0x42651du, 0x426450u, 0x14 },
    { 0x41ea03u, 0x41e840u, 0x18 }, { 0x41ea22u, 0x41e840u, 0x18 }, { 0x41ea4au, 0x41e840u, 0x18 }, { 0x426a87u, 0x426a50u, 0xc },
    { 0x4276bfu, 0x427600u, 0xc }, { 0x425ddau, 0x425da0u, 0x10 }, { 0x426044u, 0x425fb0u, 0x8 }, { 0x41f687u, 0x41f650u, 0xc },
    { 0x41ce07u, 0x41cc80u, 0x24 }, { 0x41ce42u, 0x41cc80u, 0x24 }, { 0x41cef1u, 0x41cc80u, 0x24 }, { 0x41ec60u, 0x41ec20u, 0x18 },
    { 0x426578u, 0x426450u, 0x14 }, { 0x4265a0u, 0x426450u, 0x14 }, { 0x4265d5u, 0x426450u, 0x14 },
};
/* where a function's offsets count from: its entry ESP, or (push ebp; mov ebp, esp; and esp, -8: MSVC's frame for doubles) the aligned base */
static uint32_t gate_base(uint32_t fn, uint32_t entry) { return fn == 0x46ce40u || fn == 0x438480u ? (entry - 4) & ~7u : entry; }
static uint32_t b_gate_call(uint32_t site, uint32_t callee, uint32_t ecx, int n, const uint32_t *a)
{
    char what[16]; snprintf(what, sizeof what, "0x%06x", site);
    for (size_t i = 0; i < sizeof G_SITES / sizeof *G_SITES; i++)
        if (G_SITES[i].site == site) return gate_call(gate_to(callee), gate_base(G_SITES[i].fn, gc_ctx((int)G_SITES[i].fn, what)) - (uint32_t)G_SITES[i].off, ecx, a, n);
    rh_fatal("gate: site %s not in G_SITES", what);
    return 0;
}
static double b_gate_callf(uint32_t site, uint32_t callee, int n, const uint32_t *a)
{
    double d;
    b_gate_call(site, callee, 0, n, a);          /* integer code only until here: the callee's st0 is still there */
    __asm__ volatile("fstpl %0" : "=m"(d));
    return d;
}
static char *b_gate_buf(uint32_t fn)
{
    if (fn == 0x4664c0u || fn == 0x45fc30u || fn == 0x460690u || fn == 0x4612c0u || fn == 0x41b0c0u || fn == 0x430070u || fn == 0x4678c0u || fn == 0x4064a0u || fn == 0x45ada0u) return (char *)(uintptr_t)(gc_ctx((int)fn, "buf") - 0x100u);   /* sub esp,100h first */
    /* batch 4: each function's locals (the lowest one the port uses) */
    uint32_t d = fn == 0x45e2e0u || fn == 0x45e1b0u || fn == 0x460750u || fn == 0x45e6d0u ? 0x200u : fn == 0x47b5e0u ? 0x104u : fn == 0x458f20u ? 0x100u : fn == 0x40b5f0u ? 0x2cu
               : fn == 0x466670u ? 0x1ccu : fn == 0x46e070u || fn == 0x459a90u ? 0x10u : fn == 0x479100u ? 0x190u : fn == 0x45c6e0u ? 0x400u : fn == 0x42c860u ? 0x68u : fn == 0x4426c0u || fn == 0x443b50u || fn == 0x4295a0u || fn == 0x41b280u || fn == 0x45f650u || fn == 0x424c00u || fn == 0x423ff0u || fn == 0x4217e0u || fn == 0x421040u || fn == 0x4278c0u || fn == 0x42e380u || fn == 0x440890u ? 0x100u : fn == 0x41bce0u || fn == 0x41bec0u ? 0x40u : fn == 0x47c1e0u ? (uint32_t)-4 : 0;   /* 0x47c1e0: its argument slot */
    if (d) return (char *)(uintptr_t)(gc_ctx((int)fn, "buf") - d);
    rh_fatal("gate: no buffer for %08x", fn);
    return 0;
}
static float u2f(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }
static void run_gen(void *u)
{
    hframe *f = u; hook_t *h = f->h; const uint32_t *a = f->a;
    gc_push((int)h->va, f->esp);
    uint32_t r;
    switch (h->va) {
    case 0x458630u: r = (uint32_t)fade_tick(); break;
    case 0x458830u: r = (uint32_t)fade_done(); break;
    case 0x458680u: r = (uint32_t)fade_close((int32_t)a[0], (int32_t)a[1]); break;
    case 0x458790u: r = (uint32_t)fade_open((int32_t)a[0], (int32_t)a[1]); break;
    case 0x458870u: r = (uint32_t)scene_busy(); break;
    case 0x458e80u: r = (uint32_t)scene_timers(); break;
    case 0x458b10u: r = A(loader_start_scene()); break;
    case 0x458c40u: r = A(loader_start_map()); break;
    case 0x440690u: r = field_tick(); break;
    case 0x4076a0u: r = bubble_tick(); break;
    case 0x447490u: r = evt_447490(); break;
    case 0x45fff0u: r = tex_free8(); break;
    case 0x4664c0u: r = (uint32_t)font_stats(); break;
    case 0x47c610u: r = (uint32_t)title_bgm_select(); break;
    case 0x40b0b0u: r = timer_57ce0c(); break;
    case 0x447400u: r = evt_start_447400((int32_t)a[0], (int32_t)a[1], a[2]); break;
    case 0x45ab70u: r = evt_45ab70(); break;
    case 0x41b070u: r = staff_roll_start(); break;
    case 0x41b0a0u: r = (uint32_t)staff_roll_done(); break;
    case 0x4405d0u: r = field_kind_tick(); break;
    case 0x437690u: r = slot_reset_437690(); break;
    case 0x46e4a0u: r = player_set_46e4a0(a[0], a[1], a[2]); break;
    case 0x47c4f0u: r = title_menu_init(); break;
    case 0x47b720u: r = audio_set_volume(); break;
    case 0x45e2a0u: r = tex_free_group((int32_t)a[0]); break;
    case 0x45f950u: r = load_title_assets(); break;
    case 0x45f9d0u: r = load_op_assets(); break;
    case 0x45fb20u: r = load_worldmap_assets(); break;
    case 0x45fd60u: r = load_shop_assets(); break;
    case 0x45ff00u: r = load_status_assets(); break;
    case 0x45aa90u: r = load_event_assets(); break;
    case 0x461210u: r = tex_release_all(); break;
    case 0x45fc30u: r = load_ending_assets(); break;
    case 0x460690u: r = chr_swap_460690(); break;
    case 0x405530u: r = model_free(f->ecx); break;
    case 0x405550u: r = model_release_meshes(f->ecx); break;
    case 0x405570u: r = model_free_tree(f->ecx); break;
    case 0x4055c0u: r = frame_release_meshes(f->ecx); break;
    case 0x430740u: r = menu_hand_set(a[0], a[1]); break;
    case 0x479030u: r = menu_reset(); break;
    case 0x458b40u: r = A(loader_start_event((int32_t)a[0])); break;
    case 0x45e260u: r = tex_free_one((void *)(uintptr_t)a[0]); break;
    case 0x45ad60u: r = evt_open_45ad60(a[0]); break;
    case 0x45ac00u: r = evt_reset_45ac00(); break;
    case 0x45e690u: model_rec_free((model_rec *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x4648b0u: r = save_load(); break;
    case 0x464830u: r = save_validate(); break;
    case 0x4647b0u: r = save_slot_fresh(a[0]); break;
    case 0x42fd40u: r = file_size(a[0]); break;
    case 0x405e60u: r = font_make(); break;
    case 0x406310u: r = font_menu(); break;
    case 0x406150u: font_message(); r = f->eax; break;
    case 0x46e070u: r = equip_update_46e070(); break;
    case 0x469c90u: r = item_bonus_469c90((int32_t)a[0], (int32_t *)(uintptr_t)a[1]); break;
    case 0x45e2e0u: r = read_asset((int32_t)a[0], (tex_rec *)(uintptr_t)a[1], (const char *)(uintptr_t)a[2], (int32_t)a[3], (int32_t)a[4]); break;
    case 0x45e1b0u: r = tex_link((tex_rec *)(uintptr_t)a[0]); break;
    case 0x45ffe0u: r = tex_free12(); break;
    case 0x47b5e0u: r = bgm_play((int32_t)a[0]); break;
    case 0x40b5f0u: r = movie_poll(); break;
    case 0x458f20u: pause_request(); r = f->eax; break;
    case 0x458f00u: r = (uint32_t)pause_begin(); break;
    case 0x458f10u: pause_release(); r = f->eax; break;
    case 0x43f270u: boss_end_43f270(); r = f->eax; break;
    case 0x43f620u: boss_end_43f620(); r = f->eax; break;
    case 0x43f8d0u: boss_end_43f8d0(); r = f->eax; break;
    case 0x43fc60u: boss_end_43fc60(); r = f->eax; break;
    case 0x43fe70u: boss_end_43fe70(); r = f->eax; break;
    case 0x4401f0u: boss_end_4401f0(); r = f->eax; break;
    case 0x446a90u: r = cam_shake_446a90(a[0], a[1], a[2], a[3]); break;
    case 0x458e20u: r = flash_458e20(); break;
    case 0x407750u: r = bubble_set_407750(a[0]); break;
    case 0x407730u: r = bubble_set_407730(a[0], a[1]); break;
    case 0x468770u: r = (uint32_t)map_by_kind((int32_t)a[0]); break;
    case 0x47b6e0u: r = se_request((int32_t)a[0]); break;
    case 0x47b710u: r = se_request_thunk((int32_t)a[0]); break;
    case 0x47c1e0u: r = se_play((int32_t)a[0]); break;
    case 0x458c70u: r = map_warp_458c70((int32_t)a[0], (int32_t)a[1], (int32_t)a[2]); break;
    case 0x407140u: r = bubble_close(a[0]); break;
    case 0x46ea50u: stones_back_46ea50(); r = f->eax; break;
    case 0x461640u: r = field_unload(); break;
    case 0x42d050u: r = actors_tick(); break;
    case 0x46dee0u: player_tail(); r = f->eax; break;
    case 0x46c7d0u: r = A(anim_set((anim_rec *)(uintptr_t)a[0], (int32_t)a[1])); break;
    case 0x46c800u: r = A(anim_step((anim_rec *)(uintptr_t)a[0], (int32_t)a[1])); break;
    case 0x407070u: r = bubble_open(a[0], a[1], a[2], (const char *)(uintptr_t)a[3]); break;
    case 0x405ef0u: r = font_create(f->ecx, a[0], a[1], (int32_t)a[2]); break;
    case 0x402770u: r = tree_free(f->ecx); break;
    case 0x429d90u: r = map_tables_reset(); break;
    case 0x429df0u: r = map_tables_reset2(); break;
    case 0x479480u: r = shop_list_refresh(); break;
    case 0x468540u: r = (uint32_t)pause_menu_init(); break;
    case 0x4612c0u: r = field_load(); break;
    case 0x41b0c0u: r = staff_roll_tick(); break;
    case 0x476da0u: r = worldmap_init((int32_t)a[0]); break;
    case 0x477530u: r = worldmap_tick(); break;
    case 0x4687a0u: r = pause_menu_tick(); break;
    case 0x4678c0u: prologue_tick(); r = f->eax; break;
    case 0x4064a0u: r = font_debug_menu(); break;
    case 0x430070u: r = data_stream_read((const char *)(uintptr_t)a[0], a[1]); break;
    case 0x45fbc0u: r = tex_free_worldmap(); break;
    case 0x45fae0u: r = tex_free_prologue(); break;
    case 0x45fd50u: r = tex_free_ending(); break;
    case 0x4798d0u: r = ask_reset(); break;
    case 0x4798f0u: r = ask_open((const char *)(uintptr_t)a[0]); break;
    case 0x479930u: r = (uint32_t)ask_tick((int32_t)a[0]); break;
    case 0x4307b0u: menu_hand_move(u2f(a[0]), u2f(a[1])); r = f->eax; break;
    case 0x430770u: r = (uint32_t)menu_hand_tick(); break;
    case 0x468af0u: pause_hand_move(u2f(a[0]), u2f(a[1])); r = f->eax; break;
    case 0x447d90u: r = evt_flags_reset(); break;
    case 0x45ef80u: r = dev_objects_reset(); break;
    case 0x437710u: r = map_state_reset(); break;
    case 0x464950u: r = save_commit((int32_t)a[0]); break;
    case 0x404330u: r = (uint32_t)model_load(f->ecx, (const char *)(uintptr_t)a[0], a[1], a[2]); break;
    case 0x401950u: frame_free(f->ecx); r = f->eax; break;
    case 0x401710u: mesh_free(f->ecx); r = f->eax; break;
    case 0x430550u: r = lzw_decode((const uint8_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], (int32_t)a[2]); break;
    case 0x430660u: r = lzw_bits((int32_t)a[0]); break;
    case 0x430700u: r = (uint32_t)lzw_expand((int32_t)a[0], a[1]); break;
    case 0x4303f0u: r = A(lz_decode((const uint8_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1])); break;
    case 0x478ee0u: r = item_stacks((int32_t)a[0]); break;
    case 0x477030u: worldmap_door_input(); r = f->eax; break;
    case 0x477260u: worldmap_place_input((int32_t)a[0]); r = f->eax; break;
    case 0x477230u: r = (uint32_t)worldmap_is_open((int32_t)a[0]); break;
    case 0x46dd40u: player_map_effects(); r = f->eax; break;
    case 0x469990u: r = pause_rows_tick(); break;
    case 0x469510u: equip_page_tick(); r = f->eax; break;
    case 0x4790c0u: shuffle((int32_t *)(uintptr_t)a[0], a[1]); r = f->eax; break;
    case 0x479100u: shop_stock(); r = f->eax; break;
    case 0x45ada0u: r = evt_tick(); break;
    case 0x42c860u: r = actor_move((uint8_t *)(uintptr_t)a[0], a[1], u2f(a[2])); break;
    case 0x42af80u: actor_think((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x42a760u: r = actors_clips(); break;
    case 0x42b6c0u: actor_die((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x45c6e0u: r = evt_parse_45c6e0(); break;
    case 0x463ef0u: r = str_prefix((const char *)(uintptr_t)a[0], (const char *)(uintptr_t)a[1], (int32_t)a[2]); break;
    case 0x42c830u: r = drop_push(a[0], a[1]); break;
    case 0x4383c0u: r = (uint32_t)coin_kind(); break;
    case 0x446880u: r = (uint32_t)bits_spawn(a[0], a[1], a[2], a[3], a[4], (int32_t)a[5], u2f(a[6])); break;
    case 0x401540u: kill_401540(); r = f->eax; break;
    case 0x4011a0u: kill_4011a0(); r = f->eax; break;
    case 0x458e40u: r = (uint32_t)scene_freeze((int32_t)a[0]); break;
    case 0x404480u: r = model_render_state(f->ecx, a[0]); break;
    case 0x4043f0u: model_projection(f->ecx); r = f->eax; break;
    case 0x42ebd0u: r = (uint32_t)ground_at(u2f(a[0]), u2f(a[1]), u2f(a[2]), (ground_hit *)(uintptr_t)a[3]); break;
    case 0x42e010u: r = mesh_select((int32_t)a[0]); break;
    case 0x41bae0u: r = A(model_clip((uint8_t *)(uintptr_t)a[0], (int32_t)a[1])); break;
    case 0x41bbd0u: turn_to_player((uint8_t *)(uintptr_t)a[0], u2f(a[1])); r = f->eax; break;
    case 0x41e260u: ai_hopper((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x41c5f0u: ai_41c5f0((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x426f60u: ai_426f60((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x427130u: ai_427130((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x427190u: ai_427190((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x42f110u: r = (uint32_t)wall_ray(u2f(a[0]), u2f(a[1]), u2f(a[2]), u2f(a[3]), u2f(a[4]), u2f(a[5]), (float *)(uintptr_t)a[6], (ground_hit *)(uintptr_t)a[7]); break;
    case 0x42f5d0u: r = (uint32_t)wall_ray_tiled(u2f(a[0]), u2f(a[1]), u2f(a[2]), u2f(a[3]), u2f(a[4]), u2f(a[5]), (float *)(uintptr_t)a[6]); break;
    case 0x41c470u: ai_41c470((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x41cc80u: ai_41cc80((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x41e840u: ai_41e840((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x41ec20u: ai_41ec20((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x41f650u: ai_41f650((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x425da0u: ai_425da0((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x425fb0u: ai_425fb0((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x426450u: ai_426450((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x426a50u: ai_426a50((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x427600u: ai_427600((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x4c80dbu: r = (uint32_t)crt_isctype((int32_t)a[0], (int32_t)a[1]); break;
    case 0x4c8daeu: r = (uint32_t)crt_setmbcp((int32_t)a[0]); break;
    case 0x4c8f47u: r = crt_system_cp(a[0]); break;
    case 0x4c8f91u: r = crt_cp_lcid(a[0]); break;
    case 0x4c8fc4u: r = f->eax; crt_set_sbcs(); break;
    case 0x4c8fedu: r = f->eax; crt_set_sb_up_low(); break;
    case 0x4c9172u: r = f->eax; crt_init_mbctable(); break;
    case 0x4c945eu: r = crt_wincmdln(); break;
    case 0x4c94b6u: r = f->eax; crt_setenvp(); break;
    case 0x4c956fu: r = f->eax; crt_setargv(); break;
    case 0x4c9608u: r = f->eax; crt_parse_cmdline((uint8_t *)(uintptr_t)a[0], (uint32_t *)(uintptr_t)a[1], (uint8_t *)(uintptr_t)a[2], (int32_t *)(uintptr_t)a[3], (int32_t *)(uintptr_t)a[4]); break;
    case 0x4c97bcu: r = crt_environment(); break;
    case 0x4c7aa7u: r = crt_ioinit(); break;
    case 0x4cd66fu: r = f->eax; crt_initstdio(); break;
    case 0x4c2671u: r = crt_onexit(a[0]); break;
    case 0x4c26deu: r = (uint32_t)crt_atexit(a[0]); break;
    case 0x4c26f0u: r = f->eax; crt_onexitinit(); break;
    case 0x4cfafdu: r = crt_getenv((uint8_t *)(uintptr_t)a[0]); break;
    case 0x4ce57cu: r = f->eax; crt_tzset_once(); break;
    case 0x4ce591u: r = f->eax; crt_tzset(); break;
    case 0x4ce7efu: r = (uint32_t)crt_isindst((int32_t *)(uintptr_t)a[0]); break;
    case 0x4ce99bu: r = f->eax; crt_cvtdate((int32_t)a[0], (int32_t)a[1], (int32_t)a[2], (int32_t)a[3], (int32_t)a[4], (int32_t)a[5], (int32_t)a[6], (int32_t)a[7], (int32_t)a[8], (int32_t)a[9], (int32_t)a[10]); break;
    case 0x4c2341u: r = crt_fopen((uint8_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1]); break;
    case 0x4c2321u: r = crt_fsopen((uint8_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], (int32_t)a[2]); break;
    case 0x4c6fa0u: r = crt_openfile((uint8_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], (int32_t)a[2], (crt_file *)(uintptr_t)a[3]); break;
    case 0x4c7110u: r = crt_getstream(); break;
    case 0x4c216fu: r = (uint32_t)crt_fclose((crt_file *)(uintptr_t)a[0]); break;
    case 0x4c21c5u: r = crt_fread((uint8_t *)(uintptr_t)a[0], a[1], a[2], (crt_file *)(uintptr_t)a[3]); break;
    case 0x4c29a9u: r = crt_fwrite((uint8_t *)(uintptr_t)a[0], a[1], a[2], (crt_file *)(uintptr_t)a[3]); break;
    case 0x4c240bu: r = (uint32_t)crt_ftell((crt_file *)(uintptr_t)a[0]); break;
    case 0x4c2563u: r = (uint32_t)crt_fseek((crt_file *)(uintptr_t)a[0], (int32_t)a[1], a[2]); break;
    case 0x4c291eu: r = crt_fgets((uint8_t *)(uintptr_t)a[0], (int32_t)a[1], (crt_file *)(uintptr_t)a[2]); break;
    case 0x4c6849u: r = f->eax; crt_freebuf((crt_file *)(uintptr_t)a[0]); break;
    case 0x4c68afu: r = (uint32_t)crt_flush((crt_file *)(uintptr_t)a[0]); break;
    case 0x4c6981u: r = (uint32_t)crt_filbuf((crt_file *)(uintptr_t)a[0]); break;
    case 0x4c7188u: r = (uint32_t)crt_flsbuf((int32_t)a[0], (crt_file *)(uintptr_t)a[1]); break;
    case 0x4cd728u: r = f->eax; crt_getbuf((crt_file *)(uintptr_t)a[0]); break;
    case 0x4cd76cu: r = (uint32_t)crt_sopen((uint8_t *)(uintptr_t)a[0], a[1], (int32_t)a[2], a[3]); break;
    case 0x4c6796u: r = (uint32_t)crt_close((int32_t)a[0]); break;
    case 0x4c6a5au: r = (uint32_t)crt_read((int32_t)a[0], (uint8_t *)(uintptr_t)a[1], a[2]); break;
    case 0x4c8c01u: r = (uint32_t)crt_write((int32_t)a[0], (uint8_t *)(uintptr_t)a[1], a[2]); break;
    case 0x4c7c52u: r = (uint32_t)crt_lseek((int32_t)a[0], (int32_t)a[1], a[2]); break;
    case 0x4cda25u: r = (uint32_t)crt_isatty((int32_t)a[0]); break;
    case 0x4cd455u: r = (uint32_t)crt_alloc_osfhnd(); break;
    case 0x4cd4eau: r = (uint32_t)crt_set_osfhnd((int32_t)a[0], a[1]); break;
    case 0x4cd561u: r = (uint32_t)crt_free_osfhnd((int32_t)a[0]); break;
    case 0x4cd5dbu: r = crt_get_osfhandle((int32_t)a[0]); break;
    case 0x4cd3eeu: r = f->eax; crt_dosmaperr(a[0]); break;
    case 0x4c2dedu: r = (uint32_t)crt_time((int32_t *)(uintptr_t)a[0]); break;
    case 0x4c729du: r = (uint32_t)crt_output((crt_file *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], a[2]); break;
    case 0x4c79deu: r = f->eax; crt_write_char((int32_t)a[0], (crt_file *)(uintptr_t)a[1], (int32_t *)(uintptr_t)a[2]); break;
    case 0x4c7a13u: r = f->eax; crt_write_multi_char((int32_t)a[0], (int32_t)a[1], (crt_file *)(uintptr_t)a[2], (int32_t *)(uintptr_t)a[3]); break;
    case 0x4c7a44u: r = f->eax; crt_write_string((int8_t *)(uintptr_t)a[0], (int32_t)a[1], (crt_file *)(uintptr_t)a[2], (int32_t *)(uintptr_t)a[3]); break;
    case 0x4c7a7cu: r = crt_int_arg((uint32_t *)(uintptr_t)a[0]); break;
    case 0x4c7a99u: r = crt_short_arg((uint32_t *)(uintptr_t)a[0]); break;
    case 0x4c7a89u: { const uint64_t q = crt_int64_arg((uint32_t *)(uintptr_t)a[0]); f->r_edx = (uint32_t)(q >> 32); r = (uint32_t)q; } break;
    case 0x4cdac0u: { const uint64_t q = crt_aulldiv((uint64_t)a[1] << 32 | a[0], (uint64_t)a[3] << 32 | a[2]); f->r_edx = (uint32_t)(q >> 32); r = (uint32_t)q; } break;
    case 0x4cdb30u: { const uint64_t q = crt_aullrem((uint64_t)a[1] << 32 | a[0], (uint64_t)a[3] << 32 | a[2]); f->r_edx = (uint32_t)(q >> 32); r = (uint32_t)q; } break;
    case 0x4c238fu: r = (uint32_t)crt_sprintf((uint8_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], f->esp + 12); break;
    case 0x4c2975u: r = (uint32_t)crt_sscanf((uint8_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], f->esp + 12); break;
    case 0x4c8150u: r = (uint32_t)crt_input((crt_file *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], a[2]); break;
    case 0x4c8b75u: r = (uint32_t)crt_hextodec((int32_t)a[0]); break;
    case 0x4c8bacu: r = (uint32_t)crt_fgetc((crt_file *)(uintptr_t)a[0]); break;
    case 0x4c8bc6u: r = f->eax; crt_un_inc((int32_t)a[0], (crt_file *)(uintptr_t)a[1]); break;
    case 0x4c8bddu: r = (uint32_t)crt_whiteout((int32_t *)(uintptr_t)a[0], (crt_file *)(uintptr_t)a[1]); break;
    case 0x4ce2bfu: r = (uint32_t)crt_ungetc((int32_t)a[0], (crt_file *)(uintptr_t)a[1]); break;
    case 0x4c2813u: r = f->eax; f->r_st0 = crt_atof((uint8_t *)(uintptr_t)a[0]); break;
    case 0x4c3790u: r = crt_abstract_cw(a[0]); break;
    case 0x4c3822u: r = crt_hw_cw(a[0]); break;
    case 0x4c3745u: r = crt_control87(a[0], a[1]); break;
    case 0x4c377au: r = crt_controlfp(a[0], a[1]); break;
    case 0x4c38abu: r = f->eax; f->r_st0 = crt_ceil(*(const double *)a); break;
    case 0x4c444du: r = f->eax; f->r_st0 = crt_floor(*(const double *)a); break;
    case 0x4cad2cu: r = f->eax; f->r_st0 = crt_frnd(*(const double *)a); break;
    case 0x4c45bcu: r = f->eax; crt_setdefaultprecision(); break;
    case 0x4ca482u: r = (uint32_t)crt_ctrlfp(a[0], a[1]); break;
    case 0x4c4635u: r = f->eax; crt_forcdecpt((uint8_t *)(uintptr_t)a[0]); break;
    case 0x4c468fu: r = f->eax; crt_cropzeros((uint8_t *)(uintptr_t)a[0]); break;
    case 0x4c46ddu: r = crt_positive((const double *)(uintptr_t)a[0]); break;
    case 0x4c4733u: r = (uint32_t)(uintptr_t)crt_cftoe((uint32_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], (int32_t)a[2], (int32_t)a[3]); break;
    case 0x4c4837u: r = (uint32_t)(uintptr_t)crt_cftof((uint32_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], (int32_t)a[2]); break;
    case 0x4c4915u: r = (uint32_t)(uintptr_t)crt_cftog((uint32_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], (int32_t)a[2], (int32_t)a[3]); break;
    case 0x4c49b0u: r = (uint32_t)(uintptr_t)crt_cftoe_g((uint32_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], (int32_t)a[2], (int32_t)a[3]); break;
    case 0x4c49d7u: r = (uint32_t)(uintptr_t)crt_cftof_g((uint32_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], (int32_t)a[2]); break;
    case 0x4c49fau: r = (uint32_t)(uintptr_t)crt_cfltcvt((uint32_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], (int32_t)a[2], (int32_t)a[3], (int32_t)a[4]); break;
    case 0x4c4a4bu: r = f->eax; crt_shift((uint8_t *)(uintptr_t)a[0], (int32_t)a[1]); break;
    case 0x4c20b4u: r = f->eax; crt_cfltcvt_init(); break;
    case 0x4c7fc1u: r = crt_fltin((uint8_t *)(uintptr_t)a[0]); break;
    case 0x4cca57u: r = (uint32_t)crt_zero_tail((uint32_t *)(uintptr_t)a[0], (int32_t)a[1]); break;
    case 0x4ccaa0u: r = (uint32_t)crt_inc_man((uint32_t *)(uintptr_t)a[0], (int32_t)a[1]); break;
    case 0x4ccaf6u: r = (uint32_t)crt_round_man((uint32_t *)(uintptr_t)a[0], (int32_t)a[1]); break;
    case 0x4ccb82u: r = f->eax; crt_copy_man((uint32_t *)(uintptr_t)a[0], (uint32_t *)(uintptr_t)a[1]); break;
    case 0x4ccb9du: r = f->eax; crt_fill_zero_man((uint32_t *)(uintptr_t)a[0]); break;
    case 0x4ccba9u: r = (uint32_t)crt_is_zero_man((uint32_t *)(uintptr_t)a[0]); break;
    case 0x4ccbc4u: r = f->eax; crt_shr_man((uint32_t *)(uintptr_t)a[0], (int32_t)a[1]); break;
    case 0x4ccc51u: r = (uint32_t)crt_ld12cvt((uint8_t *)(uintptr_t)a[0], (uint32_t *)(uintptr_t)a[1], (int32_t *)(uintptr_t)a[2]); break;
    case 0x4ccdbdu: r = (uint32_t)crt_ld12tod((uint8_t *)(uintptr_t)a[0], (uint32_t *)(uintptr_t)a[1]); break;
    case 0x4cce43u: r = f->eax; crt_fptostr((uint8_t *)(uintptr_t)a[0], (int32_t)a[1], a[2]); break;
    case 0x4ccebau: r = crt_fltout(a[0], a[1]); break;
    case 0x4ccf1eu: r = crt_dtold((uint32_t *)(uintptr_t)a[0], (uint32_t *)(uintptr_t)a[1]); break;
    case 0x4cdbbcu: r = (uint32_t)crt_strgtold12((uint8_t *)(uintptr_t)a[0], (const uint8_t **)(uintptr_t)a[1], (uint8_t *)(uintptr_t)a[2], (int32_t)a[3], (int32_t)a[4], (int32_t)a[5], (int32_t)a[6]); break;
    case 0x4cf11du: r = crt_addl(a[0], a[1], (uint32_t *)(uintptr_t)a[2]); break;
    case 0x4cf13eu: r = crt_add12((uint32_t *)(uintptr_t)a[0], (uint32_t *)(uintptr_t)a[1]); break;
    case 0x4cf19cu: r = f->eax; crt_shl12((uint32_t *)(uintptr_t)a[0]); break;
    case 0x4cf1cau: r = f->eax; crt_shr12((uint32_t *)(uintptr_t)a[0]); break;
    case 0x4cf1f7u: r = f->eax; crt_mtold12((int8_t *)(uintptr_t)a[0], (int32_t)a[1], (uint8_t *)(uintptr_t)a[2]); break;
    case 0x4cf2beu: r = (uint32_t)crt_i10_output(a[0], a[1], a[2], (int32_t)a[3], a[4], (uint8_t *)(uintptr_t)a[5]); break;
    case 0x4cf861u: r = f->eax; crt_ld12mul((uint8_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1]); break;
    case 0x4cfa81u: r = f->eax; crt_multtenpow12((uint8_t *)(uintptr_t)a[0], (int32_t)a[1], (int32_t)a[2]); break;
    case 0x4c2860u: r = (uint32_t)crt_atol((uint8_t *)(uintptr_t)a[0]); break;
    case 0x4c28ebu: r = (uint32_t)crt_atoi((uint8_t *)(uintptr_t)a[0]); break;
    case 0x4c28f6u: r = crt_srand(a[0]); break;
    case 0x4c3577u: r = f->eax; crt_qsort((uint8_t *)(uintptr_t)a[0], a[1], a[2], a[3]); break;
    case 0x4c36cbu: r = f->eax; crt_shortsort((uint8_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], a[2], a[3]); break;
    case 0x4c3719u: r = f->eax; crt_swap((uint8_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], a[2]); break;
    case 0x4c397au: r = (uint32_t)(uintptr_t)crt_strdup((uint8_t *)(uintptr_t)a[0]); break;
    case 0x4c2ba4u: r = f->eax; crt_splitpath((uint8_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], (uint8_t *)(uintptr_t)a[2], (uint8_t *)(uintptr_t)a[3], (uint8_t *)(uintptr_t)a[4]); break;
    case 0x4c918eu: r = (uint32_t)(uintptr_t)crt_mbsnbcpy((uint8_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], a[2]); break;
    case 0x4c407fu: r = crt_isalpha((int32_t)a[0]); break;
    case 0x4c40adu: r = crt_isdigit((int32_t)a[0]); break;
    case 0x4c40d5u: r = crt_isspace((int32_t)a[0]); break;
    case 0x4c40fdu: r = crt_isalnum((int32_t)a[0]); break;
    case 0x4c30dbu: r = crt_finite(a[0], a[1]); break;
    case 0x4c9218u: r = (uint32_t)crt_loctotime((int32_t)a[0], (int32_t)a[1], (int32_t)a[2], (int32_t)a[3], (int32_t)a[4], (int32_t)a[5], (int32_t)a[6]); break;
    case 0x4ceadbu: r = crt_ismbblead(a[0]); break;
    case 0x4ceaecu: r = crt_ismbbtype(a[0], a[1], a[2]); break;
    case 0x4ce551u: r = crt_strncnt((uint8_t *)(uintptr_t)a[0], a[1]); break;
    case 0x4c2dd3u: r = f->eax; crt_initterm((uint32_t *)(uintptr_t)a[0], (uint32_t *)(uintptr_t)a[1]); break;
    case 0x4c8060u: r = crt_strlen((uint8_t *)(uintptr_t)a[0]); break;
    case 0x4cad40u: r = (uint32_t)(uintptr_t)crt_strcpy((uint8_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1]); break;
    case 0x4cbac0u: r = (uint32_t)(uintptr_t)crt_strncpy((uint8_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], a[2]); break;
    case 0x4cc530u: r = (uint32_t)(uintptr_t)crt_memset((uint8_t *)(uintptr_t)a[0], a[1], a[2]); break;
    case 0x4c6c50u: r = (uint32_t)(uintptr_t)crt_memcpy((uint8_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], a[2]); break;
    case 0x4ccfe0u: r = (uint32_t)(uintptr_t)crt_memmove((uint8_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], a[2]); break;
    case 0x4c22adu: r = (uint32_t)(uintptr_t)crt_malloc(a[0]); break;
    case 0x4c2140u: r = f->eax; crt_free((void *)(uintptr_t)a[0]); break;
    case 0x4c453fu: r = (uint32_t)(uintptr_t)crt_calloc(a[0], a[1]); break;
    case 0x4c7dccu: r = (uint32_t)(uintptr_t)crt_realloc((void *)(uintptr_t)a[0], a[1]); break;
    case 0x4c7eecu: r = crt_msize((void *)(uintptr_t)a[0]); break;
    case 0x4c2132u: r = (uint32_t)(uintptr_t)crt_new(a[0]); break;
    case 0x4c20ecu: r = f->eax; crt_delete((void *)(uintptr_t)a[0]); break;
    case 0x4c22bfu: r = (uint32_t)(uintptr_t)crt_nh_malloc(a[0], a[1]); break;
    case 0x4c22ebu: r = (uint32_t)(uintptr_t)crt_heap_alloc(a[0]); break;
    case 0x4c5c1bu: r = crt_heap_init((int32_t)a[0]); break;
    case 0x4c5c57u: r = crt_sbh_heap_init(); break;
    case 0x4c5c95u: r = (uint32_t)(uintptr_t)crt_sbh_find_block((void *)(uintptr_t)a[0]); break;
    case 0x4c5cc0u: r = f->eax; crt_sbh_free_block((uint8_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1]); break;
    case 0x4c5febu: r = (uint32_t)(uintptr_t)crt_sbh_alloc_block((int32_t)a[0]); break;
    case 0x4c62f4u: r = (uint32_t)(uintptr_t)crt_sbh_alloc_new_region(); break;
    case 0x4c63a5u: r = (uint32_t)crt_sbh_alloc_new_group((uint8_t *)(uintptr_t)a[0]); break;
    case 0x4c64a0u: r = (uint32_t)crt_sbh_resize_block((uint8_t *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1], (int32_t)a[2]); break;
    case 0x405fc0u: r = text_drawn(f->ecx, a[0], a[1], a[2], a[3], a[4]); break;
    case 0x40b3b0u: r = movie_begin(a[0]); break;
    case 0x40b6d0u: r = wma_begin(a[0]); break;
    case 0x405650u: r = about_box(a[0], a[1], a[2], a[3]); break;
    case 0x466670u: r = f->eax; glyph_files(); break;
    case 0x403a80u: r = skin_blended(f->ecx, a[0]); break;
    case 0x403bb0u: r = skin_shader(f->ecx, a[0]); break;
    case 0x403cf0u: r = skin_indexed(f->ecx, a[0]); break;
    case 0x403e00u: r = skin_software(f->ecx, a[0]); break;
    case 0x404e40u: r = draw_indexed(f->ecx, a[0]); break;
    case 0x404fd0u: r = draw_software(f->ecx, a[0]); break;
    case 0x457c20u: r = f->eax; reset_457c20(); break;
    case 0x40b3a0u: r = game_window(); break;
    case 0x40b550u: r = f->eax; movie_free(); break;
    case 0x406130u: r = f->eax; font_free(f->ecx); break;
    case 0x465850u: r = f->eax; input_poll(); break;
    case 0x460000u: r = f->eax; key_file(a[0], (int32_t)a[1]); break;
    case 0x406230u: r = f->eax; font_name(); break;
    case 0x405ee0u: r = f->eax; font_gone(); break;
    case 0x4649e0u: r = exe_folder(); break;
    case 0x458a10u: r = loader_shop(); break;
    case 0x458a60u: r = loader_exchange(); break;
    case 0x458ab0u: r = loader_dungeon(); break;
    case 0x458b80u: r = loader_start_shop((int32_t)a[0]); break;
    case 0x458bc0u: r = loader_start_exchange((int32_t)a[0]); break;
    case 0x458c00u: r = loader_start_dungeon((int32_t)a[0]); break;
    case 0x46f060u: r = f->eax; line_thrown((int32_t)a[0]); break;
    case 0x430900u: r = (uint32_t)exchange_tick(); break;
    case 0x477180u: r = (uint32_t)dungeon_tick(); break;
    case 0x47de90u: r = f->eax; over_start(); break;
    case 0x47dec0u: r = f->eax; over_tick(); break;
    case 0x459130u: r = f->eax; scene_left(); break;
    case 0x45ab90u: r = f->eax; ending_tick(); break;
    case 0x45fdf0u: r = f->eax; shop_assets(); break;
    case 0x45fbd0u: r = f->eax; result_assets(); break;
    case 0x45fb00u: r = f->eax; over_assets(); break;
    case 0x45faf0u: r = f->eax; over_assets_free(); break;
    case 0x45f940u: r = f->eax; title_assets_free(); break;
    case 0x430e20u: r = shop_started(); break;
    case 0x477b50u: r = f->eax; dungeon_drawn(); break;
    case 0x47b5d0u: r = f->eax; r = (f->eax & ~0xffu) | never(); break;
    case 0x41faa0u: r = f->eax; ai_41faa0((uint8_t *)(uintptr_t)a[0]); break;
    case 0x41fa20u: r = f->eax; lord_struck((uint8_t *)(uintptr_t)a[0]); break;
    case 0x4015f0u: r = f->eax; stone_taken(); break;
    case 0x429e10u: r = (uint32_t)found_note(a[0], a[1]); break;
    case 0x429e40u: r = (uint32_t)found_is(a[0], a[1]); break;
    case 0x446ba0u: r = f->eax; kind_38_over(); break;
    case 0x44ad80u: r = f->eax; map_tick_9(); break;
    case 0x44ae80u: r = f->eax; foes_kept((int32_t)a[0], a[1], a[2]); break;
    case 0x44b150u: r = f->eax; map_tick_32(); break;
    case 0x44c000u: r = f->eax; map_tick_42(); break;
    case 0x44c750u: r = f->eax; map_tick_43(); break;
    case 0x44d540u: r = f->eax; keeper_tick(); break;
    case 0x44d7d0u: r = f->eax; lord_gone((int32_t)a[0]); break;
    case 0x44d990u: r = f->eax; map_tick_48(); break;
    case 0x451fc0u: r = f->eax; wraiths_kept(); break;
    case 0x476d60u: r = (uint32_t)dungeon_choice(); break;
    case 0x476d70u: r = f->eax; dungeon_menu_reset(); break;
    case 0x4308a0u: r = f->eax; list_menu_reset(); break;
    case 0x479500u: r = f->eax; keeper_stock(); break;
    case 0x470750u: r = f->eax; helper_3(a[0]); break;
    case 0x470930u: r = f->eax; helper_1(a[0]); break;
    case 0x470b20u: r = f->eax; helper_0(a[0]); break;
    case 0x470db0u: r = f->eax; helper_2(a[0]); break;
    case 0x471210u: r = f->eax; cast_voice(); break;
    case 0x443960u: r = f->eax; fish_put(a[0], a[1], a[2], a[3]); break;
    case 0x41c900u: r = f->eax; ai_41c900((uint8_t *)(uintptr_t)a[0]); break;
    case 0x41ef40u: r = f->eax; ai_41ef40((uint8_t *)(uintptr_t)a[0]); break;
    case 0x425920u: r = f->eax; ai_425920((uint8_t *)(uintptr_t)a[0]); break;
    case 0x426150u: r = f->eax; ai_426150((uint8_t *)(uintptr_t)a[0]); break;
    case 0x4273a0u: r = f->eax; ai_4273a0((uint8_t *)(uintptr_t)a[0]); break;
    case 0x4806e0u: r = (uint32_t)(uintptr_t)mat_mul((float *)(uintptr_t)a[0], (float *)(uintptr_t)a[1], (float *)(uintptr_t)a[2]); break;
    case 0x4809a9u: r = (uint32_t)(uintptr_t)mat_mul_transpose((float *)(uintptr_t)a[0], (float *)(uintptr_t)a[1], (float *)(uintptr_t)a[2]); break;
    case 0x480929u: r = (uint32_t)(uintptr_t)mat_transpose((float *)(uintptr_t)a[0], (float *)(uintptr_t)a[1]); break;
    case 0x480bf2u: r = (uint32_t)(uintptr_t)mat_inverse((float *)(uintptr_t)a[0], (float *)(uintptr_t)a[1], (float *)(uintptr_t)a[2]); break;
    case 0x480fb3u: r = (uint32_t)(uintptr_t)mat_scaling((float *)(uintptr_t)a[0], *(float *)&a[1], *(float *)&a[2], *(float *)&a[3]); break;
    case 0x481043u: r = (uint32_t)(uintptr_t)mat_translation((float *)(uintptr_t)a[0], *(float *)&a[1], *(float *)&a[2], *(float *)&a[3]); break;
    case 0x4810c1u: r = (uint32_t)(uintptr_t)mat_rotation_x((float *)(uintptr_t)a[0], *(float *)&a[1]); break;
    case 0x48115du: r = (uint32_t)(uintptr_t)mat_rotation_y((float *)(uintptr_t)a[0], *(float *)&a[1]); break;
    case 0x4811fau: r = (uint32_t)(uintptr_t)mat_rotation_z((float *)(uintptr_t)a[0], *(float *)&a[1]); break;
    case 0x48129cu: r = (uint32_t)(uintptr_t)mat_rotation_axis((float *)(uintptr_t)a[0], (float *)(uintptr_t)a[1], *(float *)&a[2]); break;
    case 0x4813b1u: r = (uint32_t)(uintptr_t)mat_rotation_quat((float *)(uintptr_t)a[0], (float *)(uintptr_t)a[1]); break;
    case 0x4817d4u: r = (uint32_t)(uintptr_t)mat_shadow((float *)(uintptr_t)a[0], (float *)(uintptr_t)a[1], (float *)(uintptr_t)a[2]); break;
    case 0x4815ebu: r = (uint32_t)(uintptr_t)mat_look_at((float *)(uintptr_t)a[0], (float *)(uintptr_t)a[1], (float *)(uintptr_t)a[2], (float *)(uintptr_t)a[3]); break;
    case 0x481733u: r = (uint32_t)(uintptr_t)mat_perspective((float *)(uintptr_t)a[0], *(float *)&a[1], *(float *)&a[2], *(float *)&a[3], *(float *)&a[4]); break;
    case 0x481edau: r = (uint32_t)(uintptr_t)quat_slerp((float *)(uintptr_t)a[0], (float *)(uintptr_t)a[1], (float *)(uintptr_t)a[2], *(float *)&a[3]); break;
    case 0x48211cu: r = (uint32_t)(uintptr_t)plane_normalize((float *)(uintptr_t)a[0], (float *)(uintptr_t)a[1]); break;
    case 0x482282u: r = (uint32_t)(uintptr_t)plane_from_point((float *)(uintptr_t)a[0], (float *)(uintptr_t)a[1], (float *)(uintptr_t)a[2]); break;
    case 0x47fdd7u: r = (uint32_t)(uintptr_t)vec_normalize((float *)(uintptr_t)a[0], (float *)(uintptr_t)a[1]); break;
    case 0x480049u: r = (uint32_t)(uintptr_t)vec_transform((float *)(uintptr_t)a[0], (float *)(uintptr_t)a[1], (float *)(uintptr_t)a[2]); break;
    case 0x4800e7u: r = (uint32_t)(uintptr_t)vec_transform_coord((float *)(uintptr_t)a[0], (float *)(uintptr_t)a[1], (float *)(uintptr_t)a[2]); break;
    case 0x4662a0u: r = win_main(a[0], a[1], a[2], a[3]); break;
    case 0x464a40u: r = window_make(a[0], a[1]); break;
    case 0x4653c0u: r = window_proc(a[0], a[1], a[2], a[3]); break;
    case 0x401130u: r = windows_note(); break;
    case 0x401150u: r = windows_back(); break;
    case 0x401000u: r = window_noted(a[0]); break;
    case 0x4010c0u: r = window_put_back(a[0]); break;
    case 0x464c90u: r = device_make(); break;
    case 0x464c30u: r = f->eax; camera_reset(); break;
    case 0x404030u: r = model_slot_init(f->ecx, a[0], a[1], a[2]); break;
    case 0x431280u: r = model_slots_init(a[0], a[1]); break;
    case 0x464fd0u: r = f->eax; input_make(); break;
    case 0x465220u: r = pad_found(a[0]); break;
    case 0x4652c0u: r = pad_axis_found(a[0]); break;
    case 0x465190u: r = input_drop(); break;
    case 0x465330u: r = all_drop(); break;
    case 0x4643b0u: r = f->eax; setting_save(a[0], a[1], (int32_t)a[2], a[3]); break;
    case 0x464730u: r = f->eax; settings_save(); break;
    case 0x465390u: r = f->eax; restart(); break;
    case 0x47b2d0u: r = f->eax; sound_make(); break;
    case 0x47c390u: r = f->eax; sound_unload(); break;
    case 0x47c460u: r = f->eax; sound_drop(); break;
    case 0x4c2cebu: r = f->eax; statics_init(); break;
    case 0x4617e0u: r = f->eax; fish_line((const char *)(uintptr_t)a[0], (int32_t)a[1]); break;
    case 0x478dd0u: r = f->eax; item_line((const char *)(uintptr_t)a[0], (int32_t)a[1]); break;
    case 0x463f30u: r = f->eax; clips_load(); break;
    case 0x4619a0u: r = f->eax; tables_load(); break;
    case 0x45d530u: r = f->eax; rng_seed(a[0]); break;
    case 0x457d00u: r = samples_reset(); break;
    case 0x4584f0u: r = f->eax; title_bits_reset(); break;
    case 0x4058b0u: r = f->eax; quads_reset(); break;
    case 0x457c40u: r = f->eax; world_reset(); break;
    case 0x4643f0u: r = f->eax; settings_load(); break;
    case 0x466470u: r = f->eax; slots_reset(); break;
    case 0x42ff30u: r = storage_size((const char *)(uintptr_t)a[0]); break;
    case 0x42fd70u: r = f->eax; storage_open(); break;
    case 0x466590u: r = f->eax; font_files_load(); break;
    case 0x410f10u: r = f->eax; effects_draw(); break;
    case 0x471280u: r = f->eax; her_tick(); break;
    case 0x4079f0u: r = f->eax; hud_draw(); break;
    case 0x43b020u: r = f->eax; shots_tick(); break;
    case 0x40d2e0u: r = f->eax; effects_tick(); break;
    case 0x40b8a0u: r = f->eax; effect_quads_fill(); break;
    case 0x438480u: r = (uint32_t)shot_hits(a[0]); break;
    case 0x447eb0u: r = f->eax; town_tick(); break;
    case 0x44b520u: r = f->eax; lesson_next(); break;
    case 0x44b550u: r = f->eax; lesson_talked(); break;
    case 0x44b5b0u: r = f->eax; lesson_cleared(); break;
    case 0x44b610u: r = f->eax; lesson_0(); break;
    case 0x44b640u: r = f->eax; lesson_1(); break;
    case 0x44b670u: r = f->eax; lesson_2(); break;
    case 0x44b6a0u: r = f->eax; lesson_3(); break;
    case 0x44b6e0u: r = f->eax; lesson_4(); break;
    case 0x44b710u: r = f->eax; lesson_5(); break;
    case 0x44b740u: r = f->eax; lesson_6(); break;
    case 0x46e9d0u: r = f->eax; lying_taken(); break;
    case 0x46fb00u: r = f->eax; pair_clip(a[0], a[1]); break;
    case 0x471060u: r = f->eax; light_hit((int32_t)a[0]); break;
    case 0x471170u: r = f->eax; thrown_tick(a[0]); break;
    case 0x446ad0u: r = f->eax; marks_stood(); break;
    case 0x407670u: r = f->eax; name_show(a[0], a[1]); break;
    case 0x407770u: r = f->eax; bubble_at(a[0], a[1]); break;
    case 0x407790u: r = (uint32_t)bubble_read(); break;
    case 0x447d80u: r = (uint32_t)field_9dbe614(); break;
    case 0x4566c0u: r = f->eax; summon_count(); break;
    case 0x4678b0u: r = f->eax; clear_9e6f6e8(); break;
    case 0x4011f0u: r = f->eax; hidden_4(); break;
    case 0x401240u: r = f->eax; hidden_23(); break;
    case 0x4012e0u: r = f->eax; hidden_14_15(); break;
    case 0x401380u: r = f->eax; hidden_12(); break;
    case 0x4015a0u: r = f->eax; hidden_44(); break;
    case 0x41bb30u: r = f->eax; clip_to(a[0], a[1]); break;
    case 0x420f00u: r = f->eax; jelly_arm(a[0], (int32_t)a[1]); break;
    case 0x420f70u: r = f->eax; jelly_struck(a[0]); break;
    case 0x421740u: r = f->eax; wyvern_struck(a[0]); break;
    case 0x424b70u: r = f->eax; crab_struck(a[0]); break;
    case 0x429dc0u: r = (uint32_t)held_by(a[0]); break;
    case 0x4237f0u: r = f->eax; still_struck(a[0]); break;
    case 0x438360u: r = (uint32_t)chest_holds((int32_t)a[0]); break;
    case 0x446760u: r = (uint32_t)lying_put(a[0], a[1], a[2], a[3], a[4]); break;
    case 0x446d70u: r = (uint32_t)found_before((int32_t)a[0]); break;
    case 0x446da0u: r = f->eax; found_hidden(); break;
    case 0x447440u: r = f->eax; warp_arm(a[0], a[1], a[2], a[3], a[4], a[5]); break;
    case 0x4554f0u: r = f->eax; shade_fell((const int32_t *)(uintptr_t)a[0]); break;
    case 0x479510u: r = f->eax; shop_open(a[0]); break;
    case 0x437ef0u: r = f->eax; chest_opened(a[0]); break;
    case 0x4567e0u: r = f->eax; showdown_tick(); break;
    case 0x454db0u: r = f->eax; palace_gate_tick(); break;
    case 0x4558b0u: r = f->eax; shades_tick(); break;
    case 0x455f70u: r = f->eax; last_stair_tick(); break;
    case 0x44e070u: r = f->eax; crab_tick(); break;
    case 0x453e30u: r = f->eax; storm_brood(); break;
    case 0x453840u: r = f->eax; tempest_tick(); break;
    case 0x453f50u: r = f->eax; wyvern_tick(); break;
    case 0x447600u: r = f->eax; golem_tick(); break;
    case 0x44de20u: r = f->eax; lord_brood(); break;
    case 0x446dd0u: r = f->eax; lord_beaten(); break;
    case 0x43f260u: r = f->eax; lord_room_set(); break;
    case 0x4512f0u: r = f->eax; ledge_path_tick(); break;
    case 0x44e7c0u: r = f->eax; stone_lord_tick(); break;
    case 0x451970u: r = f->eax; spirit_room_tick(); break;
    case 0x452bb0u: r = f->eax; terraces_tick(); break;
    case 0x457990u: r = f->eax; ascent_tick(); break;
    case 0x44f600u: r = f->eax; worm_hall_tick(); break;
    case 0x44fbe0u: r = f->eax; ambush_tick(); break;
    case 0x454480u: r = f->eax; cloister_tick(); break;
    case 0x4505f0u: r = f->eax; far_shore_tick(); break;
    case 0x453180u: r = f->eax; garden_tick(); break;
    case 0x454980u: r = f->eax; crates_tick(); break;
    case 0x44ed30u: r = f->eax; nest_hall_tick(); break;
    case 0x4501a0u: r = f->eax; nine_marks_tick(); break;
    case 0x4522d0u: r = f->eax; nest_bridge_tick(); break;
    case 0x449b80u: r = f->eax; ruin_hall_tick(); break;
    case 0x44a010u: r = f->eax; ruin_gate_tick(); break;
    case 0x4494b0u: r = f->eax; plains_tick(); break;
    case 0x44b7c0u: r = f->eax; meadow_tick(); break;
    case 0x44bd90u: r = f->eax; meadow_stock(); break;
    case 0x441450u: r = f->eax; shot_spawn(a[0], (int32_t)a[1], (int32_t)a[2]); break;
    case 0x46fb50u: r = f->eax; lasting_start((int32_t)a[0]); break;
    case 0x46fbb0u: r = (uint32_t)spell_cast((int32_t)a[0], (int32_t)a[1]); break;
    case 0x46ce40u: r = f->eax; her_walk(); break;
    case 0x46cdb0u: r = (uint32_t)footing(u2f(a[0]), u2f(a[1]), u2f(a[2]), u2f(a[3]), u2f(a[4]), u2f(a[5]), a[6]); break;
    case 0x46ca00u: r = (uint32_t)kept_outside((const float *)(uintptr_t)a[0], u2f(a[1]), u2f(a[2])); break;
    case 0x470630u: r = (uint32_t)aimed_at(); break;
    case 0x42fc80u: r = (uint32_t)both_sides(a); break;
    case 0x42fcf0u: r = (uint32_t)side_of(u2f(a[0]), u2f(a[1]), u2f(a[2]), u2f(a[3]), u2f(a[4]), u2f(a[5])); break;
    case 0x442580u: r = f->eax; shot_thrown((int32_t)a[0], a[1], a[2], a[3], u2f(a[4])); break;
    case 0x404ae0u: r = (uint32_t)mesh_shaded(f->ecx, a[0]); break;
    case 0x4013d0u: r = f->eax; map_talk_tick(); break;
    case 0x407830u: r = f->eax; gauge_frame_draw(u2f(a[0]), u2f(a[1]), u2f(a[2]), u2f(a[3])); break;
    case 0x46eab0u: r = (uint32_t)actor_sighted(a[0], (float *)(uintptr_t)a[1], (int32_t)a[2]); break;
    case 0x46ecc0u: r = (uint32_t)spell_line(); break;
    case 0x42fb10u: r = (uint32_t)segments_cross((const uint32_t *)(uintptr_t)a[0], (const uint32_t *)(uintptr_t)a[1]); break;
    case 0x45b270u: r = f->eax; event_draw(); break;
    case 0x405bc0u: r = f->eax; quad_add_whole((float *)(uintptr_t)a[0], (const float *)(uintptr_t)a[1], a[2], a[3]); break;
    case 0x459a90u: r = f->eax; pause_blur(); break;
    case 0x401640u: r = f->eax; view_made(); break;
    case 0x43e790u: r = f->eax; camera_tick(); break;
    case 0x401a30u: r = f->eax; part_pose(f->ecx, u2f(a[0]), u2f(a[1]), u2f(a[2])); break;
    case 0x405160u: r = mesh_show(f->ecx, a[0]); break;
    case 0x404720u: r = mesh_plain(f->ecx, a[0]); break;
    case 0x404790u: r = mesh_skinned(f->ecx, a[0]); break;
    case 0x404570u: r = (uint32_t)model_pose(f->ecx, a[0], a[1], a[2]); break;
    case 0x4052a0u: r = (uint32_t)model_place(f->ecx, (int32_t)a[0]); break;
    case 0x4054f0u: r = (uint32_t)model_show(f->ecx); break;
    case 0x4051f0u: r = (uint32_t)parts_show(f->ecx, a[0], a[1]); break;
    case 0x404680u: r = (uint32_t)frame_matrices(f->ecx, a[0]); break;
    case 0x4046e0u: r = (uint32_t)frame_cleared(f->ecx); break;
    case 0x405290u: r = f->eax; pose_actor(a[0]); break;
    case 0x40f850u: r = f->eax; drops_draw(); break;
    case 0x410ed0u: r = f->eax; bound_reset(); break;
    case 0x410ee0u: r = f->eax; bound_texture(a[0]); break;
    case 0x4360f0u: r = f->eax; actors_draw(); break;
    case 0x434af0u: r = f->eax; shadows_draw(); break;
    case 0x40b880u: r = f->eax; quad_shade(a[0], a[1]); break;
    case 0x432780u: r = f->eax; water_draw(); break;
    case 0x406ca0u: r = f->eax; sun_draw(); break;
    case 0x4069f0u: r = f->eax; flare_draw(); break;
    case 0x478910u: r = f->eax; view_kept(); break;
    case 0x478a70u: r = f->eax; view_set((const uint32_t *)(uintptr_t)a[0], (const uint32_t *)(uintptr_t)a[1]); break;
    case 0x478c80u: r = (uint32_t)on_screen(a[0], a[1], a[2], a[3]); break;
    case 0x478d70u: r = f->eax; projected(a[0], a[1], a[2]); break;
    case 0x478d00u: r = f->eax; view_scale(a[0]); break;
    case 0x431ad0u: r = f->eax; actor_model_draw(a[0]); break;
    case 0x478b10u: r = (uint32_t)in_sight(u2f(a[0]), u2f(a[1]), u2f(a[2]), u2f(a[3])); break;
    case 0x4346d0u: r = f->eax; sheet_draw(a[0], (int32_t)a[1], (int32_t)a[2], a[3], a[4]); break;
    case 0x432330u: r = f->eax; party_draw(); break;
    case 0x433a60u: r = f->eax; objects_draw((int32_t)a[0]); break;
    case 0x434000u: r = f->eax; field_draw(); break;
    case 0x433fe0u: r = (uint32_t)walkers_draw_0(); break;
    case 0x433ff0u: r = (uint32_t)walkers_draw_1(); break;
    case 0x432f10u: r = f->eax; light_set(); break;
    case 0x432ea0u: r = f->eax; light_again(); break;
    case 0x4332f0u: r = f->eax; map_draw(); break;
    case 0x433790u: r = f->eax; map_draw_clear(); break;
    case 0x431340u: r = f->eax; map_blend((int32_t)a[0]); break;
    case 0x431410u: r = f->eax; map_states(); break;
    case 0x431480u: r = f->eax; map_material((int32_t)a[0]); break;
    case 0x431690u: r = f->eax; mesh_draw(a[0]); break;
    case 0x431780u: r = f->eax; sort_pairs((int32_t *)(uintptr_t)a[0], (int32_t *)(uintptr_t)a[1], (int32_t)a[2]); break;
    case 0x4317f0u: r = f->eax; flat_actors_draw(); break;
    case 0x42e000u: r = (uint32_t)map_parts(); break;
    case 0x479b50u: r = (uint32_t)shop_tick(); break;
    case 0x479570u: r = f->eax; shop_restock((int32_t)a[0]); break;
    case 0x4798a0u: r = f->eax; shop_say((int32_t)a[0], (int32_t)a[1]); break;
    case 0x46e6a0u: r = (uint32_t)item_room((int32_t)a[0]); break;
    case 0x47a6d0u: r = f->eax; shop_draw(); break;
    case 0x467be0u: r = f->eax; prologue_draw(); break;
    case 0x47d3e0u: r = f->eax; title_screen_draw(); break;
    case 0x477b60u: r = f->eax; map_list_draw(); break;
    case 0x4072a0u: r = f->eax; equip_box_draw((int32_t)a[0], (int32_t)a[1], (int32_t)a[2]); break;
    case 0x477800u: r = f->eax; map_teller_tick(); break;
    case 0x46b230u: r = f->eax; item_page_draw(); break;
    case 0x469da0u: r = f->eax; equip_page_draw(); break;
    case 0x46a9b0u: r = f->eax; magic_page_draw(); break;
    case 0x46ac10u: r = f->eax; options_page_draw(); break;
    case 0x46ae90u: r = f->eax; fish_page_draw(); break;
    case 0x46ba50u: r = f->eax; pause_menu_draw(); break;
    case 0x466ee0u: r = glyph_get(a[0]); break;
    case 0x467330u: {                                /* 22 stack arguments, more than a frame keeps: from the stack */
        const uint32_t *q = (const uint32_t *)(uintptr_t)(f->esp + 4);
        r = glyph_tga(q[0], (int32_t)q[1], (int32_t)q[2], (int32_t)q[15], (int32_t)q[16], (int32_t)q[18], (int16_t)q[19], q[20], q[21]);
        break;
    }
    case 0x457d60u: r = f->eax; dbg_draw(); break;
    case 0x468fd0u: r = f->eax; menu_page_1(); break;
    case 0x46b690u: r = f->eax; window_frame(a[0], a[1], a[2], a[3]); break;
    case 0x430af0u: r = f->eax; exchange_draw(); break;
    case 0x430e30u: r = f->eax; map_teller_draw(); break;
    case 0x459790u: r = f->eax; fade_over_draw(); break;
    case 0x458320u: r = f->eax; counter_draw(); break;
    case 0x478690u: r = f->eax; worldmap_draw(a[0]); break;
    case 0x468e10u: r = f->eax; menu_page_2(); break;
    case 0x468b30u: r = f->eax; menu_page_3(); break;
    case 0x4616f0u: r = f->eax; screen_release(); break;
    case 0x466d00u: r = f->eax; f->r_st0 = text_draw(a[0], a[1], a[2], a[3], a[4]); break;
    case 0x4676e0u: r = f->eax; f->r_st0 = text_shown(a[0], a[1], a[2], a[3], a[4], (int32_t)a[5]); break;
    case 0x405980u: r = f->eax; quad_add((float *)(uintptr_t)a[0], (const float *)(uintptr_t)a[1], a[2], a[3]); break;
    case 0x4058d0u: r = f->eax; quad_add_mirrored((float *)(uintptr_t)a[0], (const float *)(uintptr_t)a[1], a[2], a[3]); break;
    case 0x405910u: r = f->eax; quad_add_pixels((const float *)(uintptr_t)a[0], (const float *)(uintptr_t)a[1], a[2], a[3]); break;
    case 0x407160u: r = f->eax; quad_turned((const float *)(uintptr_t)a[0], (const uint32_t *)(uintptr_t)a[1], a[2]); break;
    case 0x467550u: r = f->eax; text_centred(a[0], a[1], a[2], a[3], a[4]); break;
    case 0x40a750u: r = (uint32_t)text_revealed(a[0], a[1], a[2], a[3], a[4], (int32_t)a[5]); break;
    case 0x464f40u: r = f->eax; wide_texture(); break;
    case 0x464f90u: r = f->eax; small_texture(); break;
    case 0x405e00u: r = f->eax; quad_flush(); break;
    case 0x4060d0u: r = (uint32_t)text_at(a[0], a[1], a[2], a[3], a[4], a[5]); break;
    case 0x4063d0u: r = f->eax; font_size(); break;
    case 0x406880u: r = f->eax; target_back(); break;
    case 0x4068d0u: r = f->eax; target_take(); break;
    case 0x42a1d0u: r = (uint32_t)pair_listed(a[0], a[1]); break;
    case 0x4307f0u: r = f->eax; arrow_draw(); break;
    case 0x430df0u: r = f->eax; speech_reset(); break;
    case 0x4467c0u: r = f->eax; number_digits(a[0], a[1], a[2], a[3], (int32_t)a[4]); break;
    case 0x4469b0u: r = f->eax; popup_add(a[0], a[1], a[2], a[3], a[4]); break;
    case 0x4473a0u: r = f->eax; partner_hit(a[0]); break;
    case 0x44b770u: r = (uint32_t)map_kind_1_open(); break;
    case 0x45e190u: r = f->eax; table_9e0cf38_clear(); break;
    case 0x459960u: r = f->eax; pause_wash(); break;
    case 0x464ec0u: r = (uint32_t)screen_textures(); break;
    case 0x477430u: r = (uint32_t)worldmap_shuffle(); break;
    case 0x477510u: r = (uint32_t)worldmap_music(); break;
    case 0x479060u: r = f->eax; slot_336c_clear(); break;
    case 0x479a40u: r = f->eax; banner_draw(); break;
    case 0x47c640u: r = (uint32_t)value_5319d4(a[0]); break;
    case 0x47d2e0u: r = f->eax; draw_states(); break;
    case 0x47e040u: r = f->eax; leave_menu_draw(); break;
    case 0x446bd0u: r = save_place(a[0], a[1], a[2]); break;
    case 0x44b4a0u: r = f->eax; map_kind_1_reset(); break;
    case 0x44ad00u: r = f->eax; map_kind_9(); break;
    case 0x44afc0u: r = f->eax; map_kind_16(); break;
    case 0x451c50u: r = f->eax; map_kind_24(); break;
    case 0x44b0f0u: r = f->eax; map_kind_32(); break;
    case 0x44b2b0u: r = f->eax; map_kind_41(); break;
    case 0x44bf60u: r = f->eax; map_kind_42(); break;
    case 0x44c5d0u: r = f->eax; map_kind_43(); break;
    case 0x44c9f0u: r = f->eax; map_kind_44(); break;
    case 0x44cd60u: r = f->eax; map_kind_45(); break;
    case 0x44d100u: r = f->eax; map_kind_46(); break;
    case 0x44d450u: r = f->eax; map_kind_47(); break;
    case 0x452150u: r = f->eax; map_kind_26(); break;
    case 0x4525b0u: r = f->eax; map_kind_27(); break;
    case 0x452980u: r = f->eax; map_kind_28(); break;
    case 0x452e60u: r = f->eax; map_kind_29(); break;
    case 0x453350u: r = f->eax; map_kind_30(); break;
    case 0x453710u: r = f->eax; map_kind_31(); break;
    case 0x4542d0u: r = f->eax; map_kind_34(); break;
    case 0x4547f0u: r = f->eax; map_kind_35(); break;
    case 0x454ba0u: r = f->eax; map_kind_36(); break;
    case 0x455540u: r = f->eax; map_kind_37(); break;
    case 0x455d40u: r = f->eax; map_kind_38(); break;
    case 0x457940u: r = f->eax; map_kind_40(); break;
    case 0x447db0u: r = f->eax; map_kind_0(); break;
    case 0x449340u: r = f->eax; map_kind_1(); break;
    case 0x449a00u: r = f->eax; map_kind_2(); break;
    case 0x449e10u: r = f->eax; map_kind_3(); break;
    case 0x44a2c0u: r = f->eax; map_kind_4(); break;
    case 0x44a630u: r = f->eax; map_kind_6(); break;
    case 0x44a9a0u: r = f->eax; map_kind_7(); break;
    case 0x4474d0u: r = f->eax; map_kind_8(); break;
    case 0x44eb60u: r = f->eax; map_kind_10(); break;
    case 0x44f020u: r = f->eax; map_kind_11(); break;
    case 0x44f460u: r = f->eax; map_kind_12(); break;
    case 0x44f9c0u: r = f->eax; map_kind_13(); break;
    case 0x450020u: r = f->eax; map_kind_14(); break;
    case 0x44df40u: r = f->eax; map_kind_15(); break;
    case 0x450460u: r = f->eax; map_kind_18(); break;
    case 0x450870u: r = f->eax; map_kind_19(); break;
    case 0x450d20u: r = f->eax; map_kind_20(); break;
    case 0x451160u: r = f->eax; map_kind_21(); break;
    case 0x451780u: r = f->eax; map_kind_22(); break;
    case 0x44e700u: r = f->eax; map_kind_23(); break;
    case 0x453f10u: r = f->eax; map_kind_33(); break;
    case 0x4566d0u: r = f->eax; map_kind_39(); break;
    case 0x458cb0u: r = f->eax; loading_draw(); break;
    case 0x40ade0u: r = f->eax; player_rings_draw(); break;
    case 0x40b0d0u: r = f->eax; item_box_draw(); break;
    case 0x40a800u: r = f->eax; speech_draw(); break;
    case 0x41b280u: r = f->eax; staff_draw(); break;
    case 0x45f650u: r = f->eax; shared_textures_load(); break;
    case 0x42a210u: r = f->eax; actor_hurt((uint8_t *)(uintptr_t)a[0], (int32_t)a[1], (int32_t)a[2], (int32_t)a[3]); break;
    case 0x46f950u: r = f->eax; player_hurt((int32_t)a[0]); break;
    case 0x46e510u: r = f->eax; player_heal((int32_t)a[0], (int32_t)a[1]); break;
    case 0x46e5b0u: r = (uint32_t)player_grow((int32_t)a[0]); break;
    case 0x446a20u: r = f->eax; number_show(a[0], a[1], a[2], (int32_t)a[3], (int32_t)a[4]); break;
    case 0x46e700u: r = (uint32_t)item_add((int32_t)a[0]); break;
    case 0x429e80u: r = f->eax; map_actors(); break;
    case 0x4249a0u: r = f->eax; paths_tick(); break;
    case 0x424940u: r = f->eax; path_start(a[0]); break;
    case 0x45b260u: r = (uint32_t)loader_busy(); break;
    case 0x45f9c0u: r = (uint32_t)load_scene_2(); break;
    case 0x45fef0u: r = (uint32_t)load_scene_7(); break;
    case 0x45abf0u: r = (uint32_t)title_draw(); break;
    case 0x476d50u: r = f->eax; pair_9e88928_reset(); break;
    case 0x40adc0u: r = f->eax; player_overlay((int32_t)a[0]); break;
    case 0x40b080u: r = f->eax; item_notice((int32_t)a[0]); break;
    case 0x407760u: r = f->eax; value_57cde8(a[0]); break;
    case 0x4788e0u: r = f->eax; scene_8_draw(); break;
    case 0x4413c0u: r = f->eax; camera_set(); break;
    case 0x401290u: r = f->eax; down_notice(); break;
    case 0x47c650u: r = f->eax; title_menu_tick(); break;
    case 0x45a180u: r = f->eax; frame_draw(); break;
    case 0x423ff0u: r = f->eax; ai_423ff0((uint8_t *)(uintptr_t)a[0]); break;
    case 0x423800u: r = f->eax; ai_423800((uint8_t *)(uintptr_t)a[0]); break;
    case 0x4217e0u: r = f->eax; ai_4217e0((uint8_t *)(uintptr_t)a[0]); break;
    case 0x421040u: r = f->eax; ai_421040((uint8_t *)(uintptr_t)a[0]); break;
    case 0x4278c0u: r = f->eax; ai_4278c0((uint8_t *)(uintptr_t)a[0]); break;
    case 0x422db0u: r = f->eax; ai_422db0((uint8_t *)(uintptr_t)a[0]); break;
    case 0x424c00u: r = f->eax; ai_424c00((uint8_t *)(uintptr_t)a[0]); break;
    case 0x41d2e0u: r = f->eax; ai_41d2e0((uint8_t *)(uintptr_t)a[0]); break;
    case 0x42d220u: r = f->eax; actors_run(); break;
    case 0x420dd0u: r = f->eax; clips_fade((uint8_t *)(uintptr_t)a[0], (int32_t)a[1], (int32_t)a[2], (int32_t)a[3], (int32_t)a[4]); break;
    case 0x422b00u: r = f->eax; ai_422b00((uint8_t *)(uintptr_t)a[0]); break;
    case 0x46ec70u: r = f->eax; notice((int32_t)a[0], (int32_t)a[1]); break;
    case 0x446e40u: r = f->eax; scene_lift(); break;
    case 0x4556b0u: r = f->eax; scene_arrival(); break;
    case 0x446ff0u: r = f->eax; scene_map(); break;
    case 0x41bb80u: r = f->eax; actors_animate(); break;
    case 0x4406b0u: r = f->eax; map_tick(); break;
    case 0x447bd0u: r = f->eax; fall_check(); break;
    case 0x446c10u: r = f->eax; map_done(); break;
    case 0x46e770u: r = f->eax; pickup_take((int32_t)a[0]); break;
    case 0x440890u: r = f->eax; field_step(); break;
    case 0x42e900u: r = f->eax; tri_set((void *)(uintptr_t)a[0], (int32_t)a[1], (int32_t)a[2], (int32_t)a[3]); break;
    case 0x42e380u: r = f->eax; tris_build((int32_t)a[0], (int32_t)a[1]); break;
    case 0x45e6d0u: r = (uint32_t)collision_load((const char *)(uintptr_t)a[0], (int32_t)a[1]); break;
    case 0x460750u: r = f->eax; map_load(); break;
    case 0x42e040u: r = f->eax; meshes_reset(); break;
    case 0x42df80u: r = f->eax; chars_used((int32_t *)(uintptr_t)a[0]); break;
    case 0x4604f0u: r = f->eax; floor_mask((const char *)(uintptr_t)a[0]); break;
    case 0x4465a0u: r = (uint32_t)object_place((const uint32_t *)(uintptr_t)a[0], (const uint32_t *)(uintptr_t)a[1], a[2], (int32_t)a[3]); break;
    case 0x43a990u: r = f->eax; objects_tick(); break;
    case 0x42e060u: r = f->eax; map_markers(); break;
    case 0x40d2c0u: r = f->eax; records_9ce2834_reset(); break;
    case 0x40b0a0u: r = f->eax; timer_57ce0c_reset(); break;
    case 0x437740u: r = map_start(); break;
    case 0x43f250u: r = boss_end_reset(); break;
    case 0x401170u: r = kills_reset(); break;
    case 0x40d250u: r = records_reset(); break;
    case 0x407020u: r = f->eax; bubble_reset(); break;
    case 0x41b760u: r = actors_reset(); break;
    case 0x45efa0u: r = (uint32_t)map_mesh_load((uint32_t *)(uintptr_t)a[0], (const char *)(uintptr_t)a[1]); break;
    case 0x4016c0u: r = mesh_init(f->ecx); break;
    case 0x402270u: r = frame_add_mesh(f->ecx, a[0]); break;
    case 0x4027a0u: r = tree_add_anim(f->ecx, a[0]); break;
    case 0x4021b0u: r = frame_find(f->ecx, a[0]); break;
    case 0x403ef0u: r = (uint32_t)mesh_skin(f->ecx, a[0]); break;
    case 0x402ed0u: r = (uint32_t)mesh_load(f->ecx, a[0], a[1], a[2]); break;
    case 0x45e4b0u: r = f->eax; texture_load(a[0], (const char *)(uintptr_t)a[1]); break;
    case 0x402230u: r = frame_add_child(f->ecx, a[0]); break;
    case 0x4027c0u: r = tree_find(f->ecx, a[0]); break;
    case 0x402bf0u: r = (uint32_t)xobj_parse(f->ecx, a[0], a[1], a[2], a[3]); break;
    case 0x4033b0u: r = (uint32_t)xobj_animset(f->ecx, a[0], a[1], a[2], a[3]); break;
    case 0x403540u: r = (uint32_t)xobj_anim(f->ecx, a[0], a[1], a[2], a[3]); break;
    case 0x402280u: r = (uint32_t)frame_sum(f->ecx, a[0], a[1], a[2]); break;
    case 0x4023f0u: r = (uint32_t)frame_farthest(f->ecx, a[0], a[1], a[2]); break;
    case 0x4040a0u: r = (uint32_t)model_shaders(f->ecx); break;
    case 0x402820u: r = (uint32_t)model_open(f->ecx, a[0]); break;
    case 0x402750u: r = tree_init(f->ecx); break;
    case 0x401820u: r = frame_init(f->ecx); break;
    case 0x402b60u: r = (uint32_t)frame_bind_bones(f->ecx, a[0]); break;
    case 0x405620u: r = model_drop_tree(f->ecx); break;
    case 0x402580u: r = (uint32_t)tree_bounds(f->ecx); break;
    case 0x429d00u: golem_brood(); r = f->eax; break;
    case 0x428d60u: ai_428d60((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x429410u: ai_429410((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x4290d0u: ai_4290d0((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x4295a0u: ai_4295a0((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x443b50u: effect_spawn((const uint8_t *)(uintptr_t)a[0], u2f(a[1]), u2f(a[2]), u2f(a[3]), (int32_t)a[4], u2f(a[5]), (int32_t)a[6]); r = f->eax; break;
    case 0x4426c0u: shots_spawn((uint8_t *)(uintptr_t)a[0], (int32_t)a[1], (int32_t)a[2]); r = f->eax; break;
    case 0x441440u: r = (uint32_t)shot_serial(); break;
    case 0x41b8b0u: r = A(actor_slot()); break;
    case 0x41de00u: r = A(actor_spawn(a[0], a[1], a[2], (int32_t)a[3])); break;
    case 0x41bce0u: ai_41bce0((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x41bec0u: ai_41bec0((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x428680u: ai_428680((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x428970u: ai_428970((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x41f380u: ai_41f380((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x41c0c0u: ai_41c0c0((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x426800u: ai_426800((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x426c70u: ai_426c70((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x426ef0u: ai_426ef0((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x41e610u: ai_41e610((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    case 0x41df10u: ai_41df10((uint8_t *)(uintptr_t)a[0]); r = f->eax; break;
    default: {
        evt_cmd_fn c = evt_cmd(h->va);
        if (!c) rh_fatal("run_gen: %08x", h->va);
        r = c((int32_t)a[0], (int32_t)a[1]);
    }
    }
    gc_pop();
    f->r_eax = r;
}
static void post_gen(hframe *f)
{
    if (f->aux[0] && host_effects(f)) { char why[64]; rh_fs_post(NULL, NULL, why, sizeof why); f->aux[0] = 0; }
    if (!f->aux[0]) { f->h->skipped++; return; }
    uint32_t r = f->r_eax;
    const double st = f->r_st0;
    char why[256];
    int d = rh_fs_post(run_gen, f, why, sizeof why);
    const double pst = f->r_st0;
    f->r_st0 = st;
    if (d < 0) { f->h->skipped++; return; }
    if (d) diverged(f->h, "%s", why);
    else if (!f->h->noeax && f->r_eax != r) diverged(f->h, "eax retail %08x port %08x", r, f->r_eax);
    else if (f->h->fret && memcmp(&pst, &st, 8)) diverged(f->h, "st0 retail %.17g port %.17g", st, pst);
    f->r_eax = r;
}
static void rep_gen(hframe *f) { run_gen(f); }
/* D3DX's matrix functions: what they write is mostly on the caller's stack, which a full-state shadow neither compares nor rolls back (and
 * out may be the input: the second run would take the first one's result). So: the block at out, put back, run again, every bit. */
static int math_out(uint32_t va)                     /* dwords at a[0] */
{
    return va == 0x47fdd7u || va == 0x4800e7u ? 3 : va == 0x480049u || va == 0x48211cu || va == 0x482282u || va == 0x481edau ? 4 : 16;
}
static void pre_math(hframe *f)
{
    memcpy(f->aux, (const void *)(uintptr_t)f->a[0], 4u * (uint32_t)math_out(f->h->va));
    if (f->h->va == 0x480bf2u && f->a[1]) f->aux[16] = G32(f->a[1]);                     /* the determinant */
}
static void post_math(hframe *f)
{
    uint32_t *o = (uint32_t *)(uintptr_t)f->a[0], r[17] = { 0 }, p[17] = { 0 }, eax = f->r_eax;
    const int n = math_out(f->h->va), det = f->h->va == 0x480bf2u && f->a[1];
    memcpy(r, o, 4u * (uint32_t)n); if (det) r[16] = G32(f->a[1]);
    memcpy(o, f->aux, 4u * (uint32_t)n); if (det) G32(f->a[1]) = f->aux[16];
    run_gen(f);
    memcpy(p, o, 4u * (uint32_t)n); if (det) p[16] = G32(f->a[1]);
    memcpy(o, r, 4u * (uint32_t)n); if (det) G32(f->a[1]) = r[16];
    int k = 0;
    while (k < 17 && r[k] == p[k]) k++;
    if (k < 17 || f->r_eax != eax) diverged(f->h, "eax %08x / %08x, dword %d retail %08x port %08x", eax, f->r_eax, k, k < 17 ? r[k] : 0, k < 17 ? p[k] : 0);
    f->r_eax = eax;
}
/* 0x405fc0 (the other text routine, through D3DX's font) makes a GDI font a call and draws with GDI objects D3DX keeps. A full-state shadow
 * rolls memory back, not those: a second run left the CRT heap and the end state different, also with the font calls themselves replayed
 * (2026-12-19, both font scenarios). So a call in which retail made a font is never run twice: skipped, and counted as skipped. The replaced
 * runs of the font scenarios cover that path (end state = pure). The stub jumps straight on: nothing extra below ESP. */
volatile uint32_t g_fonts_made __attribute__((used));
void *g_font_real __attribute__((used));
static void __attribute__((naked)) font_stub(void) { __asm__("incl _g_fonts_made\n\tjmp *_g_font_real"); }
static void font_count_install(void) { g_font_real = iat_lookup("CreateFontA"); iat_override("CreateFontA", (void *)font_stub); }
static void pre_font(hframe *f) { pre_fs(f); f->aux[8] = g_fonts_made; }
static void post_font(hframe *f)
{
    if (f->aux[0] && g_fonts_made != f->aux[8]) { char why[64]; rh_fs_post(NULL, NULL, why, sizeof why); f->aux[0] = 0; }
    post_gen(f);
}
/* FUN_00405980 / FUN_004058d0 scale the caller's rectangle in place, on retail's STACK: saved, put back for the port's run, compared here
 * (2026-12-19: the first shadow scaled it twice and reported every call) */
static void pre_quad(hframe *f) { pre_fs(f); memcpy(&f->aux[4], (const void *)(uintptr_t)f->a[0], 16);   /* aux 0 .. 3: pre_fs */ }
static void post_quad(hframe *f)
{
    void *to = (void *)(uintptr_t)f->a[0];
    uint32_t r[4], p[4], skipped = f->h->skipped;
    memcpy(r, to, 16); memcpy(to, &f->aux[4], 16);
    post_gen(f);
    memcpy(p, to, 16); memcpy(to, r, 16);
    if (f->h->skipped == skipped && memcmp(r, p, 16))
        diverged(f->h, "rectangle retail %08x %08x %08x %08x port %08x %08x %08x %08x", r[0], r[1], r[2], r[3], p[0], p[1], p[2], p[3]);
}
/* FUN_00469c90: its only output is the caller's 4-int row, usually on retail's STACK, which a full-state shadow neither rolls back nor
 * compares (2026-12-10: the re-run added every sampled bonus twice: leg-04 split at f81600 with 0 divergences reported) */
static void pre_item_bonus(hframe *f) { memcpy(&f->aux[0], (const void *)(uintptr_t)f->a[1], 16); }
static void post_item_bonus(hframe *f)
{
    int32_t *b = (int32_t *)(uintptr_t)f->a[1], r[4], p[4];
    memcpy(r, b, 16); memcpy(b, &f->aux[0], 16);
    uint32_t e = item_bonus_469c90((int32_t)f->a[0], b);
    memcpy(p, b, 16); memcpy(b, r, 16);
    if (memcmp(r, p, 16) || e != f->r_eax)
        diverged(f->h, "item %d: retail %d %d %d %d eax %08x port %d %d %d %d eax %08x", (int)f->a[0], r[0], r[1], r[2], r[3], f->r_eax,
                 p[0], p[1], p[2], p[3], e);
}
/* FUN_0046c7d0 / FUN_0046c800: the record is all they write (hot: no full-state compare) */
static void pre_anim(hframe *f) { memcpy(&f->aux[0], (const void *)(uintptr_t)f->a[0], sizeof(anim_rec)); }
static void post_anim(hframe *f)
{
    anim_rec *x = (anim_rec *)(uintptr_t)f->a[0], r = *x, p, was;
    memcpy(&was, &f->aux[0], sizeof was);
    *x = was;
    anim_rec *e = f->h->va == 0x46c7d0u ? anim_set(x, (int32_t)f->a[1]) : anim_step(x, (int32_t)f->a[1]);
    p = *x; *x = r;
    if (memcmp(&r, &p, sizeof r) || A(e) != f->r_eax)
        diverged(f->h, "rec %08x arg %d state %d frame %d t %d: retail %d %d %d %d %d port %d %d %d %d %d", f->a[0], (int)f->a[1], was.state, was.frame, was.t,
                 r.state, r.t, r.total, r.frame, r.want, p.state, p.t, p.total, p.frame, p.want);
}
/* FUN_0042ebd0: the 64-byte record (often on the caller's stack) + the selected mesh 0x50fcf0 are all it writes; hot */
static void pre_ground(hframe *f) { memcpy(&f->aux[0], (const void *)(uintptr_t)f->a[3], 64); f->aux[16] = G32(0x50fcf0u); }
static void post_ground(hframe *f)
{
    uint32_t *o = (uint32_t *)(uintptr_t)f->a[3], r[17], p[17];
    memcpy(r, o, 64); r[16] = G32(0x50fcf0u);
    memcpy(o, &f->aux[0], 64); G32(0x50fcf0u) = f->aux[16];
    uint32_t e = (uint32_t)ground_at(u2f(f->a[0]), u2f(f->a[1]), u2f(f->a[2]), (ground_hit *)o);
    memcpy(p, o, 64); p[16] = G32(0x50fcf0u);
    memcpy(o, r, 64); G32(0x50fcf0u) = r[16];
    int k = 0;
    while (k < 17 && r[k] == p[k]) k++;
    if (k < 17 || e != f->r_eax)
        diverged(f->h, "at %08x %08x %08x: eax %u / %u, dword %d retail %08x port %08x (tri %u / %u mesh %u / %u)", f->a[0], f->a[1], f->a[2],
                 f->r_eax, e, k, k < 17 ? r[k] : 0, k < 17 ? p[k] : 0, r[4], p[4], r[5], p[5]);
}
/* FUN_0042f110 / FUN_0042f5d0: t (and the 64-byte record) on the caller's stack, the selected mesh, 0x42f5d0's normal: all they write; hot */
static int ray_outs(const hframe *f, uint32_t **o)
{
    int n = 0;
    o[n++] = (uint32_t *)(uintptr_t)f->a[6]; o[n++] = (uint32_t *)(uintptr_t)0x50fcf0u;
    if (f->h->va == 0x42f110u) for (int k = 0; k < 16; k++) o[n++] = (uint32_t *)(uintptr_t)f->a[7] + k;
    else for (int k = 0; k < 3; k++) o[n++] = (uint32_t *)(uintptr_t)0x5e1440u + k;
    return n;
}
static void pre_ray(hframe *f) { uint32_t *o[18]; int n = ray_outs(f, o); for (int k = 0; k < n; k++) f->aux[k] = *o[k]; }
static void post_ray(hframe *f)
{
    uint32_t *o[18], r[18], p[18], e = f->r_eax;
    int n = ray_outs(f, o), k;
    for (k = 0; k < n; k++) { r[k] = *o[k]; *o[k] = f->aux[k]; }
    run_gen(f);
    for (k = 0; k < n; k++) { p[k] = *o[k]; *o[k] = r[k]; }
    for (k = 0; k < n && r[k] == p[k]; k++) ;
    if (k < n || e != f->r_eax)
        diverged(f->h, "from %08x %08x %08x by %08x %08x %08x: eax %u / %u, out %d retail %08x port %08x", f->a[0], f->a[1], f->a[2], f->a[3], f->a[4],
                 f->a[5], e, f->r_eax, k, k < n ? r[k] : 0, k < n ? p[k] : 0);
    f->r_eax = e;
}
/* FUN_00402280 / FUN_004023f0: their only outputs are the caller's sum + count / distance, on its stack */
static int walk_outs(const hframe *f, uint32_t **o)
{
    if (f->h->va == 0x4023f0u) { o[0] = (uint32_t *)(uintptr_t)f->a[2]; return 1; }
    for (int k = 0; k < 3; k++) o[k] = (uint32_t *)(uintptr_t)f->a[1] + k;
    o[3] = (uint32_t *)(uintptr_t)f->a[2];
    return 4;
}
static void pre_walk(hframe *f) { uint32_t *o[4]; int n = walk_outs(f, o); for (int k = 0; k < n; k++) f->aux[k] = *o[k]; }
static void post_walk(hframe *f)
{
    uint32_t *o[4], r[4], p[4], e = f->r_eax;
    int n = walk_outs(f, o), k;
    for (k = 0; k < n; k++) { r[k] = *o[k]; *o[k] = f->aux[k]; }
    run_gen(f);
    for (k = 0; k < n; k++) { p[k] = *o[k]; *o[k] = r[k]; }
    for (k = 0; k < n && r[k] == p[k]; k++) ;
    if (k < n || e != f->r_eax) diverged(f->h, "frame %08x: eax %08x / %08x, out %d retail %08x port %08x", f->ecx, e, f->r_eax, k, k < n ? r[k] : 0, k < n ? p[k] : 0);
    f->r_eax = e;
}
/* the loader starts' CreateThread: what retail's IAT slot holds now (rhost's handle wrapper) */
static void *b_create_thread(void *sa, uint32_t st, uint32_t start, void *arg, uint32_t fl, uint32_t *tid)
{
    HANDLE (WINAPI *ct)(LPSECURITY_ATTRIBUTES, SIZE_T, LPTHREAD_START_ROUTINE, LPVOID, DWORD, LPDWORD) =
        (void *)(uintptr_t)G32(0x4d10e8u);
    return ct(sa, st, (LPTHREAD_START_ROUTINE)(uintptr_t)start, arg, fl, (LPDWORD)tid);
}

/* wine / Windows user32 as retail's IAT has them */
static int b_msgbox(uint32_t w, const char *t, const char *c, uint32_t ty)
{ return ((int (WINAPI *)(HWND, LPCSTR, LPCSTR, UINT))(uintptr_t)G32(0x4d1238u))((HWND)(uintptr_t)w, t, c, ty); }
static int b_post(uint32_t w, uint32_t m, uint32_t a, uint32_t b)
{ return ((int (WINAPI *)(HWND, UINT, WPARAM, LPARAM))(uintptr_t)G32(0x4d11e4u))((HWND)(uintptr_t)w, m, a, (LPARAM)b); }
static int b_ini(const char *sec, const char *key, int32_t other, const char *file)
{ return (int)((UINT (WINAPI *)(LPCSTR, LPCSTR, INT, LPCSTR))(uintptr_t)G32(0x4d1110u))(sec, key, other, file); }
static int b_wsprintf(char *o, const char *f, const char *s)
{ return ((int (WINAPIV *)(LPSTR, LPCSTR, ...))(uintptr_t)G32(0x4d1234u))(o, f, s); }

/* GDI32 = retail's IAT slots, run on retail's stack at font_create's depth (every site: entry - 8 - the arguments): what they leave
 * below ESP is the LOGFONT tail 0x4932cf copies next (engine-quirks.md 8) */
static uint32_t gdi(uint32_t slot, int n, const uint32_t *a) { return gate_call(G32(slot), gc_ctx(0x405ef0, "GDI") - 8u, 0, a, n); }
static uint32_t b_ccdc(uint32_t dc) { return gdi(0x4d1020u, 1, &dc); }
static uint32_t b_font(int32_t h, int32_t w, uint32_t cs, uint32_t q, uint32_t p, const char *face)
{ uint32_t a[14] = { (uint32_t)h, 0, 0, 0, (uint32_t)w, 0, 0, 0, cs, 0, 0, q, p, A(face) }; return gdi(0x4d1024u, 14, a); }
static uint32_t b_selobj(uint32_t dc, uint32_t o) { uint32_t a[2] = { dc, o }; return gdi(0x4d1038u, 2, a); }
static uint32_t b_delobj(uint32_t o) { return gdi(0x4d103cu, 1, &o); }

/* ---- FUN_004661a0 the frame pacer vs src/pacer.c pacer_tick — replace only (it runs the steps and the render: D3D).
 * rhost's own tick calls it (rh_call_tick → g_va_tick, set to this row's stub). Its gates, from the pacer's entry ESP P
 * (spdelta: push edi → depth 4, push esi → 8): the clock at 0x4661d1 / 0x466228 (depth 4: P − 4); 0x465fb0's clock (its
 * entry P − 8, depth 0); the render's 0x45a180 (0x466040 entered at depth 8: entry P − 0xc, depth 0); Sleep 0x46625d /
 * 0x466285 (depth 8, 1 argument: P − 4); the debug rows' sprintf (0x4660a0 / 0x466120 entered at depth 4: E = P − 8;
 * sub esp,100h; the k-th sprintf at depth 0x10c + 0x18·k with 3 arguments: E − 0x100 − 0x18·k; the buffer E − 0x100) ---- */
static uint32_t pacer_P(const char *what) { return gc_ctx(GC_PACER, what); }
static uint32_t b_clock_read(void) { return gate_call(gate_to(0x465f30u), pacer_P("0x465fb5") - 8, 0, NULL, 0); }
static uint32_t b_clock_before(void) { return gate_call(gate_to(0x465f30u), pacer_P("0x4661d1") - 4, 0, NULL, 0); }
static uint32_t b_clock_after(void) { return gate_call(gate_to(0x465f30u), pacer_P("0x466228") - 4, 0, NULL, 0); }
static void b_scene_draw(void) { gate_call(gate_to(0x45a180u), pacer_P("0x466058") - 0xc, 0, NULL, 0); }
static void b_pacer_sleep(int site, uint32_t ms) { (void)site; uint32_t a[1] = { ms }; gate_call(A(r_sleep), pacer_P("0x46625d") - 4, 0, a, 1); }
static char *b_dbg_buf(int fn) { (void)fn; return (char *)(uintptr_t)(pacer_P("0x4660a0") - 8 - 0x100); }
static int b_sprintf3(int site, char *buf, const char *fmt, int32_t v)
{
    uint32_t a[3] = { A(buf), A(fmt), (uint32_t)v };
    return (int)gate_call(gate_to(0x4c238fu), pacer_P("0x4660b6") - 8 - 0x100 - 0x18u * (uint32_t)(site % 3), 0, a, 3);
}
static void rep_pacer(hframe *f) { gc_push(GC_PACER, f->esp); f->r_eax = (uint32_t)pacer_tick(); gc_pop(); }

/* ---- the pacer's pure leaves (shadow: the state words they write; replace) ---- */
static void pre_pace(hframe *f) { f->aux[0] = g_pace_acc; f->aux[1] = g_pace_rem; f->aux[2] = g_pace_prev; f->aux[3] = (uint32_t)g_load_meter; }
static void pace_restore(hframe *f) { g_pace_acc = f->aux[0]; g_pace_rem = f->aux[1]; g_pace_prev = f->aux[2]; g_load_meter = (int32_t)f->aux[3]; }
static void post_pace(hframe *f)
{
    uint32_t r[4] = { g_pace_acc, g_pace_rem, g_pace_prev, (uint32_t)g_load_meter };
    pace_restore(f);
    if (f->h == &H[H_PACE_ACC]) pace_accumulate();
    else if (f->h == &H[H_PACE_MARK]) pace_mark();
    else load_meter_set(f->a[0], f->a[1]);
    uint32_t p[4] = { g_pace_acc, g_pace_rem, g_pace_prev, (uint32_t)g_load_meter };
    if (memcmp(r, p, sizeof r))
        diverged(f->h, "acc/rem/prev/meter retail %08x %08x %08x %08x port %08x %08x %08x %08x (now %08x mode %u)",
                 r[0], r[1], r[2], r[3], p[0], p[1], p[2], p[3], g_pace_now, g_pace_mode);
    g_pace_acc = r[0]; g_pace_rem = r[1]; g_pace_prev = r[2]; g_load_meter = (int32_t)r[3];
}
static void rep_pace_acc(hframe *f) { (void)f; pace_accumulate(); }
static void rep_pace_mark(hframe *f) { (void)f; pace_mark(); }
static void rep_load_meter(hframe *f) { load_meter_set(f->a[0], f->a[1]); }
/* FUN_00457d20: the row it writes (80 bytes at col) + EAX */
static void pre_dbg_text(hframe *f) { f->aux[0] = 80u * f->a[1] + f->a[0]; memcpy(g_dbg_save, g_dbg_text + f->aux[0], 80); }
static void post_dbg_text(hframe *f)
{
    uint8_t r[80]; memcpy(r, g_dbg_text + f->aux[0], 80);
    memcpy(g_dbg_text + f->aux[0], g_dbg_save, 80);
    uint32_t p = (uint32_t)dbg_text_put((int)f->a[0], (int)f->a[1], (const char *)(uintptr_t)f->a[2]);
    if (p != f->r_eax || memcmp(r, g_dbg_text + f->aux[0], 80)) diverged(f->h, "row %u col %u: eax retail %u port %u", f->a[1], f->a[0], f->r_eax, p);
    memcpy(g_dbg_text + f->aux[0], r, 80);
}
static void rep_dbg_text(hframe *f) { f->r_eax = (uint32_t)dbg_text_put((int)f->a[0], (int)f->a[1], (const char *)(uintptr_t)f->a[2]); }

static hook_t H[H_N] = {
    [H_RAND]       = { "rand", 0x4c2900u, 0, pre_rand, post_rand, rep_rand },
    [H_RAND_THUNK] = { "rand", 0x45d540u, 0, pre_rand, post_rand, rep_rand },
    [H_RAND01]     = { "rand01", 0x45d550u, 0, pre_rand, post_rand01, rep_rand01, .fret = 1 },
    [H_STEP]       = { "step", 0x466030u, 0, pre_fs, post_step, rep_step },
    [H_PACER]      = { "pacer", VA_TICK, 0, NULL, NULL, rep_pacer },
    [H_PACE_ACC]   = { "pace_acc", 0x465fc0u, 0, pre_pace, post_pace, rep_pace_acc },
    [H_PACE_MARK]  = { "pace_mark", 0x465ff0u, 0, pre_pace, post_pace, rep_pace_mark },
    [H_LOAD_METER] = { "load_meter", 0x466070u, 0, pre_pace, post_pace, rep_load_meter },
    [H_DBG_TEXT]   = { "dbg_text_put", 0x457d20u, 0, pre_dbg_text, post_dbg_text, rep_dbg_text },
    [H_SCENE]      = { "scene", 0x459170u, 0, pre_fs, post_scene, rep_scene },
    [H_AUDIO]      = { "audio", 0x47b790u, 0, pre_fs, post_audio, rep_audio, .jsite = 0x46603au },
    [H_LOADER_SCENE] = { "loader_scene", 0x458880u, 0, NULL, NULL, rep_loader, .entry = 1 },
    [H_LOADER_EVENT] = { "loader_event", 0x4589b0u, 0, NULL, NULL, rep_loader, .entry = 1 },
    [H_LOADER_MAP]   = { "loader_map", 0x458960u, 0, NULL, NULL, rep_loader, .entry = 1 },
    [H_FADE_TICK]    = { "fade_tick", 0x458630u, 0, pre_fs, post_gen, rep_gen },
    [H_FADE_DONE]    = { "fade_done", 0x458830u, 0, pre_fs, post_gen, rep_gen },
    [H_FADE_CLOSE]   = { "fade_close", 0x458680u, 0, pre_fs, post_gen, rep_gen },
    [H_FADE_OPEN]    = { "fade_open", 0x458790u, 0, pre_fs, post_gen, rep_gen },
    [H_SCENE_BUSY]   = { "scene_busy", 0x458870u, 0, pre_fs, post_gen, rep_gen },
    [H_SCENE_TIMERS] = { "scene_timers", 0x458e80u, 0, pre_fs, post_gen, rep_gen },
    [H_LOAD_SCENE]   = { "load_start", 0x458b10u, 0, NULL, NULL, rep_gen },   /* CreateThread: replace only */
    [H_LOAD_MAP]     = { "load_start", 0x458c40u, 0, NULL, NULL, rep_gen },
    [H_FIELD_TICK]   = { "field_tick", 0x440690u, 0, pre_fs, post_gen, rep_gen },
    [H_BUBBLE_TICK]  = { "bubble_tick", 0x4076a0u, 0, pre_fs, post_gen, rep_gen },
    [H_EVT_447490]   = { "evt_447490", 0x447490u, 0, pre_fs, post_gen, rep_gen },
    [H_TEX_FREE8]    = { "tex_free8", 0x45fff0u, 0, NULL, NULL, rep_gen },   /* COM Release: a shadow re-run releases twice (game exit) */
    [H_FONT_STATS]   = { "font_stats", 0x4664c0u, 0, pre_fs, post_gen, rep_gen },
    [H_TITLE_BGM]    = { "title_bgm", 0x47c610u, 0, pre_fs, post_gen, rep_gen },
    [H_TIMER_57CE0C] = { "timer_57ce0c", 0x40b0b0u, 0, pre_fs, post_gen, rep_gen },
    [H_EVT_START]    = { "evt_start", 0x447400u, 0, pre_fs, post_gen, rep_gen },
    [H_EVT_45AB70]   = { "evt_45ab70", 0x45ab70u, 0, NULL, NULL, rep_gen },   /* 0x45ad60: CreateFont (0x405e60) + fopen (0x45c6e0): host handles, replace only */
    [H_STAFF_START]  = { "staff_start", 0x41b070u, 0, pre_fs, post_gen, rep_gen },
    [H_STAFF_DONE]   = { "staff_done", 0x41b0a0u, 0, pre_fs, post_gen, rep_gen },
    [H_FIELD_KIND]   = { "field_kind", 0x4405d0u, 0, pre_fs, post_gen, rep_gen, .jsite = 0x4406a4u },   /* field_tick's tail jmp */
    [H_SLOT_RESET]   = { "slot_reset", 0x437690u, 0, pre_fs, post_gen, rep_gen, .jsite = 0x476fa9u },
    [H_PLAYER_SET]   = { "player_set", 0x46e4a0u, 0, pre_fs, post_gen, rep_gen },
    [H_TITLE_MENU]   = { "title_menu", 0x47c4f0u, 0, NULL, NULL, rep_gen },   /* 0x4648b0 fopen("save.dat"): host handle, replace only */
    [H_BGM_VOLUME]   = { "bgm_volume", 0x47b720u, 0, pre_fs, post_gen, rep_gen },
    /* replace only: device textures (a shadow re-run would create / Release them twice) */
    [H_TEX_FREE_GROUP] = { "tex_free_group", 0x45e2a0u, 0, NULL, NULL, rep_gen },
    [H_LOAD_TITLE]   = { "load_title", 0x45f950u, 0, NULL, NULL, rep_gen },
    [H_LOAD_OP]      = { "load_op", 0x45f9d0u, 0, NULL, NULL, rep_gen },
    [H_LOAD_WORLDMAP] = { "load_worldmap", 0x45fb20u, 0, NULL, NULL, rep_gen },
    [H_LOAD_SHOP]    = { "load_shop", 0x45fd60u, 0, NULL, NULL, rep_gen },
    [H_LOAD_STATUS]  = { "load_status", 0x45ff00u, 0, NULL, NULL, rep_gen },
    [H_LOAD_EVENT]   = { "load_event", 0x45aa90u, 0, NULL, NULL, rep_gen },
    [H_TEX_RELEASE_ALL] = { "tex_release_all", 0x461210u, 0, NULL, NULL, rep_gen },
    [H_LOAD_ENDING]  = { "load_ending", 0x45fc30u, 0, NULL, NULL, rep_gen },
    [H_CHR_SWAP]     = { "chr_swap", 0x460690u, 0, NULL, NULL, rep_gen },
    /* batch 4 */
    [H_MODEL_FREE] = { "model_free", 0x405530u, 0, NULL, NULL, rep_gen },   /* device objects Released: replace only (the model_* / frame_* rows, model_rec_free, tex_free_*) */
    [H_MODEL_REL] = { "model_release_meshes", 0x405550u, 0, NULL, NULL, rep_gen },
    [H_MODEL_TREE] = { "model_free_tree", 0x405570u, 0, NULL, NULL, rep_gen },
    [H_FRAME_REL] = { "frame_release_meshes", 0x4055c0u, 0, NULL, NULL, rep_gen },
    [H_HAND_SET] = { "menu_hand_set", 0x430740u, 0, pre_fs, post_gen, rep_gen },
    [H_MENU_RESET] = { "menu_reset", 0x479030u, 0, NULL, NULL, rep_gen },   /* font objects (0x406310) */
    [H_LOAD_EVT_START] = { "load_start", 0x458b40u, 0, NULL, NULL, rep_gen },   /* CreateThread */
    [H_TEX_FREE_ONE] = { "tex_free_one", 0x45e260u, 0, NULL, NULL, rep_gen },
    [H_EVT_OPEN] = { "evt_open", 0x45ad60u, 0, NULL, NULL, rep_gen },   /* CreateFont + fopen */
    [H_EVT_RESET] = { "evt_reset", 0x45ac00u, 0, pre_fs, post_gen, rep_gen },
    [H_MODEL_REC] = { "model_rec_free", 0x45e690u, 0, NULL, NULL, rep_gen },
    [H_SAVE_LOAD] = { "save_load", 0x4648b0u, 0, NULL, NULL, rep_gen },   /* fopen */
    [H_SAVE_VALID] = { "save_validate", 0x464830u, 0, pre_fs, post_gen, rep_gen },
    [H_SAVE_FRESH] = { "save_slot_fresh", 0x4647b0u, 0, pre_fs, post_gen, rep_gen },
    [H_FILE_SIZE] = { "file_size", 0x42fd40u, 0, NULL, NULL, rep_gen },   /* the host file position */
    [H_FONT_MAKE] = { "font_make", 0x405e60u, 0, NULL, NULL, rep_gen },   /* GDI + D3DX font objects */
    [H_FONT_MENU] = { "font_menu", 0x406310u, 0, NULL, NULL, rep_gen, .jsite = 0x47905bu },   /* … (the jmp: menu_reset's tail) */
    [H_FONT_MSG] = { "font_message", 0x406150u, 0, NULL, NULL, rep_gen },   /* … */
    [H_EQUIP] = { "equip_update", 0x46e070u, 0, pre_fs, post_gen, rep_gen },
    [H_ITEM_BONUS] = { "item_bonus", 0x469c90u, 0, pre_item_bonus, post_item_bonus, rep_gen },
    [H_READ_ASSET] = { "read_asset", 0x45e2e0u, 0, NULL, NULL, rep_gen },   /* file + texture */
    [H_TEX_LINK] = { "tex_link", 0x45e1b0u, 0, pre_fs, post_gen, rep_gen },
    [H_TEX_FREE12] = { "tex_free12", 0x45ffe0u, 0, NULL, NULL, rep_gen },
    [H_BGM_PLAY] = { "bgm_play", 0x47b5e0u, 0, NULL, NULL, rep_gen },   /* DirectMusic */
    [H_MOVIE_POLL] = { "movie_poll", 0x40b5f0u, 0, pre_fs, post_gen, rep_gen },
    [H_PAUSE_REQ] = { "pause_request", 0x458f20u, 0, NULL, NULL, rep_gen },   /* reaches tex_free12 */
    [H_PAUSE_BEGIN] = { "pause_begin", 0x458f00u, 0, pre_fs, post_gen, rep_gen },
    [H_PAUSE_REL] = { "pause_release", 0x458f10u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    /* batch 5 */
    [H_BOSS8] = { "boss_end_8", 0x43f270u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_BOSS47] = { "boss_end_47", 0x43f620u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_BOSS15] = { "boss_end_15", 0x43f8d0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_BOSS38] = { "boss_end_38", 0x43fc60u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_BOSS23] = { "boss_end_23", 0x43fe70u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_BOSS31] = { "boss_end_31", 0x4401f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_SHAKE] = { "cam_shake", 0x446a90u, 0, pre_fs, post_gen, rep_gen },
    [H_FLASH] = { "flash", 0x458e20u, 0, pre_fs, post_gen, rep_gen },
    [H_BUB750] = { "bubble_set_750", 0x407750u, 0, pre_fs, post_gen, rep_gen },
    [H_BUB730] = { "bubble_set_730", 0x407730u, 0, pre_fs, post_gen, rep_gen },
    [H_MAP_KIND] = { "map_by_kind", 0x468770u, 0, pre_fs, post_gen, rep_gen },
    [H_SE_REQ] = { "se_request", 0x47b6e0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_SE_REQ2] = { "se_request2", 0x47b710u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_SE_PLAY] = { "se_play", 0x47c1e0u, 0, NULL, NULL, rep_gen },
    [H_WARP] = { "map_warp", 0x458c70u, 0, pre_fs, post_gen, rep_gen },
    [H_BUB_CLOSE] = { "bubble_close", 0x407140u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_STONES] = { "stones_back", 0x46ea50u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_FIELD_UNLOAD] = { "field_unload", 0x461640u, 0, NULL, NULL, rep_gen },
    /* batch 6 */
    [H_ACTORS] = { "actors_tick", 0x42d050u, 0, pre_fs, post_gen, rep_gen },
    [H_PL_TAIL] = { "player_tail", 0x46dee0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_ANIM_SET] = { "anim_set", 0x46c7d0u, 0, pre_anim, post_anim, rep_gen },
    [H_ANIM_STEP] = { "anim_step", 0x46c800u, 0, pre_anim, post_anim, rep_gen },
    [H_BUB_OPEN] = { "bubble_open", 0x407070u, 0, pre_fs, post_gen, rep_gen },
    [H_FONT_CREATE] = { "font_create", 0x405ef0u, 12, NULL, NULL, rep_gen },   /* GDI + D3DX font objects */
    [H_TREE_FREE] = { "tree_free", 0x402770u, 0, NULL, NULL, rep_gen },   /* 0x401710: device objects (as the model_* rows) */
    [H_TABS] = { "map_tables_reset", 0x429d90u, 0, pre_fs, post_gen, rep_gen },
    [H_TABS2] = { "map_tables_reset2", 0x429df0u, 0, pre_fs, post_gen, rep_gen, .jsite = 0x429dafu },
    [H_SHOP_LIST] = { "shop_list_refresh", 0x479480u, 0, pre_fs, post_gen, rep_gen },
    [H_PAUSE_INIT] = { "pause_menu_init", 0x468540u, 0, pre_fs, post_gen, rep_gen },   /* menu_reset: a font only in the ini's font modes (no such scenario pauses) */
    [H_FIELD_LOAD] = { "field_load", 0x4612c0u, 0, NULL, NULL, rep_gen },   /* files + device objects */
    [H_STAFF_TICK] = { "staff_roll_tick", 0x41b0c0u, 0, pre_fs, post_gen, rep_gen },
    [H_ARCHIVE] = { "data_stream_read", 0x430070u, 0, NULL, NULL, rep_gen },   /* files */
    /* batch 7 */
    [H_WM_INIT] = { "worldmap_init", 0x476da0u, 0, pre_fs, post_gen, rep_gen },
    [H_WM_TICK] = { "worldmap_tick", 0x477530u, 0, pre_fs, post_gen, rep_gen },
    [H_PAUSE_TICK] = { "pause_menu_tick", 0x4687a0u, 0, pre_fs, post_gen, rep_gen },
    [H_PROLOGUE] = { "prologue_tick", 0x4678c0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_FONT_DBG] = { "font_debug_menu", 0x4064a0u, 0, pre_fs, post_gen, rep_gen },   /* only its early-out is ever reached */
    /* batch 8 */
    [H_TF_WM] = { "tex_free_worldmap", 0x45fbc0u, 0, NULL, NULL, rep_gen },
    [H_TF_OP] = { "tex_free_prologue", 0x45fae0u, 0, NULL, NULL, rep_gen },
    [H_TF_END] = { "tex_free_ending", 0x45fd50u, 0, NULL, NULL, rep_gen },
    [H_ASK_RST] = { "ask_reset", 0x4798d0u, 0, pre_fs, post_gen, rep_gen },
    [H_ASK_OPEN] = { "ask_open", 0x4798f0u, 0, pre_fs, post_gen, rep_gen },
    [H_ASK_TICK] = { "ask_tick", 0x479930u, 0, pre_fs, post_gen, rep_gen },
    [H_HAND_MOVE] = { "menu_hand_move", 0x4307b0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_HAND_TICK] = { "menu_hand_tick", 0x430770u, 0, pre_fs, post_gen, rep_gen },
    [H_PHAND] = { "pause_hand_move", 0x468af0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_EVT_FLAGS] = { "evt_flags_reset", 0x447d90u, 0, pre_fs, post_gen, rep_gen },
    [H_DEVOBJ] = { "dev_objects_reset", 0x45ef80u, 0, pre_fs, post_gen, rep_gen },
    [H_MAPST] = { "map_state_reset", 0x437710u, 0, pre_fs, post_gen, rep_gen },
    [H_SAVE_COMMIT] = { "save_commit", 0x464950u, 0, NULL, NULL, rep_gen },   /* file */
    [H_MODEL_LOAD] = { "model_load", 0x404330u, 12, NULL, NULL, rep_gen },   /* files + device objects */
    [H_FRAME_FREE] = { "frame_free", 0x401950u, 0, NULL, NULL, rep_gen, .noeax = 1 },
    [H_MESH_FREE] = { "mesh_free", 0x401710u, 0, NULL, NULL, rep_gen, .noeax = 1 },
    [H_LZW] = { "lzw_decode", 0x430550u, 0, pre_fs, post_gen, rep_gen },
    [H_LZW_BITS] = { "lzw_bits", 0x430660u, 0, pre_fs, post_gen, rep_gen },
    [H_LZW_EXP] = { "lzw_expand", 0x430700u, 0, pre_fs, post_gen, rep_gen },
    [H_LZ] = { "lz_decode", 0x4303f0u, 0, pre_fs, post_gen, rep_gen },
    [H_STACKS] = { "item_stacks", 0x478ee0u, 0, pre_fs, post_gen, rep_gen },
    [H_WM_DOOR] = { "worldmap_door_input", 0x477030u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_WM_PLACE] = { "worldmap_place_input", 0x477260u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_WM_OPEN] = { "worldmap_is_open", 0x477230u, 0, pre_fs, post_gen, rep_gen },
    [H_PL_FX] = { "player_map_effects", 0x46dd40u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_PROWS] = { "pause_rows_tick", 0x469990u, 0, pre_fs, post_gen, rep_gen },
    [H_EQPAGE] = { "equip_page_tick", 0x469510u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_SHUFFLE] = { "shuffle", 0x4790c0u, 0, NULL, NULL, rep_gen, .noeax = 1 },   /* its array is on the caller's stack */
    [H_STOCK] = { "shop_stock", 0x479100u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_EVT_TICK] = { "evt_tick", 0x45ada0u, 0, pre_fs, post_gen, rep_gen },
    [H_ACT_MOVE] = { "actor_move", 0x42c860u, 0, pre_fs, post_gen, rep_gen },
    [H_ACT_THINK] = { "actor_think", 0x42af80u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_CLIPS] = { "actors_clips", 0x42a760u, 0, pre_fs, post_gen, rep_gen },
    [H_ACT_DIE] = { "actor_die", 0x42b6c0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    /* batch 9 */
    [H_EVT_PARSE] = { "evt_parse", 0x45c6e0u, 0, NULL, NULL, rep_gen },   /* fopen */
    [H_STRPFX] = { "str_prefix", 0x463ef0u, 0, pre_fs, post_gen, rep_gen },
    [H_DROP] = { "drop_push", 0x42c830u, 0, pre_fs, post_gen, rep_gen },
    [H_COIN] = { "coin_kind", 0x4383c0u, 0, pre_fs, post_gen, rep_gen },
    [H_BITS] = { "bits_spawn", 0x446880u, 0, pre_fs, post_gen, rep_gen },
    [H_KILL1] = { "kill_401540", 0x401540u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_KILL2] = { "kill_4011a0", 0x4011a0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_FREEZE] = { "scene_freeze", 0x458e40u, 0, pre_fs, post_gen, rep_gen },
    [H_MRS] = { "model_render_state", 0x404480u, 4, NULL, NULL, rep_gen },   /* device state */
    [H_MPROJ] = { "model_projection", 0x4043f0u, 0, NULL, NULL, rep_gen, .noeax = 1 },
    [H_GROUND] = { "ground_at", 0x42ebd0u, 0, pre_ground, post_ground, rep_gen },
    [H_MESHSEL] = { "mesh_select", 0x42e010u, 0, pre_fs, post_gen, rep_gen },
    [H_MCLIP] = { "model_clip", 0x41bae0u, 0, pre_fs, post_gen, rep_gen },
    [H_TURN] = { "turn_to_player", 0x41bbd0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI1] = { "ai_hopper", 0x41e260u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI2] = { "ai_41c5f0", 0x41c5f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI3] = { "ai_426f60", 0x426f60u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI4] = { "ai_427130", 0x427130u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI5] = { "ai_427190", 0x427190u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_WALL] = { "wall_ray", 0x42f110u, 0, pre_ray, post_ray, rep_gen },
    [H_WALL2] = { "wall_ray_tiled", 0x42f5d0u, 0, pre_ray, post_ray, rep_gen },
    [H_AI_41C470] = { "ai_41c470", 0x41c470u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_41CC80] = { "ai_41cc80", 0x41cc80u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_41E840] = { "ai_41e840", 0x41e840u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_41EC20] = { "ai_41ec20", 0x41ec20u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_41F650] = { "ai_41f650", 0x41f650u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_425DA0] = { "ai_425da0", 0x425da0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_425FB0] = { "ai_425fb0", 0x425fb0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_426450] = { "ai_426450", 0x426450u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_426A50] = { "ai_426a50", 0x426a50u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_427600] = { "ai_427600", 0x427600u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_ISCTYPE] = { "crt_isctype", 0x4c80dbu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_SETMBCP] = { "crt_setmbcp", 0x4c8daeu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_SYSTEM_CP] = { "crt_system_cp", 0x4c8f47u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_CP_LCID] = { "crt_cp_lcid", 0x4c8f91u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_SET_SBCS] = { "crt_set_sbcs", 0x4c8fc4u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_SET_SB_UP_LOW] = { "crt_set_sb_up_low", 0x4c8fedu, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_INIT_MBCTABLE] = { "crt_init_mbctable", 0x4c9172u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_WINCMDLN] = { "crt_wincmdln", 0x4c945eu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_SETENVP] = { "crt_setenvp", 0x4c94b6u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_SETARGV] = { "crt_setargv", 0x4c956fu, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_PARSE_CMDLINE] = { "crt_parse_cmdline", 0x4c9608u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_ENVIRONMENT] = { "crt_environment", 0x4c97bcu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_IOINIT] = { "crt_ioinit", 0x4c7aa7u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_INITSTDIO] = { "crt_initstdio", 0x4cd66fu, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .entry = 1 },
    [H_M_CRT_ONEXIT] = { "crt_onexit", 0x4c2671u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_ATEXIT] = { "crt_atexit", 0x4c26deu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_ONEXITINIT] = { "crt_onexitinit", 0x4c26f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .entry = 1 },
    [H_M_CRT_GETENV] = { "crt_getenv", 0x4cfafdu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_TZSET_ONCE] = { "crt_tzset_once", 0x4ce57cu, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_TZSET] = { "crt_tzset", 0x4ce591u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_ISINDST] = { "crt_isindst", 0x4ce7efu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_CVTDATE] = { "crt_cvtdate", 0x4ce99bu, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_FOPEN] = { "crt_fopen", 0x4c2341u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_FSOPEN] = { "crt_fsopen", 0x4c2321u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_OPENFILE] = { "crt_openfile", 0x4c6fa0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_GETSTREAM] = { "crt_getstream", 0x4c7110u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_FCLOSE] = { "crt_fclose", 0x4c216fu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_FREAD] = { "crt_fread", 0x4c21c5u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_FWRITE] = { "crt_fwrite", 0x4c29a9u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_FTELL] = { "crt_ftell", 0x4c240bu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_FSEEK] = { "crt_fseek", 0x4c2563u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_FGETS] = { "crt_fgets", 0x4c291eu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_FREEBUF] = { "crt_freebuf", 0x4c6849u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_FLUSH] = { "crt_flush", 0x4c68afu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_FILBUF] = { "crt_filbuf", 0x4c6981u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_FLSBUF] = { "crt_flsbuf", 0x4c7188u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_GETBUF] = { "crt_getbuf", 0x4cd728u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_SOPEN] = { "crt_sopen", 0x4cd76cu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_CLOSE] = { "crt_close", 0x4c6796u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_READ] = { "crt_read", 0x4c6a5au, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_WRITE] = { "crt_write", 0x4c8c01u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_LSEEK] = { "crt_lseek", 0x4c7c52u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_ISATTY] = { "crt_isatty", 0x4cda25u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_ALLOC_OSFHND] = { "crt_alloc_osfhnd", 0x4cd455u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_SET_OSFHND] = { "crt_set_osfhnd", 0x4cd4eau, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_FREE_OSFHND] = { "crt_free_osfhnd", 0x4cd561u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_GET_OSFHANDLE] = { "crt_get_osfhandle", 0x4cd5dbu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_DOSMAPERR] = { "crt_dosmaperr", 0x4cd3eeu, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_TIME] = { "crt_time", 0x4c2dedu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_OUTPUT] = { "crt_output", 0x4c729du, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_WRITE_CHAR] = { "crt_write_char", 0x4c79deu, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_WRITE_MULTI_CHAR] = { "crt_write_multi_char", 0x4c7a13u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_WRITE_STRING] = { "crt_write_string", 0x4c7a44u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_INT_ARG] = { "crt_int_arg", 0x4c7a7cu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_SHORT_ARG] = { "crt_short_arg", 0x4c7a99u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_INT64_ARG] = { "crt_int64_arg", 0x4c7a89u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_AULLDIV] = { "crt_aulldiv", 0x4cdac0u, 16, pre_fs, post_gen, rep_gen },
    [H_M_CRT_AULLREM] = { "crt_aullrem", 0x4cdb30u, 16, pre_fs, post_gen, rep_gen },
    [H_M_CRT_SPRINTF] = { "crt_sprintf", 0x4c238fu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_SSCANF] = { "crt_sscanf", 0x4c2975u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_INPUT] = { "crt_input", 0x4c8150u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_HEXTODEC] = { "crt_hextodec", 0x4c8b75u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_FGETC] = { "crt_fgetc", 0x4c8bacu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_UN_INC] = { "crt_un_inc", 0x4c8bc6u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_WHITEOUT] = { "crt_whiteout", 0x4c8bddu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_UNGETC] = { "crt_ungetc", 0x4ce2bfu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_ATOF] = { "crt_atof", 0x4c2813u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .fret = 1 },
    [H_M_CRT_ABSTRACT_CW] = { "crt_abstract_cw", 0x4c3790u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_HW_CW] = { "crt_hw_cw", 0x4c3822u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_CONTROL87] = { "crt_control87", 0x4c3745u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_CONTROLFP] = { "crt_controlfp", 0x4c377au, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_CEIL] = { "crt_ceil", 0x4c38abu, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .fret = 1 },
    [H_M_CRT_FLOOR] = { "crt_floor", 0x4c444du, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .fret = 1 },
    [H_M_CRT_FRND] = { "crt_frnd", 0x4cad2cu, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .fret = 1 },
    [H_M_CRT_SETDEFAULTPRECISION] = { "crt_setdefaultprecision", 0x4c45bcu, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_CTRLFP] = { "crt_ctrlfp", 0x4ca482u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_FORCDECPT] = { "crt_forcdecpt", 0x4c4635u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .entry = 1 },
    [H_M_CRT_CROPZEROS] = { "crt_cropzeros", 0x4c468fu, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .entry = 1 },
    [H_M_CRT_POSITIVE] = { "crt_positive", 0x4c46ddu, 0, pre_fs, post_gen, rep_gen, .entry = 1 },
    [H_M_CRT_CFTOE] = { "crt_cftoe", 0x4c4733u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_CFTOF] = { "crt_cftof", 0x4c4837u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_CFTOG] = { "crt_cftog", 0x4c4915u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_CFTOE_G] = { "crt_cftoe_g", 0x4c49b0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_CFTOF_G] = { "crt_cftof_g", 0x4c49d7u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_CFLTCVT] = { "crt_cfltcvt", 0x4c49fau, 0, pre_fs, post_gen, rep_gen, .entry = 1 },
    [H_M_CRT_SHIFT] = { "crt_shift", 0x4c4a4bu, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_CFLTCVT_INIT] = { "crt_cfltcvt_init", 0x4c20b4u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_FLTIN] = { "crt_fltin", 0x4c7fc1u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_ZERO_TAIL] = { "crt_zero_tail", 0x4cca57u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_INC_MAN] = { "crt_inc_man", 0x4ccaa0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_ROUND_MAN] = { "crt_round_man", 0x4ccaf6u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_COPY_MAN] = { "crt_copy_man", 0x4ccb82u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_FILL_ZERO_MAN] = { "crt_fill_zero_man", 0x4ccb9du, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_IS_ZERO_MAN] = { "crt_is_zero_man", 0x4ccba9u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_SHR_MAN] = { "crt_shr_man", 0x4ccbc4u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_LD12CVT] = { "crt_ld12cvt", 0x4ccc51u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_LD12TOD] = { "crt_ld12tod", 0x4ccdbdu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_FPTOSTR] = { "crt_fptostr", 0x4cce43u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_FLTOUT] = { "crt_fltout", 0x4ccebau, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_DTOLD] = { "crt_dtold", 0x4ccf1eu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_STRGTOLD12] = { "crt_strgtold12", 0x4cdbbcu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_ADDL] = { "crt_addl", 0x4cf11du, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_ADD12] = { "crt_add12", 0x4cf13eu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_SHL12] = { "crt_shl12", 0x4cf19cu, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_SHR12] = { "crt_shr12", 0x4cf1cau, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_MTOLD12] = { "crt_mtold12", 0x4cf1f7u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_I10_OUTPUT] = { "crt_i10_output", 0x4cf2beu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_LD12MUL] = { "crt_ld12mul", 0x4cf861u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_MULTTENPOW12] = { "crt_multtenpow12", 0x4cfa81u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_ATOL] = { "crt_atol", 0x4c2860u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_ATOI] = { "crt_atoi", 0x4c28ebu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_SRAND] = { "crt_srand", 0x4c28f6u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_QSORT] = { "crt_qsort", 0x4c3577u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_SHORTSORT] = { "crt_shortsort", 0x4c36cbu, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_SWAP] = { "crt_swap", 0x4c3719u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_STRDUP] = { "crt_strdup", 0x4c397au, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_SPLITPATH] = { "crt_splitpath", 0x4c2ba4u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_MBSNBCPY] = { "crt_mbsnbcpy", 0x4c918eu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_ISALPHA] = { "crt_isalpha", 0x4c407fu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_ISDIGIT] = { "crt_isdigit", 0x4c40adu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_ISSPACE] = { "crt_isspace", 0x4c40d5u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_ISALNUM] = { "crt_isalnum", 0x4c40fdu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_FINITE] = { "crt_finite", 0x4c30dbu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_LOCTOTIME] = { "crt_loctotime", 0x4c9218u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_ISMBBLEAD] = { "crt_ismbblead", 0x4ceadbu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_ISMBBTYPE] = { "crt_ismbbtype", 0x4ceaecu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_STRNCNT] = { "crt_strncnt", 0x4ce551u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_INITTERM] = { "crt_initterm", 0x4c2dd3u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_STRLEN] = { "crt_strlen", 0x4c8060u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_STRCPY] = { "crt_strcpy", 0x4cad40u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_STRNCPY] = { "crt_strncpy", 0x4cbac0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_MEMSET] = { "crt_memset", 0x4cc530u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_MEMCPY] = { "crt_memcpy", 0x4c6c50u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_MEMMOVE] = { "crt_memmove", 0x4ccfe0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_MALLOC] = { "crt_malloc", 0x4c22adu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_FREE] = { "crt_free", 0x4c2140u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_CALLOC] = { "crt_calloc", 0x4c453fu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_REALLOC] = { "crt_realloc", 0x4c7dccu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_MSIZE] = { "crt_msize", 0x4c7eecu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_NEW] = { "crt_new", 0x4c2132u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_DELETE] = { "crt_delete", 0x4c20ecu, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_NH_MALLOC] = { "crt_nh_malloc", 0x4c22bfu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_HEAP_ALLOC] = { "crt_heap_alloc", 0x4c22ebu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_HEAP_INIT] = { "crt_heap_init", 0x4c5c1bu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_SBH_HEAP_INIT] = { "crt_sbh_heap_init", 0x4c5c57u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_SBH_FIND_BLOCK] = { "crt_sbh_find_block", 0x4c5c95u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_SBH_FREE_BLOCK] = { "crt_sbh_free_block", 0x4c5cc0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRT_SBH_ALLOC_BLOCK] = { "crt_sbh_alloc_block", 0x4c5febu, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_SBH_ALLOC_NEW_REGION] = { "crt_sbh_alloc_new_region", 0x4c62f4u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_SBH_ALLOC_NEW_GROUP] = { "crt_sbh_alloc_new_group", 0x4c63a5u, 0, pre_fs, post_gen, rep_gen },
    [H_M_CRT_SBH_RESIZE_BLOCK] = { "crt_sbh_resize_block", 0x4c64a0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_TEXT_DRAWN] = { "text_drawn", 0x405fc0u, 20, pre_fs, post_gen, rep_gen },
    [H_M_MOVIE_BEGIN] = { "movie_begin", 0x40b3b0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_WMA_BEGIN] = { "wma_begin", 0x40b6d0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_ABOUT_BOX] = { "about_box", 0x405650u, 16, pre_fs, post_gen, rep_gen, .entry = 1 },
    [H_M_GLYPH_FILES] = { "glyph_files", 0x466670u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SKIN_BLENDED] = { "skin_blended", 0x403a80u, 4, pre_fs, post_gen, rep_gen },
    [H_M_SKIN_SHADER] = { "skin_shader", 0x403bb0u, 4, pre_fs, post_gen, rep_gen },
    [H_M_SKIN_INDEXED] = { "skin_indexed", 0x403cf0u, 4, pre_fs, post_gen, rep_gen },
    [H_M_SKIN_SOFTWARE] = { "skin_software", 0x403e00u, 4, pre_fs, post_gen, rep_gen },
    [H_M_DRAW_INDEXED] = { "draw_indexed", 0x404e40u, 4, pre_fs, post_gen, rep_gen },
    [H_M_DRAW_SOFTWARE] = { "draw_software", 0x404fd0u, 4, pre_fs, post_gen, rep_gen },
    [H_M_RESET_457C20] = { "reset_457c20", 0x457c20u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x457c10u },
    [H_M_GAME_WINDOW] = { "game_window", 0x40b3a0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_MOVIE_FREE] = { "movie_free", 0x40b550u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_FONT_FREE] = { "font_free", 0x406130u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x405ee5u },
    [H_M_INPUT_POLL] = { "input_poll", 0x465850u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_KEY_FILE] = { "key_file", 0x460000u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_FONT_NAME] = { "font_name", 0x406230u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_FONT_GONE] = { "font_gone", 0x405ee0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_EXE_FOLDER] = { "exe_folder", 0x4649e0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_LOADER_SHOP] = { "loader_shop", 0x458a10u, 0, pre_fs, post_gen, rep_gen, .entry = 1 },
    [H_M_LOADER_EXCHANGE] = { "loader_exchange", 0x458a60u, 0, pre_fs, post_gen, rep_gen, .entry = 1 },
    [H_M_LOADER_DUNGEON] = { "loader_dungeon", 0x458ab0u, 0, pre_fs, post_gen, rep_gen, .entry = 1 },
    [H_M_LOADER_START_SHOP] = { "loader_start_shop", 0x458b80u, 0, pre_fs, post_gen, rep_gen },
    [H_M_LOADER_START_EXCHANGE] = { "loader_start_exchange", 0x458bc0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_LOADER_START_DUNGEON] = { "loader_start_dungeon", 0x458c00u, 0, pre_fs, post_gen, rep_gen },
    [H_M_LINE_THROWN] = { "line_thrown", 0x46f060u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_EXCHANGE_TICK] = { "exchange_tick", 0x430900u, 0, pre_fs, post_gen, rep_gen },
    [H_M_DUNGEON_TICK] = { "dungeon_tick", 0x477180u, 0, pre_fs, post_gen, rep_gen },
    [H_M_OVER_START] = { "over_start", 0x47de90u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_OVER_TICK] = { "over_tick", 0x47dec0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SCENE_LEFT] = { "scene_left", 0x459130u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_ENDING_TICK] = { "ending_tick", 0x45ab90u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SHOP_ASSETS] = { "shop_assets", 0x45fdf0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_RESULT_ASSETS] = { "result_assets", 0x45fbd0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_OVER_ASSETS] = { "over_assets", 0x45fb00u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_OVER_ASSETS_FREE] = { "over_assets_free", 0x45faf0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_TITLE_ASSETS_FREE] = { "title_assets_free", 0x45f940u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SHOP_STARTED] = { "shop_started", 0x430e20u, 0, pre_fs, post_gen, rep_gen },
    [H_M_DUNGEON_DRAWN] = { "dungeon_drawn", 0x477b50u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_NEVER] = { "never", 0x47b5d0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_AI_41FAA0] = { "ai_41faa0", 0x41faa0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LORD_STRUCK] = { "lord_struck", 0x41fa20u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_STONE_TAKEN] = { "stone_taken", 0x4015f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_FOUND_NOTE] = { "found_note", 0x429e10u, 0, pre_fs, post_gen, rep_gen },
    [H_M_FOUND_IS] = { "found_is", 0x429e40u, 0, pre_fs, post_gen, rep_gen },
    [H_M_KIND_38_OVER] = { "kind_38_over", 0x446ba0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_TICK_9] = { "map_tick_9", 0x44ad80u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x440708u },
    [H_M_FOES_KEPT] = { "foes_kept", 0x44ae80u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_TICK_32] = { "map_tick_32", 0x44b150u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x44078fu },
    [H_M_MAP_TICK_42] = { "map_tick_42", 0x44c000u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x44070du },
    [H_M_MAP_TICK_43] = { "map_tick_43", 0x44c750u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x440712u },
    [H_M_KEEPER_TICK] = { "keeper_tick", 0x44d540u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LORD_GONE] = { "lord_gone", 0x44d7d0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_TICK_48] = { "map_tick_48", 0x44d990u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x440726u },
    [H_M_WRAITHS_KEPT] = { "wraiths_kept", 0x451fc0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_DUNGEON_CHOICE] = { "dungeon_choice", 0x476d60u, 0, pre_fs, post_gen, rep_gen },
    [H_M_DUNGEON_MENU_RESET] = { "dungeon_menu_reset", 0x476d70u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LIST_MENU_RESET] = { "list_menu_reset", 0x4308a0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_KEEPER_STOCK] = { "keeper_stock", 0x479500u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_HELPER_3] = { "helper_3", 0x470750u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_HELPER_1] = { "helper_1", 0x470930u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_HELPER_0] = { "helper_0", 0x470b20u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_HELPER_2] = { "helper_2", 0x470db0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CAST_VOICE] = { "cast_voice", 0x471210u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_FISH_PUT] = { "fish_put", 0x443960u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_AI_41C900] = { "ai_41c900", 0x41c900u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_AI_41EF40] = { "ai_41ef40", 0x41ef40u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_AI_425920] = { "ai_425920", 0x425920u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_AI_426150] = { "ai_426150", 0x426150u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_AI_4273A0] = { "ai_4273a0", 0x4273a0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAT_MUL] = { "mat_mul", 0x4806e0u, 12, pre_math, post_math, rep_gen },
    [H_M_MAT_MUL_TRANSPOSE] = { "mat_mul_transpose", 0x4809a9u, 12, pre_math, post_math, rep_gen },
    [H_M_MAT_TRANSPOSE] = { "mat_transpose", 0x480929u, 8, pre_math, post_math, rep_gen },
    [H_M_MAT_INVERSE] = { "mat_inverse", 0x480bf2u, 12, pre_math, post_math, rep_gen },
    [H_M_MAT_SCALING] = { "mat_scaling", 0x480fb3u, 16, pre_math, post_math, rep_gen },
    [H_M_MAT_TRANSLATION] = { "mat_translation", 0x481043u, 16, pre_math, post_math, rep_gen },
    [H_M_MAT_ROTATION_X] = { "mat_rotation_x", 0x4810c1u, 8, pre_math, post_math, rep_gen },
    [H_M_MAT_ROTATION_Y] = { "mat_rotation_y", 0x48115du, 8, pre_math, post_math, rep_gen },
    [H_M_MAT_ROTATION_Z] = { "mat_rotation_z", 0x4811fau, 8, pre_math, post_math, rep_gen },
    [H_M_MAT_ROTATION_AXIS] = { "mat_rotation_axis", 0x48129cu, 12, pre_math, post_math, rep_gen },
    [H_M_MAT_ROTATION_QUAT] = { "mat_rotation_quat", 0x4813b1u, 8, pre_math, post_math, rep_gen },
    [H_M_MAT_SHADOW] = { "mat_shadow", 0x4817d4u, 12, pre_math, post_math, rep_gen },
    [H_M_MAT_LOOK_AT] = { "mat_look_at", 0x4815ebu, 16, pre_math, post_math, rep_gen },
    [H_M_MAT_PERSPECTIVE] = { "mat_perspective", 0x481733u, 20, pre_math, post_math, rep_gen },
    [H_M_QUAT_SLERP] = { "quat_slerp", 0x481edau, 16, pre_math, post_math, rep_gen },
    [H_M_PLANE_NORMALIZE] = { "plane_normalize", 0x48211cu, 8, pre_math, post_math, rep_gen },
    [H_M_PLANE_FROM_POINT] = { "plane_from_point", 0x482282u, 12, pre_math, post_math, rep_gen },
    [H_M_VEC_NORMALIZE] = { "vec_normalize", 0x47fdd7u, 8, pre_math, post_math, rep_gen },
    [H_M_VEC_TRANSFORM] = { "vec_transform", 0x480049u, 12, pre_math, post_math, rep_gen },
    [H_M_VEC_TRANSFORM_COORD] = { "vec_transform_coord", 0x4800e7u, 12, pre_math, post_math, rep_gen },
    [H_M_WIN_MAIN] = { "win_main", 0x4662a0u, 16, NULL, NULL, rep_gen },   /* windows, devices */
    [H_M_WINDOW_MAKE] = { "window_make", 0x464a40u, 0, NULL, NULL, rep_gen },   /* windows, devices */
    [H_M_WINDOW_PROC] = { "window_proc", 0x4653c0u, 16, NULL, NULL, rep_gen, .entry = 1 },   /* windows, devices */
    [H_M_WINDOWS_NOTE] = { "windows_note", 0x401130u, 0, NULL, NULL, rep_gen },   /* windows, devices */
    [H_M_WINDOWS_BACK] = { "windows_back", 0x401150u, 0, NULL, NULL, rep_gen },   /* windows, devices */
    [H_M_WINDOW_NOTED] = { "window_noted", 0x401000u, 8, NULL, NULL, rep_gen, .entry = 1 },   /* windows, devices */
    [H_M_WINDOW_PUT_BACK] = { "window_put_back", 0x4010c0u, 8, NULL, NULL, rep_gen, .entry = 1 },   /* windows, devices */
    [H_M_DEVICE_MAKE] = { "device_make", 0x464c90u, 0, NULL, NULL, rep_gen },   /* windows, devices */
    [H_M_CAMERA_RESET] = { "camera_reset", 0x464c30u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MODEL_SLOT_INIT] = { "model_slot_init", 0x404030u, 12, NULL, NULL, rep_gen },   /* windows, devices */
    [H_M_MODEL_SLOTS_INIT] = { "model_slots_init", 0x431280u, 0, NULL, NULL, rep_gen },   /* windows, devices */
    [H_M_INPUT_MAKE] = { "input_make", 0x464fd0u, 0, NULL, NULL, rep_gen, .noeax = 1 },   /* windows, devices */
    [H_M_PAD_FOUND] = { "pad_found", 0x465220u, 8, NULL, NULL, rep_gen, .entry = 1 },   /* windows, devices */
    [H_M_PAD_AXIS_FOUND] = { "pad_axis_found", 0x4652c0u, 8, NULL, NULL, rep_gen, .entry = 1 },   /* windows, devices */
    [H_M_INPUT_DROP] = { "input_drop", 0x465190u, 0, NULL, NULL, rep_gen },   /* windows, devices */
    [H_M_ALL_DROP] = { "all_drop", 0x465330u, 0, NULL, NULL, rep_gen },   /* windows, devices */
    [H_M_SETTING_SAVE] = { "setting_save", 0x4643b0u, 0, NULL, NULL, rep_gen, .noeax = 1 },   /* windows, devices */
    [H_M_SETTINGS_SAVE] = { "settings_save", 0x464730u, 0, NULL, NULL, rep_gen, .noeax = 1 },   /* windows, devices */
    [H_M_RESTART] = { "restart", 0x465390u, 0, NULL, NULL, rep_gen, .noeax = 1 },   /* windows, devices */
    [H_M_SOUND_MAKE] = { "sound_make", 0x47b2d0u, 0, NULL, NULL, rep_gen, .noeax = 1 },   /* windows, devices */
    [H_M_SOUND_UNLOAD] = { "sound_unload", 0x47c390u, 0, NULL, NULL, rep_gen, .noeax = 1 },   /* windows, devices */
    [H_M_SOUND_DROP] = { "sound_drop", 0x47c460u, 0, NULL, NULL, rep_gen, .noeax = 1 },   /* windows, devices */
    [H_M_STATICS_INIT] = { "statics_init", 0x4c2cebu, 0, NULL, NULL, rep_gen, .noeax = 1 },   /* windows, devices */
    [H_M_FISH_LINE] = { "fish_line", 0x4617e0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_ITEM_LINE] = { "item_line", 0x478dd0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CLIPS_LOAD] = { "clips_load", 0x463f30u, 0, NULL, NULL, rep_gen, .noeax = 1 },   /* files */
    [H_M_TABLES_LOAD] = { "tables_load", 0x4619a0u, 0, NULL, NULL, rep_gen, .noeax = 1 },   /* files */
    [H_M_RNG_SEED] = { "rng_seed", 0x45d530u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SAMPLES_RESET] = { "samples_reset", 0x457d00u, 0, pre_fs, post_gen, rep_gen },
    [H_M_TITLE_BITS_RESET] = { "title_bits_reset", 0x4584f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_QUADS_RESET] = { "quads_reset", 0x4058b0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_WORLD_RESET] = { "world_reset", 0x457c40u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SETTINGS_LOAD] = { "settings_load", 0x4643f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SLOTS_RESET] = { "slots_reset", 0x466470u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_STORAGE_SIZE] = { "storage_size", 0x42ff30u, 0, pre_fs, post_gen, rep_gen },
    [H_M_STORAGE_OPEN] = { "storage_open", 0x42fd70u, 0, NULL, NULL, rep_gen, .noeax = 1 },   /* files */
    [H_M_FONT_FILES_LOAD] = { "font_files_load", 0x466590u, 0, NULL, NULL, rep_gen, .noeax = 1 },   /* files */
    [H_M_EFFECTS_DRAW] = { "effects_draw", 0x410f10u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_HER_TICK] = { "her_tick", 0x471280u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_HUD_DRAW] = { "hud_draw", 0x4079f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SHOTS_TICK] = { "shots_tick", 0x43b020u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_EFFECTS_TICK] = { "effects_tick", 0x40d2e0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_EFFECT_QUADS_FILL] = { "effect_quads_fill", 0x40b8a0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SHOT_HITS] = { "shot_hits", 0x438480u, 0, pre_fs, post_gen, rep_gen },
    [H_M_TOWN_TICK] = { "town_tick", 0x447eb0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x4406dbu },
    [H_M_LESSON_NEXT] = { "lesson_next", 0x44b520u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LESSON_TALKED] = { "lesson_talked", 0x44b550u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LESSON_CLEARED] = { "lesson_cleared", 0x44b5b0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LESSON_0] = { "lesson_0", 0x44b610u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LESSON_1] = { "lesson_1", 0x44b640u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LESSON_2] = { "lesson_2", 0x44b670u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LESSON_3] = { "lesson_3", 0x44b6a0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LESSON_4] = { "lesson_4", 0x44b6e0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LESSON_5] = { "lesson_5", 0x44b710u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LESSON_6] = { "lesson_6", 0x44b740u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LYING_TAKEN] = { "lying_taken", 0x46e9d0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_PAIR_CLIP] = { "pair_clip", 0x46fb00u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LIGHT_HIT] = { "light_hit", 0x471060u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_THROWN_TICK] = { "thrown_tick", 0x471170u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MARKS_STOOD] = { "marks_stood", 0x446ad0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_NAME_SHOW] = { "name_show", 0x407670u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_BUBBLE_AT] = { "bubble_at", 0x407770u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_BUBBLE_READ] = { "bubble_read", 0x407790u, 0, pre_fs, post_gen, rep_gen },
    [H_M_FIELD_9DBE614] = { "field_9dbe614", 0x447d80u, 0, pre_fs, post_gen, rep_gen },
    [H_M_SUMMON_COUNT] = { "summon_count", 0x4566c0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CLEAR_9E6F6E8] = { "clear_9e6f6e8", 0x4678b0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_HIDDEN_4] = { "hidden_4", 0x4011f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_HIDDEN_23] = { "hidden_23", 0x401240u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_HIDDEN_14_15] = { "hidden_14_15", 0x4012e0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_HIDDEN_12] = { "hidden_12", 0x401380u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_HIDDEN_44] = { "hidden_44", 0x4015a0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CLIP_TO] = { "clip_to", 0x41bb30u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_JELLY_ARM] = { "jelly_arm", 0x420f00u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_JELLY_STRUCK] = { "jelly_struck", 0x420f70u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_WYVERN_STRUCK] = { "wyvern_struck", 0x421740u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CRAB_STRUCK] = { "crab_struck", 0x424b70u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_HELD_BY] = { "held_by", 0x429dc0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_STILL_STRUCK] = { "still_struck", 0x4237f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CHEST_HOLDS] = { "chest_holds", 0x438360u, 0, pre_fs, post_gen, rep_gen },
    [H_M_LYING_PUT] = { "lying_put", 0x446760u, 0, pre_fs, post_gen, rep_gen },
    [H_M_FOUND_BEFORE] = { "found_before", 0x446d70u, 0, pre_fs, post_gen, rep_gen },
    [H_M_FOUND_HIDDEN] = { "found_hidden", 0x446da0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_WARP_ARM] = { "warp_arm", 0x447440u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SHADE_FELL] = { "shade_fell", 0x4554f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SHOP_OPEN] = { "shop_open", 0x479510u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CHEST_OPENED] = { "chest_opened", 0x437ef0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SHOWDOWN_TICK] = { "showdown_tick", 0x4567e0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x4407b2u },
    [H_M_PALACE_GATE_TICK] = { "palace_gate_tick", 0x454db0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x4407a3u },
    [H_M_SHADES_TICK] = { "shades_tick", 0x4558b0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x4407a8u },
    [H_M_LAST_STAIR_TICK] = { "last_stair_tick", 0x455f70u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x4407adu },
    [H_M_CRAB_TICK] = { "crab_tick", 0x44e070u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x440744u },
    [H_M_STORM_BROOD] = { "storm_brood", 0x453e30u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_TEMPEST_TICK] = { "tempest_tick", 0x453840u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x44078au },
    [H_M_WYVERN_TICK] = { "wyvern_tick", 0x453f50u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x440794u },
    [H_M_GOLEM_TICK] = { "golem_tick", 0x447600u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x440703u },
    [H_M_LORD_BROOD] = { "lord_brood", 0x44de20u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LORD_BEATEN] = { "lord_beaten", 0x446dd0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LORD_ROOM_SET] = { "lord_room_set", 0x43f260u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LEDGE_PATH_TICK] = { "ledge_path_tick", 0x4512f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x44075du },
    [H_M_STONE_LORD_TICK] = { "stone_lord_tick", 0x44e7c0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x440767u },
    [H_M_SPIRIT_ROOM_TICK] = { "spirit_room_tick", 0x451970u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x440762u },
    [H_M_TERRACES_TICK] = { "terraces_tick", 0x452bb0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x44077bu },
    [H_M_ASCENT_TICK] = { "ascent_tick", 0x457990u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x4407b7u },
    [H_M_WORM_HALL_TICK] = { "worm_hall_tick", 0x44f600u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x440735u },
    [H_M_AMBUSH_TICK] = { "ambush_tick", 0x44fbe0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x44073au },
    [H_M_CLOISTER_TICK] = { "cloister_tick", 0x454480u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x440799u },
    [H_M_FAR_SHORE_TICK] = { "far_shore_tick", 0x4505f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x44074eu },
    [H_M_GARDEN_TICK] = { "garden_tick", 0x453180u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x440780u },
    [H_M_CRATES_TICK] = { "crates_tick", 0x454980u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x44079eu },
    [H_M_NEST_HALL_TICK] = { "nest_hall_tick", 0x44ed30u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x44072bu },
    [H_M_NINE_MARKS_TICK] = { "nine_marks_tick", 0x4501a0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x44073fu },
    [H_M_NEST_BRIDGE_TICK] = { "nest_bridge_tick", 0x4522d0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x440771u },
    [H_M_RUIN_HALL_TICK] = { "ruin_hall_tick", 0x449b80u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x4406e5u },
    [H_M_RUIN_GATE_TICK] = { "ruin_gate_tick", 0x44a010u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x4406eau },
    [H_M_PLAINS_TICK] = { "plains_tick", 0x4494b0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .jsite = 0x4406e0u },
    [H_M_MEADOW_TICK] = { "meadow_tick", 0x44b7c0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MEADOW_STOCK] = { "meadow_stock", 0x44bd90u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SHOT_SPAWN] = { "shot_spawn", 0x441450u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LASTING_START] = { "lasting_start", 0x46fb50u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SPELL_CAST] = { "spell_cast", 0x46fbb0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_HER_WALK] = { "her_walk", 0x46ce40u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_FOOTING] = { "footing", 0x46cdb0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_KEPT_OUTSIDE] = { "kept_outside", 0x46ca00u, 0, pre_fs, post_gen, rep_gen },
    [H_M_AIMED_AT] = { "aimed_at", 0x470630u, 0, pre_fs, post_gen, rep_gen },
    [H_M_BOTH_SIDES] = { "both_sides", 0x42fc80u, 0, pre_fs, post_gen, rep_gen },
    [H_M_SIDE_OF] = { "side_of", 0x42fcf0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_SHOT_THROWN] = { "shot_thrown", 0x442580u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MESH_SHADED] = { "mesh_shaded", 0x404ae0u, 4, pre_fs, post_gen, rep_gen },
    [H_M_MAP_TALK_TICK] = { "map_talk_tick", 0x4013d0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_GAUGE_FRAME_DRAW] = { "gauge_frame_draw", 0x407830u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_ACTOR_SIGHTED] = { "actor_sighted", 0x46eab0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_SPELL_LINE] = { "spell_line", 0x46ecc0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_SEGMENTS_CROSS] = { "segments_cross", 0x42fb10u, 0, pre_fs, post_gen, rep_gen },
    [H_M_EVENT_DRAW] = { "event_draw", 0x45b270u, 0, pre_font, post_font, rep_gen, .noeax = 1, .jsite = 0x45abf5u },
    [H_M_QUAD_ADD_WHOLE] = { "quad_add_whole", 0x405bc0u, 0, pre_quad, post_quad, rep_gen, .noeax = 1 },
    [H_M_PAUSE_BLUR] = { "pause_blur", 0x459a90u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_VIEW_MADE] = { "view_made", 0x401640u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CAMERA_TICK] = { "camera_tick", 0x43e790u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_PART_POSE] = { "part_pose", 0x401a30u, 12, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MESH_SHOW] = { "mesh_show", 0x405160u, 4, pre_fs, post_gen, rep_gen },
    [H_M_MESH_PLAIN] = { "mesh_plain", 0x404720u, 4, pre_fs, post_gen, rep_gen },
    [H_M_MESH_SKINNED] = { "mesh_skinned", 0x404790u, 4, pre_fs, post_gen, rep_gen },
    [H_M_MODEL_POSE] = { "model_pose", 0x404570u, 12, pre_fs, post_gen, rep_gen },
    [H_M_MODEL_PLACE] = { "model_place", 0x4052a0u, 4, pre_fs, post_gen, rep_gen },
    [H_M_MODEL_SHOW] = { "model_show", 0x4054f0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_PARTS_SHOW] = { "parts_show", 0x4051f0u, 8, pre_fs, post_gen, rep_gen },
    [H_M_FRAME_MATRICES] = { "frame_matrices", 0x404680u, 4, pre_fs, post_gen, rep_gen },
    [H_M_FRAME_CLEARED] = { "frame_cleared", 0x4046e0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_POSE_ACTOR] = { "pose_actor", 0x405290u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_DROPS_DRAW] = { "drops_draw", 0x40f850u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_BOUND_RESET] = { "bound_reset", 0x410ed0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_BOUND_TEXTURE] = { "bound_texture", 0x410ee0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_ACTORS_DRAW] = { "actors_draw", 0x4360f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SHADOWS_DRAW] = { "shadows_draw", 0x434af0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_QUAD_SHADE] = { "quad_shade", 0x40b880u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_WATER_DRAW] = { "water_draw", 0x432780u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SUN_DRAW] = { "sun_draw", 0x406ca0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_FLARE_DRAW] = { "flare_draw", 0x4069f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_VIEW_KEPT] = { "view_kept", 0x478910u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_VIEW_SET] = { "view_set", 0x478a70u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_ON_SCREEN] = { "on_screen", 0x478c80u, 0, pre_fs, post_gen, rep_gen },
    [H_M_PROJECTED] = { "projected", 0x478d70u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_VIEW_SCALE] = { "view_scale", 0x478d00u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_ACTOR_MODEL_DRAW] = { "actor_model_draw", 0x431ad0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_IN_SIGHT] = { "in_sight", 0x478b10u, 0, pre_fs, post_gen, rep_gen },
    [H_M_SHEET_DRAW] = { "sheet_draw", 0x4346d0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_PARTY_DRAW] = { "party_draw", 0x432330u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_OBJECTS_DRAW] = { "objects_draw", 0x433a60u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_FIELD_DRAW] = { "field_draw", 0x434000u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_WALKERS_DRAW_0] = { "walkers_draw_0", 0x433fe0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_WALKERS_DRAW_1] = { "walkers_draw_1", 0x433ff0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_LIGHT_SET] = { "light_set", 0x432f10u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LIGHT_AGAIN] = { "light_again", 0x432ea0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_DRAW] = { "map_draw", 0x4332f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_DRAW_CLEAR] = { "map_draw_clear", 0x433790u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_BLEND] = { "map_blend", 0x431340u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_STATES] = { "map_states", 0x431410u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_MATERIAL] = { "map_material", 0x431480u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MESH_DRAW] = { "mesh_draw", 0x431690u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SORT_PAIRS] = { "sort_pairs", 0x431780u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_FLAT_ACTORS_DRAW] = { "flat_actors_draw", 0x4317f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_PARTS] = { "map_parts", 0x42e000u, 0, pre_fs, post_gen, rep_gen },
    [H_M_SHOP_TICK] = { "shop_tick", 0x479b50u, 0, pre_fs, post_gen, rep_gen },
    [H_M_SHOP_RESTOCK] = { "shop_restock", 0x479570u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SHOP_SAY] = { "shop_say", 0x4798a0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_ITEM_ROOM] = { "item_room", 0x46e6a0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_SHOP_DRAW] = { "shop_draw", 0x47a6d0u, 0, pre_font, post_font, rep_gen, .noeax = 1 },
    [H_M_PROLOGUE_DRAW] = { "prologue_draw", 0x467be0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_TITLE_SCREEN_DRAW] = { "title_screen_draw", 0x47d3e0u, 0, pre_font, post_font, rep_gen, .noeax = 1 },
    [H_M_MAP_LIST_DRAW] = { "map_list_draw", 0x477b60u, 0, pre_font, post_font, rep_gen, .noeax = 1 },
    [H_M_EQUIP_BOX_DRAW] = { "equip_box_draw", 0x4072a0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_TELLER_TICK] = { "map_teller_tick", 0x477800u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_ITEM_PAGE_DRAW] = { "item_page_draw", 0x46b230u, 0, pre_font, post_font, rep_gen, .noeax = 1 },
    [H_M_EQUIP_PAGE_DRAW] = { "equip_page_draw", 0x469da0u, 0, pre_font, post_font, rep_gen, .noeax = 1 },
    [H_M_MAGIC_PAGE_DRAW] = { "magic_page_draw", 0x46a9b0u, 0, pre_font, post_font, rep_gen, .noeax = 1 },
    [H_M_OPTIONS_PAGE_DRAW] = { "options_page_draw", 0x46ac10u, 0, pre_font, post_font, rep_gen, .noeax = 1 },
    [H_M_FISH_PAGE_DRAW] = { "fish_page_draw", 0x46ae90u, 0, pre_font, post_font, rep_gen, .noeax = 1 },
    [H_M_PAUSE_MENU_DRAW] = { "pause_menu_draw", 0x46ba50u, 0, pre_font, post_font, rep_gen, .noeax = 1 },
    [H_M_GLYPH_GET] = { "glyph_get", 0x466ee0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_GLYPH_TGA] = { "glyph_tga", 0x467330u, 0, pre_fs, post_gen, rep_gen },
    [H_M_DBG_DRAW] = { "dbg_draw", 0x457d60u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MENU_PAGE_1] = { "menu_page_1", 0x468fd0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_WINDOW_FRAME] = { "window_frame", 0x46b690u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_EXCHANGE_DRAW] = { "exchange_draw", 0x430af0u, 0, pre_font, post_font, rep_gen, .noeax = 1 },
    [H_M_MAP_TELLER_DRAW] = { "map_teller_draw", 0x430e30u, 0, pre_font, post_font, rep_gen, .noeax = 1 },
    [H_M_FADE_OVER_DRAW] = { "fade_over_draw", 0x459790u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_COUNTER_DRAW] = { "counter_draw", 0x458320u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_WORLDMAP_DRAW] = { "worldmap_draw", 0x478690u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MENU_PAGE_2] = { "menu_page_2", 0x468e10u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MENU_PAGE_3] = { "menu_page_3", 0x468b30u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SCREEN_RELEASE] = { "screen_release", 0x4616f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_TEXT_DRAW] = { "text_draw", 0x466d00u, 0, pre_font, post_font, rep_gen, .noeax = 1, .fret = 1 },
    [H_M_TEXT_SHOWN] = { "text_shown", 0x4676e0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1, .fret = 1 },
    [H_M_QUAD_ADD] = { "quad_add", 0x405980u, 0, pre_quad, post_quad, rep_gen, .noeax = 1 },
    [H_M_QUAD_ADD_MIRRORED] = { "quad_add_mirrored", 0x4058d0u, 0, pre_quad, post_quad, rep_gen, .noeax = 1 },
    [H_M_QUAD_ADD_PIXELS] = { "quad_add_pixels", 0x405910u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_QUAD_TURNED] = { "quad_turned", 0x407160u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_TEXT_CENTRED] = { "text_centred", 0x467550u, 0, pre_font, post_font, rep_gen, .noeax = 1 },
    [H_M_TEXT_REVEALED] = { "text_revealed", 0x40a750u, 0, pre_fs, post_gen, rep_gen },
    [H_M_WIDE_TEXTURE] = { "wide_texture", 0x464f40u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SMALL_TEXTURE] = { "small_texture", 0x464f90u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_QUAD_FLUSH] = { "quad_flush", 0x405e00u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_TEXT_AT] = { "text_at", 0x4060d0u, 0, pre_font, post_font, rep_gen },
    [H_M_FONT_SIZE] = { "font_size", 0x4063d0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_TARGET_BACK] = { "target_back", 0x406880u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_TARGET_TAKE] = { "target_take", 0x4068d0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_PAIR_LISTED] = { "pair_listed", 0x42a1d0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_ARROW_DRAW] = { "arrow_draw", 0x4307f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SPEECH_RESET] = { "speech_reset", 0x430df0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_NUMBER_DIGITS] = { "number_digits", 0x4467c0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_POPUP_ADD] = { "popup_add", 0x4469b0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_PARTNER_HIT] = { "partner_hit", 0x4473a0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_1_OPEN] = { "map_kind_1_open", 0x44b770u, 0, pre_fs, post_gen, rep_gen },
    [H_M_TABLE_9E0CF38_CLEAR] = { "table_9e0cf38_clear", 0x45e190u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_PAUSE_WASH] = { "pause_wash", 0x459960u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SCREEN_TEXTURES] = { "screen_textures", 0x464ec0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_WORLDMAP_SHUFFLE] = { "worldmap_shuffle", 0x477430u, 0, pre_fs, post_gen, rep_gen },
    [H_M_WORLDMAP_MUSIC] = { "worldmap_music", 0x477510u, 0, pre_fs, post_gen, rep_gen },
    [H_M_SLOT_336C_CLEAR] = { "slot_336c_clear", 0x479060u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_BANNER_DRAW] = { "banner_draw", 0x479a40u, 0, pre_font, post_font, rep_gen, .noeax = 1 },
    [H_M_VALUE_5319D4] = { "value_5319d4", 0x47c640u, 0, pre_fs, post_gen, rep_gen },
    [H_M_DRAW_STATES] = { "draw_states", 0x47d2e0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LEAVE_MENU_DRAW] = { "leave_menu_draw", 0x47e040u, 0, pre_font, post_font, rep_gen, .noeax = 1 },
    [H_M_SAVE_PLACE] = { "save_place", 0x446bd0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_MAP_KIND_1_RESET] = { "map_kind_1_reset", 0x44b4a0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_9] = { "map_kind_9", 0x44ad00u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_16] = { "map_kind_16", 0x44afc0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_24] = { "map_kind_24", 0x451c50u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_32] = { "map_kind_32", 0x44b0f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_41] = { "map_kind_41", 0x44b2b0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_42] = { "map_kind_42", 0x44bf60u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_43] = { "map_kind_43", 0x44c5d0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_44] = { "map_kind_44", 0x44c9f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_45] = { "map_kind_45", 0x44cd60u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_46] = { "map_kind_46", 0x44d100u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_47] = { "map_kind_47", 0x44d450u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_26] = { "map_kind_26", 0x452150u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_27] = { "map_kind_27", 0x4525b0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_28] = { "map_kind_28", 0x452980u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_29] = { "map_kind_29", 0x452e60u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_30] = { "map_kind_30", 0x453350u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_31] = { "map_kind_31", 0x453710u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_34] = { "map_kind_34", 0x4542d0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_35] = { "map_kind_35", 0x4547f0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_36] = { "map_kind_36", 0x454ba0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_37] = { "map_kind_37", 0x455540u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_38] = { "map_kind_38", 0x455d40u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_40] = { "map_kind_40", 0x457940u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_0] = { "map_kind_0", 0x447db0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_1] = { "map_kind_1", 0x449340u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_2] = { "map_kind_2", 0x449a00u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_3] = { "map_kind_3", 0x449e10u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_4] = { "map_kind_4", 0x44a2c0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_6] = { "map_kind_6", 0x44a630u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_7] = { "map_kind_7", 0x44a9a0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_8] = { "map_kind_8", 0x4474d0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_10] = { "map_kind_10", 0x44eb60u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_11] = { "map_kind_11", 0x44f020u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_12] = { "map_kind_12", 0x44f460u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_13] = { "map_kind_13", 0x44f9c0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_14] = { "map_kind_14", 0x450020u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_15] = { "map_kind_15", 0x44df40u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_18] = { "map_kind_18", 0x450460u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_19] = { "map_kind_19", 0x450870u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_20] = { "map_kind_20", 0x450d20u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_21] = { "map_kind_21", 0x451160u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_22] = { "map_kind_22", 0x451780u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_23] = { "map_kind_23", 0x44e700u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_33] = { "map_kind_33", 0x453f10u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_KIND_39] = { "map_kind_39", 0x4566d0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LOADING_DRAW] = { "loading_draw", 0x458cb0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_PLAYER_RINGS_DRAW] = { "player_rings_draw", 0x40ade0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_ITEM_BOX_DRAW] = { "item_box_draw", 0x40b0d0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SPEECH_DRAW] = { "speech_draw", 0x40a800u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_STAFF_DRAW] = { "staff_draw", 0x41b280u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SHARED_TEXTURES_LOAD] = { "shared_textures_load", 0x45f650u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_ACTOR_HURT] = { "actor_hurt", 0x42a210u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_PLAYER_HURT] = { "player_hurt", 0x46f950u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_PLAYER_HEAL] = { "player_heal", 0x46e510u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_PLAYER_GROW] = { "player_grow", 0x46e5b0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_NUMBER_SHOW] = { "number_show", 0x446a20u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_ITEM_ADD] = { "item_add", 0x46e700u, 0, pre_fs, post_gen, rep_gen },
    [H_M_MAP_ACTORS] = { "map_actors", 0x429e80u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_PATHS_TICK] = { "paths_tick", 0x4249a0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_PATH_START] = { "path_start", 0x424940u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_LOADER_BUSY] = { "loader_busy", 0x45b260u, 0, pre_fs, post_gen, rep_gen },
    [H_M_LOAD_SCENE_2] = { "load_scene_2", 0x45f9c0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_LOAD_SCENE_7] = { "load_scene_7", 0x45fef0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_TITLE_DRAW] = { "title_draw", 0x45abf0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_PAIR_9E88928_RESET] = { "pair_9e88928_reset", 0x476d50u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_PLAYER_OVERLAY] = { "player_overlay", 0x40adc0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_ITEM_NOTICE] = { "item_notice", 0x40b080u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_VALUE_57CDE8] = { "value_57cde8", 0x407760u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SCENE_8_DRAW] = { "scene_8_draw", 0x4788e0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CAMERA_SET] = { "camera_set", 0x4413c0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_DOWN_NOTICE] = { "down_notice", 0x401290u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_TITLE_MENU_TICK] = { "title_menu_tick", 0x47c650u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_FRAME_DRAW] = { "frame_draw", 0x45a180u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_AI_423FF0] = { "ai_423ff0", 0x423ff0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_AI_423800] = { "ai_423800", 0x423800u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_AI_4217E0] = { "ai_4217e0", 0x4217e0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_AI_421040] = { "ai_421040", 0x421040u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_AI_4278C0] = { "ai_4278c0", 0x4278c0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_AI_422DB0] = { "ai_422db0", 0x422db0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_AI_424C00] = { "ai_424c00", 0x424c00u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_AI_41D2E0] = { "ai_41d2e0", 0x41d2e0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_ACTORS_RUN] = { "actors_run", 0x42d220u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CLIPS_FADE] = { "clips_fade", 0x420dd0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_AI_422B00] = { "ai_422b00", 0x422b00u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_NOTICE] = { "notice", 0x46ec70u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SCENE_LIFT] = { "scene_lift", 0x446e40u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SCENE_ARRIVAL] = { "scene_arrival", 0x4556b0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_SCENE_MAP] = { "scene_map", 0x446ff0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_ACTORS_ANIMATE] = { "actors_animate", 0x41bb80u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_TICK] = { "map_tick", 0x4406b0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_FALL_CHECK] = { "fall_check", 0x447bd0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_DONE] = { "map_done", 0x446c10u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_PICKUP_TAKE] = { "pickup_take", 0x46e770u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_FIELD_STEP] = { "field_step", 0x440890u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_TRI_SET] = { "tri_set", 0x42e900u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_TRIS_BUILD] = { "tris_build", 0x42e380u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_COLLISION_LOAD] = { "collision_load", 0x45e6d0u, 0, NULL, NULL, rep_gen },
    [H_M_MAP_LOAD] = { "map_load", 0x460750u, 0, NULL, NULL, rep_gen, .noeax = 1 },
    [H_M_MESHES_RESET] = { "meshes_reset", 0x42e040u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_CHARS_USED] = { "chars_used", 0x42df80u, 0, NULL, NULL, rep_gen, .noeax = 1 },
    [H_M_FLOOR_MASK] = { "floor_mask", 0x4604f0u, 0, NULL, NULL, rep_gen, .noeax = 1 },
    [H_M_OBJECT_PLACE] = { "object_place", 0x4465a0u, 0, pre_fs, post_gen, rep_gen },
    [H_M_OBJECTS_TICK] = { "objects_tick", 0x43a990u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_MARKERS] = { "map_markers", 0x42e060u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_RECORDS_9CE2834_RESET] = { "records_9ce2834_reset", 0x40d2c0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_TIMER_57CE0C_RESET] = { "timer_57ce0c_reset", 0x40b0a0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_MAP_START] = { "map_start", 0x437740u, 0, pre_fs, post_gen, rep_gen },
    [H_M_BOSS_END_RESET] = { "boss_end_reset", 0x43f250u, 0, pre_fs, post_gen, rep_gen },
    [H_M_KILLS_RESET] = { "kills_reset", 0x401170u, 0, pre_fs, post_gen, rep_gen },
    [H_M_RECORDS_RESET] = { "records_reset", 0x40d250u, 0, pre_fs, post_gen, rep_gen },
    [H_M_BUBBLE_RESET] = { "bubble_reset", 0x407020u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_M_ACTORS_RESET] = { "actors_reset", 0x41b760u, 0, pre_fs, post_gen, rep_gen },
    [H_M_MAP_MESH_LOAD] = { "map_mesh_load", 0x45efa0u, 0, NULL, NULL, rep_gen },
    [H_X_MESH_INIT] = { "mesh_init", 0x4016c0u, 0, pre_fs, post_gen, rep_gen },
    [H_X_FRAME_ADD_MESH] = { "frame_add_mesh", 0x402270u, 4, pre_fs, post_gen, rep_gen },
    [H_X_TREE_ADD_ANIM] = { "tree_add_anim", 0x4027a0u, 4, pre_fs, post_gen, rep_gen },
    [H_X_FRAME_FIND] = { "frame_find", 0x4021b0u, 4, pre_fs, post_gen, rep_gen },
    [H_X_MESH_SKIN] = { "mesh_skin", 0x403ef0u, 4, NULL, NULL, rep_gen },
    [H_X_MESH_LOAD] = { "mesh_load", 0x402ed0u, 12, NULL, NULL, rep_gen },
    [H_X_TEXTURE_LOAD] = { "texture_load", 0x45e4b0u, 0, NULL, NULL, rep_gen, .noeax = 1 },
    [H_X_FRAME_ADD_CHILD] = { "frame_add_child", 0x402230u, 4, pre_fs, post_gen, rep_gen },
    [H_X_TREE_FIND] = { "tree_find", 0x4027c0u, 4, pre_fs, post_gen, rep_gen },
    [H_X_XOBJ_PARSE] = { "xobj_parse", 0x402bf0u, 16, NULL, NULL, rep_gen },
    [H_X_XOBJ_ANIMSET] = { "xobj_animset", 0x4033b0u, 16, NULL, NULL, rep_gen },
    [H_X_XOBJ_ANIM] = { "xobj_anim", 0x403540u, 16, NULL, NULL, rep_gen },
    [H_X_FRAME_SUM] = { "frame_sum", 0x402280u, 12, pre_walk, post_walk, rep_gen },
    [H_X_FRAME_FARTHEST] = { "frame_farthest", 0x4023f0u, 12, pre_walk, post_walk, rep_gen },
    [H_X_MODEL_SHADERS] = { "model_shaders", 0x4040a0u, 0, NULL, NULL, rep_gen },
    [H_X_MODEL_OPEN] = { "model_open", 0x402820u, 4, NULL, NULL, rep_gen },
    [H_X_TREE_INIT] = { "tree_init", 0x402750u, 0, pre_fs, post_gen, rep_gen },
    [H_X_FRAME_INIT] = { "frame_init", 0x401820u, 0, pre_fs, post_gen, rep_gen },
    [H_X_FRAME_BIND_BONES] = { "frame_bind_bones", 0x402b60u, 4, pre_fs, post_gen, rep_gen },
    [H_X_MODEL_DROP_TREE] = { "model_drop_tree", 0x405620u, 0, NULL, NULL, rep_gen },
    [H_X_TREE_BOUNDS] = { "tree_bounds", 0x402580u, 0, pre_fs, post_gen, rep_gen },
    [H_TURN_TO] = { "turn_towards", 0x46c890u, 0, pre_none, post_turn_to, rep_turn_to, .fret = 1 },
    [H_BROOD] = { "golem_brood", 0x429d00u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_428D60] = { "ai_428d60", 0x428d60u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_429410] = { "ai_429410", 0x429410u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_4290D0] = { "ai_4290d0", 0x4290d0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_4295A0] = { "ai_4295a0", 0x4295a0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_EFFECT] = { "effect_spawn", 0x443b50u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_SHOTS] = { "shots_spawn", 0x4426c0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_SHOT_SERIAL] = { "shot_serial", 0x441440u, 0, pre_fs, post_gen, rep_gen },
    [H_ACTOR_SLOT] = { "actor_slot", 0x41b8b0u, 0, pre_fs, post_gen, rep_gen },
    [H_ACTOR_SPAWN] = { "actor_spawn", 0x41de00u, 0, pre_fs, post_gen, rep_gen },
    [H_HP_SCALE] = { "actor_hp_scale", 0x41b7e0u, 0, pre_none, post_hp_scale, rep_hp_scale, .fret = 1 },
    [H_AI_41BCE0] = { "ai_41bce0", 0x41bce0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_41BEC0] = { "ai_41bec0", 0x41bec0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_428680] = { "ai_428680", 0x428680u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_428970] = { "ai_428970", 0x428970u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_41F380] = { "ai_41f380", 0x41f380u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_41C0C0] = { "ai_41c0c0", 0x41c0c0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_426800] = { "ai_426800", 0x426800u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_426C70] = { "ai_426c70", 0x426c70u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_426EF0] = { "ai_426ef0", 0x426ef0u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_41E610] = { "ai_41e610", 0x41e610u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
    [H_AI_41DF10] = { "ai_41df10", 0x41df10u, 0, pre_fs, post_gen, rep_gen, .noeax = 1 },
#define CMD(i, va, n) [H_CMD0 + i] = { "evt_cmds", va, 0, pre_fs, post_gen, rep_gen, .entry = 1, .steal = n }   /* reached through the parsed script only */
    CMD(0, 0x45c140u, 11), CMD(1, 0x45c160u, 9), CMD(2, 0x45c170u, 9), CMD(3, 0x45c180u, 9), CMD(4, 0x45c190u, 14),
    CMD(5, 0x45c1b0u, 8), CMD(6, 0x45c1d0u, 7), CMD(7, 0x45c220u, 7), CMD(8, 0x45c280u, 8), CMD(9, 0x45c2a0u, 8),
    CMD(10, 0x45c2c0u, 8), CMD(11, 0x45c2e0u, 8), CMD(12, 0x45c300u, 8), CMD(13, 0x45c330u, 8), CMD(14, 0x45c350u, 8),
    CMD(15, 0x45c370u, 5), CMD(16, 0x45c420u, 7), CMD(17, 0x45c510u, 8), CMD(18, 0x45c540u, 8), CMD(19, 0x45c560u, 8),
    CMD(20, 0x45c5a0u, 8), CMD(21, 0x45c5c0u, 8), CMD(22, 0x45c5e0u, 8), CMD(23, 0x45c600u, 9), CMD(24, 0x45c610u, 8),
    CMD(25, 0x45c640u, 8), CMD(26, 0x45c670u, 5), CMD(27, 0x45c680u, 9), CMD(28, 0x45c6b0u, 14),
#undef CMD
};

static void bind_port(void)
{
    r_tgt = iat_lookup("timeGetTime"); r_qpc = iat_lookup("QueryPerformanceCounter");
    r_qpf = iat_lookup("QueryPerformanceFrequency"); r_sleep = iat_lookup("Sleep"); r_close = iat_lookup("CloseHandle");
    g_sys.timeGetTime = b_tgt; g_sys.QueryPerformanceCounter = b_qpc; g_sys.QueryPerformanceFrequency = b_qpf; g_sys.Sleep = b_sleep; g_sys.CloseHandle = b_close;
    g_app_calls.pad_poll = b_pad_poll; g_app_calls.scene_update = b_scene_update; g_app_calls.audio_update = b_audio_update;
    g_pacer_calls.clock_read = b_clock_read; g_pacer_calls.clock_before = b_clock_before; g_pacer_calls.clock_after = b_clock_after;
    g_pacer_calls.scene_draw = b_scene_draw; g_pacer_calls.sprintf3 = b_sprintf3; g_pacer_calls.sleep = b_pacer_sleep;
    g_pacer_calls.dbg_buf = b_dbg_buf;
    g_scene_calls.call = b_scene_call;
    g_audio_calls.call = b_audio_call; g_audio_calls.buf = b_audio_buf;
    g_loader_calls.call = b_loader_call;
    g_gate.call = b_gate_call; g_gate.callf = b_gate_callf; g_gate.buf = b_gate_buf; g_sys.CreateThread = b_create_thread;
    g_sys.MessageBoxA = b_msgbox; g_sys.wsprintfA = b_wsprintf; g_sys.PostMessageA = b_post; g_sys.GetPrivateProfileIntA = b_ini;
    g_sys.CreateCompatibleDC = b_ccdc; g_sys.CreateFontA = b_font; g_sys.SelectObject = b_selobj; g_sys.DeleteObject = b_delobj;
    font_count_install();
}

void rh_hooks_install(void)
{
    if (!O.hooks) return;
    bind_port();
    build_common();
    static struct { uint32_t va, stub; } late[H_N]; int n_late = 0;
    char *b = strdup(O.hooks);
    for (char *t = strtok(b, ","); t; t = strtok(NULL, ",")) {
        char *c = strchr(t, ':'); if (!c) rh_fatal("bad --hook item '%s' (want mode:name[@N])", t);
        *c = 0; const char *mode = t; char *name = c + 1;
        uint32_t every = 1; char *at = strchr(name, '@'); if (at) { *at = 0; every = strtoul(at + 1, 0, 0); }
        int m = !strcmp(mode, "shadow") ? 1 : !strcmp(mode, "replace") ? 2 : !strcmp(mode, "off") ? 0 : -1;
        if (m < 0) rh_fatal("bad hook mode '%s'", mode);
        int found = 0;
        for (int i = 0; i < H_N; i++) {
            hook_t *h = &H[i];
            if (strcmp(h->name, name)) continue;
            found++;
            h->mode = m; h->every = every;
            if (!m) continue;
            if (m == 2 && !h->rep) rh_fatal("hook %s: shadow only (no replace body)", name);
            if (m == 1 && !h->post) rh_fatal("hook %s: replace only", name);
            void *stub = entry_stub(i);
            if (O.standalone) {   /* no retail code: a jmp at the entry is the only way in (calls, pointers, gates) */
                if (m != 2) rh_fatal("hook %s: --standalone runs no retail code to shadow", name);
                rh_sa_thunk(h->va, stub, h->name);
                continue;
            }
            int n = h->va == VA_INPUT ? 0 : redirect_calls(h->va, stub);   /* that call is hook_input's: the script's masks */
            if (h->jsite) {   /* the tail jmp: E9 rel32 to va */
                uint8_t *j = (uint8_t *)(uintptr_t)h->jsite;
                if (j[0] != 0xE9 || h->jsite + 5 + *(int32_t *)(j + 1) != h->va) rh_fatal("hook %s: no jmp %08x at %08x", name, h->va, h->jsite);
                *(int32_t *)(j + 1) = (int32_t)(A(stub) - (h->jsite + 5));
                n++;
            }
            if (h->va == VA_TICK) { g_va_tick = A(stub); n++; }   /* rhost's own tick calls the pacer (rh_call_tick) */
            if (h->va == VA_INPUT) { g_va_input = A(stub); n++; }   /* only a recording polls the devices (rhost.c hook_input) */
            if (O.survey && m == 2) rh_sa_thunk(h->va, stub, h->name);   /* the survey: the standalone's entry thunks too */
            else if (h->entry && m == 2) {   /* reached through a pointer: a jmp at the entry (replace runs none of the body) */
                late[n_late].va = h->va; late[n_late++].stub = A(stub);   /* after the loop: its first 5 bytes may be another row's only call site (0x458a60) */
                n++;
            }
            else if (h->entry && m == 1 && h->steal) { entry_detour(h, stub); n++; }
            /* the survey's entry thunk is the way in by itself: an earlier row's 5-byte thunk may have overwritten the only call site
             * (0x405533, the one call of 0x405550, is inside 0x405530's first 5 bytes) */
            if (O.survey && m == 2) n++;
            rh_log("hook %s:%s @%08x every=%u: %d call sites\n", mode, name, h->va, every, n);
            if (!n) rh_fatal("hook %s @%08x: no direct call sites", name, h->va);
        }
        if (!found) rh_fatal("unknown hook '%s'", name);
    }
    for (int i = 0; i < n_late; i++) { uint8_t *j = (uint8_t *)(uintptr_t)late[i].va; j[0] = 0xE9; *(int32_t *)(j + 1) = (int32_t)(late[i].stub - (late[i].va + 5)); }
    free(b);
    if (O.standalone || O.survey) rh_sa_thunks_done();
}

void rh_hooks_report(void)
{
    /* one line per name (rows of one name summed) */
    for (int i = 0; i < H_N; i++) {
        hook_t *h = &H[i];
        if (!h->mode) continue;
        int seen = 0;
        for (int k = 0; k < i; k++) if (!strcmp(H[k].name, h->name)) seen = 1;
        if (seen) continue;
        long calls = 0, cmp = 0, div = 0, sk = 0; const char *first = "";
        for (int k = i; k < H_N; k++) {
            if (strcmp(H[k].name, h->name)) continue;
            calls += H[k].calls; cmp += H[k].compared; div += H[k].diverge; sk += H[k].skipped;
            if (!*first && H[k].first[0]) first = H[k].first;
        }
        if (h->mode == 1)
            rh_log("hook-result shadow %s calls=%ld diverge=%ld skipped=%ld compared=%ld%s%s\n", h->name, calls, div, sk, cmp - sk,   /* really compared: a skipped call (nested in another shadow, host effects) proves nothing */
                   *first ? " first: " : "", first);
        else rh_log("hook-result replace %s calls=%ld\n", h->name, calls);
        if (h->entry)   /* the script commands: which of them this run reached */
            for (int k = i; k < H_N; k++)
                if (H[k].entry && H[k].calls && !strcmp(H[k].name, h->name))
                    rh_log("hook-row %s %08x calls=%ld compared=%ld\n", h->name, H[k].va, H[k].calls, H[k].compared - H[k].skipped);
    }
    if (g_gate_calls) rh_log("hook-note gates calls=%ld\n", g_gate_calls);
}

/* ---- --probe FILE: code no scenario reaches. A line "FRAME VA ARG,ARG,.. VA=DWORD VA=DWORD .." (hex; - = no arguments) = at that frame's boundary: write those
 * dwords, call retail's function with the arguments, put the state back as it was, call the port's, compare everything (a VA inside .text = a callee stubbed on both sides: what starts threads or
 * frees textures; the full-state
 * shadow's compare); then undo it all. The run's own end state must still equal the pure one: a probe leaves nothing. ---- */
extern uint32_t g_gesp;
static struct { uint32_t at, was; } g_ptext[1024]; static int g_nptext;
/* the probe after its frame and VA: arguments into fr (→ how many), the state put aside, the dwords written */
static int probe_set(char *p, uint32_t va, hframe *fr, const char *line)
{
    memset(fr, 0, sizeof *fr);
    for (int i = 0; i < H_N; i++) if (H[i].va == va) fr->h = &H[i];
    if (!fr->h || !fr->h->post) rh_fatal("--probe: %08x has no shadow row", va);
    int n = 0;
    while (*p == ' ') p++;
    if (*p == '@') { fr->ecx = strtoul(p + 1, &p, 16); if (*p == ',') p++; }   /* this */
    if (*p == '-') p++;                              /* no arguments */
    else while (*p && *p != ' ' && *p != '\n') {
        fr->a[n++] = strtoul(p, &p, 16);
        if (*p == ',' && n < 16) p++;
        else if (*p && *p != ' ' && *p != '\n') rh_fatal("--probe: bad arguments (none = -): %s", line);
    }
    rh_probe_save();
    for (;;) {
        while (*p == ' ') p++;
        if (!*p || *p == '\n') break;
        const uint32_t at = strtoul(p, &p, 16);
        if (*p++ != '=') rh_fatal("--probe: bad line %s", line);
        if (at < 0x4de000u) {                        /* retail's code, its imports: a callee stubbed for both sides */
            DWORD old;
            if (g_nptext == 1024 || !VirtualProtect((void *)(uintptr_t)at, 4, PAGE_EXECUTE_READWRITE, &old)) rh_fatal("--probe: cannot stub %08x", at);
            g_ptext[g_nptext].at = at; g_ptext[g_nptext++].was = G32(at);
        }
        else rh_probe_poke(at);
        G32(at) = strtoul(p, &p, 16);
    }
    fr->esp = g_gesp - 4u * (uint32_t)n - 4u;
    return n;
}
static void probe_undo(void)
{
    rh_probe_restore();
    while (g_nptext) { g_nptext--; G32(g_ptext[g_nptext].at) = g_ptext[g_nptext].was; }
}
static void probe_retail(hframe *fr, uint32_t va, int n)
{
    pre_fs(fr);
    fr->r_eax = gate_call(va, g_gesp, fr->ecx, fr->a, n);
    if (fr->h->fret) __asm__ volatile("fstpl %0" : "=m"(fr->r_st0));
}

/* ---- --mutants LIST: the port was built from a source holding every planted change, each active while chf_mut is its number (tools/port/mutate.py,
 * MUTATE.md). LIST = lines "NUMBER VA,VA..": the probes of those functions, one after the other until the first difference. A probe's retail half runs once
 * (then chf_mut = 0 against it: the baseline), after that the port alone. A mutant that faults, exits or uses 0.5 s of processor is put back here and
 * counts as caught; after each catch the baseline runs again: if it no longer holds, the process ends and the driver starts another. Several processes
 * share the list through files made in LIST.claims: a mutant claimed without a result line took its process down. ---- */
volatile int32_t chf_mut;
void (*rh_mutant_out)(const char *why);
typedef struct { char *line, *args; uint32_t va; int state; void *kept; hframe fr; } mprobe;   /* state: 0 not run yet, 1 good, 2 of no use */
static mprobe *g_mp; static int g_nmp; static uint32_t g_mpframe;
typedef struct { uint32_t va; int n, *ix; } mfn;      /* a function's probes, what caught last in front */
static mfn g_mfn[1024]; static int g_nmfn;
static struct { void *jb[5]; uint32_t esp, tid; volatile uint32_t on, seq, beat; char why[160], claim[MAX_PATH]; HANDLE thread; } g_mg;
static void __attribute__((noreturn, noinline)) mutant_back(void) { __asm__ volatile("cld\n\tfninit"); __builtin_longjmp(g_mg.jb, 1); }
static void mutant_out(const char *why)
{
    if (!g_mg.on || GetCurrentThreadId() != g_mg.tid) return;
    g_mg.on = 0; rh_mutant_out = 0; snprintf(g_mg.why, sizeof g_mg.why, "%s", why);
    mutant_back();
}
static void mutant_divert(CONTEXT *c) { g_mg.on = 0; rh_mutant_out = 0; c->Eip = A(mutant_back); c->Esp = ((g_mg.esp - 4096u) & ~15u) - 4u; c->EFlags &= ~0x500u; }
static LONG CALLBACK mutant_veh(EXCEPTION_POINTERS *e)
{
    const DWORD c = e->ExceptionRecord->ExceptionCode;
    if (!g_mg.on || GetCurrentThreadId() != g_mg.tid || c < 0xc0000000u || c == 0xe06d7363u) return EXCEPTION_CONTINUE_SEARCH;
    snprintf(g_mg.why, sizeof g_mg.why, "exception %08lx at %08lx", c, e->ContextRecord->Eip);
    mutant_divert(e->ContextRecord);
    return EXCEPTION_CONTINUE_EXECUTION;
}
static uint64_t mutant_cpu(void) { FILETIME a, b, k, u; if (!GetThreadTimes(g_mg.thread, &a, &b, &k, &u)) return 0; return (((uint64_t)u.dwHighDateTime << 32) + u.dwLowDateTime + ((uint64_t)k.dwHighDateTime << 32) + k.dwLowDateTime) / 10000; }
static DWORD WINAPI mutant_watch(void *u)
{
    uint32_t seq = 0; uint64_t cpu = 0; DWORD t0 = 0;
    uint32_t beat = 0; DWORD b0 = GetTickCount();
    for (;; Sleep(50)) {
        if (g_mg.beat != beat) { beat = g_mg.beat; b0 = GetTickCount(); }
        if (GetTickCount() - b0 > 30000) {           /* stuck outside the guard (a lock or the C library's memory overwritten): the process goes, its claim says where */
            CONTEXT c; memset(&c, 0, sizeof c); c.ContextFlags = CONTEXT_CONTROL; SuspendThread(g_mg.thread); GetThreadContext(g_mg.thread, &c);
            char b[96]; DWORD n = (DWORD)wsprintfA(b, "stuck at %08lx after: ", c.Eip);
            HANDLE h = CreateFileA(g_mg.claim, GENERIC_WRITE, 7, 0, OPEN_EXISTING, 0, 0);
            WriteFile(h, b, n, &n, 0); WriteFile(h, g_mg.why, (DWORD)lstrlenA(g_mg.why), &n, 0); CloseHandle(h);
            TerminateProcess(GetCurrentProcess(), 5);
        }
        if (!g_mg.on) continue;
        if (g_mg.seq != seq) { seq = g_mg.seq; cpu = mutant_cpu(); t0 = GetTickCount(); continue; }
        if (mutant_cpu() - cpu < 500 && GetTickCount() - t0 < 20000) continue;
        if (SuspendThread(g_mg.thread) == (DWORD)-1) continue;
        CONTEXT c; memset(&c, 0, sizeof c); c.ContextFlags = CONTEXT_CONTROL;
        if (g_mg.on && g_mg.seq == seq && GetThreadContext(g_mg.thread, &c)) {
            snprintf(g_mg.why, sizeof g_mg.why, "no return, at %08lx", c.Eip);
            mutant_divert(&c); SetThreadContext(g_mg.thread, &c);
        }
        ResumeThread(g_mg.thread);
    }
    return 0;
}
/* probe m with change mut (0: none) → 1 a difference, 0 none */
static int __attribute__((noinline)) mutant_probe(mprobe *m, int32_t mut, char *why, size_t whyn)
{
    static hframe fr; static uint32_t top, wtop; static int gcs; static void *seh; static int d;
    g_mg.beat++;
    probe_set(m->args, m->va, &fr, m->line);
    fr = m->fr; fr.aux[1] = (uint32_t)g_threads_created; fr.aux[2] = rh_handles_next(); fr.aux[3] = rh_dev_events();
    top = g_hook_top; wtop = g_whook_top; gcs = g_gc_n; seh = ((NT_TIB *)NtCurrentTeb())->ExceptionList;
    __asm__ volatile("mov %%esp, %0" : "=m"(g_mg.esp));
    if (__builtin_setjmp(g_mg.jb) == 0) {
        chf_mut = mut; g_mg.seq++; g_mg.on = 1; rh_mutant_out = mutant_out;
        const uint32_t r = fr.r_eax; const double st = fr.r_st0;
        d = rh_probe_again(m->kept, run_gen, &fr, why, whyn);
        if (!d && host_effects(&fr)) { d = 1; snprintf(why, whyn, "threads, handles or devices made"); }
        else if (!d && !fr.h->noeax && fr.r_eax != r) { d = 1; snprintf(why, whyn, "eax retail %08x port %08x", r, fr.r_eax); }
        else if (!d && fr.h->fret && memcmp(&fr.r_st0, &st, 8)) { d = 1; snprintf(why, whyn, "st0 retail %.17g port %.17g", st, fr.r_st0); }
        g_mg.on = 0; rh_mutant_out = 0;
    } else {
        ((NT_TIB *)NtCurrentTeb())->ExceptionList = seh;
        g_hook_top = top; g_whook_top = wtop; g_gc_n = gcs;
        rh_probe_broken();
        d = 1; snprintf(why, whyn, "%s", g_mg.why);
    }
    chf_mut = 0;
    probe_undo();
    return d;
}
static int mutant_claim(const char *what, int k)
{
    char p[MAX_PATH]; snprintf(p, sizeof p, "%s.claims\\%s%d", O.mutants, what, k);
    HANDLE h = CreateFileA(p, GENERIC_WRITE, 0, 0, CREATE_NEW, 0, 0);
    if (h == INVALID_HANDLE_VALUE) { if (GetLastError() != ERROR_FILE_EXISTS) rh_fatal("--mutants: cannot make %s (%lu)", p, GetLastError()); return 0; }
    CloseHandle(h); if (*what == 'm') memcpy(g_mg.claim, p, sizeof p);
    return 1;
}
static void mutant_base(int k, int log)                       /* a probe's first run: retail and port, then the port again without retail */
{
    mprobe *m = &g_mp[k]; char why[160] = ""; hframe fr;
    g_mg.beat++;
    const int n = probe_set(m->args, m->va, &fr, m->line);
    const long sk = fr.h->skipped, dv = fr.h->diverge;
    probe_retail(&fr, m->va, n);
    m->fr = fr;
    post_gen(&fr);
    m->state = fr.h->skipped == sk && fr.h->diverge == dv ? 1 : 2;
    if (m->state == 1) m->kept = rh_probe_keep();
    else snprintf(why, sizeof why, "%s", fr.h->skipped != sk ? "skipped" : "retail and port differ");
    probe_undo();
    if (m->state == 1 && mutant_probe(m, 0, why, sizeof why)) m->state = 2;
    if (m->state == 2) rh_log("mutant-base BAD %s: %s: %s", fr.h->name, why, m->line);
    if (log) rh_log("mutant-base %d %s\n", k, m->state == 1 ? "ok" : "bad");
}
static mfn *mutant_fn(uint32_t va)
{
    for (int i = 0; i < g_nmfn; i++) if (g_mfn[i].va == va) return &g_mfn[i];
    if (g_nmfn == 1024) rh_fatal("--mutants: more than 1024 functions");
    mfn *f = &g_mfn[g_nmfn++]; f->va = va; f->ix = malloc((size_t)(g_nmp + 1) * 4);
    for (int i = 0; i < g_nmp; i++) if (g_mp[i].va == va) f->ix[f->n++] = i;
    return f;
}
static void mutant_run(int number, char *vas)
{
    int tried = 0; char why[160] = "";
    for (char *p = vas; *p && *p != '\n'; p += *p == ',') {
        mfn *f = mutant_fn(strtoul(p, &p, 16));
        for (int i = 0; i < f->n; i++) {
            const int k = f->ix[i]; mprobe *m = &g_mp[k];
            if (!m->state) mutant_base(k, mutant_claim("p", k));
            if (m->state == 2) continue;
            tried++;
            if (!mutant_probe(m, number, why, sizeof why)) continue;
            memmove(f->ix + 1, f->ix, (size_t)i * 4); f->ix[0] = k;
            rh_log("mutant %d caught probe=%d tried=%d fn=%08x %s\n", number, k, tried, f->va, why); rh_log_flush();
            char w2[160];
            if (mutant_probe(m, 0, w2, sizeof w2)) { rh_log("mutants: the process is damaged after %d (%s)\nRESULT status=damaged frame=%u\n", number, w2, g_frame); rh_log_flush(); TerminateProcess(GetCurrentProcess(), 4); }
            return;
        }
    }
    rh_log("mutant %d %s tried=%d\n", number, tried ? "survived" : "noprobe", tried);
}
static void probe_mutants(void)
{
    static char line[32768]; static char **list; int n = 0, cap = 0;
    if (!g_nmp) {
        FILE *f = fopen(O.probe, "r"); if (!f) rh_fatal("--probe: cannot read %s", O.probe);
        while (fgets(line, sizeof line, f)) {
            if (g_nmp == cap && !(g_mp = realloc(g_mp, (size_t)(cap = cap ? 2 * cap : 1024) * sizeof *g_mp))) rh_fatal("--mutants: no memory");
            mprobe *m = &g_mp[g_nmp++]; memset(m, 0, sizeof *m); m->line = m->args = strdup(line);
            const uint32_t at = strtoul(m->args, &m->args, 10); m->va = strtoul(m->args, &m->args, 16);
            if (!g_mpframe) g_mpframe = at;
            if (at != g_mpframe) rh_fatal("--mutants: probes at more than one frame (%u, %u)", g_mpframe, at);
        }
        fclose(f); if (!g_nmp) rh_fatal("--mutants: no probes");
    }
    if (g_frame < g_mpframe) return;
    if (g_frame > g_mpframe) rh_fatal("--mutants: the probes' frame has passed");
    FILE *f = fopen(O.mutants, "r"); if (!f) rh_fatal("--mutants: cannot read %s", O.mutants);
    for (cap = 0; fgets(line, sizeof line, f); list[n++] = strdup(line)) if (n == cap && !(list = realloc(list, (size_t)(cap = cap ? 2 * cap : 1024) * sizeof *list))) rh_fatal("--mutants: no memory");
    fclose(f);
    g_mg.tid = GetCurrentThreadId();
    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &g_mg.thread, 0, FALSE, DUPLICATE_SAME_ACCESS);
    AddVectoredExceptionHandler(1, mutant_veh);
    DWORD old;                                       /* a loop that writes on and on must fault before it reaches rhost's own data, which lies behind retail's image */
    if (!VirtualProtect((void *)0x9ea3000, 0x1fe8000, PAGE_READONLY, &old) || !VirtualProtect((void *)0x401000, 0x4de000 - 0x401000, PAGE_EXECUTE_READ, &old)) rh_fatal("--mutants: cannot protect retail's image (%lu)", GetLastError());
    CloseHandle(CreateThread(0, 0, mutant_watch, 0, 0, 0));
    const int from = O.mutant_parts ? (int)((uint64_t)n * O.mutant_part / O.mutant_parts) : 0;   /* each process at another function: fewer retail halves run twice */
    for (int i = 0; i < n; i++) {
        char *p; const int number = strtol(list[(from + i) % n], &p, 10);
        if (!mutant_claim("m", number)) continue;
        while (*p == ' ') p++;
        mutant_run(number, p);
        rh_log_flush();
    }
    for (int k = 0; k < g_nmp; k++) if (!g_mp[k].state && mutant_claim("p", k)) mutant_base(k, 1);   /* the baseline of what no mutant needed */
    rh_log("mutants-done\n");
    rh_finish("mutants");
}
void rh_probe_boundary(void)
{
    static FILE *f; static char line[32768]; static int held, done; static long n_ok, n_bad, n_skip;
    if (O.mutants) { probe_mutants(); return; }
    if (done) return;
    if (!f && !(f = fopen(O.probe, "r"))) rh_fatal("--probe: cannot read %s", O.probe);
    for (;;) {
        if (!held && !fgets(line, sizeof line, f)) {
            done = 1; fclose(f);
            rh_log("probe-result compared=%ld diverge=%ld skipped=%ld\n", n_ok + n_bad, n_bad, n_skip);
            return;
        }
        char *p = line;
        const uint32_t frame = strtoul(p, &p, 10);
        held = frame > g_frame;
        if (held) return;
        if (frame < g_frame) continue;
        const uint32_t va = strtoul(p, &p, 16);
        hframe fr;
        const int n = probe_set(p, va, &fr, line);
        const long sk = fr.h->skipped, dv = fr.h->diverge;
        probe_retail(&fr, va, n);
        post_gen(&fr);
        if (fr.h->skipped != sk) { n_skip++; rh_log("probe SKIP %s: %s\n", fr.h->name, line); }
        else if (fr.h->diverge != dv) { n_bad++; rh_log("probe DIVERGE %s: %s\n", fr.h->name, line); }
        else n_ok++;
        probe_undo();
    }
}
