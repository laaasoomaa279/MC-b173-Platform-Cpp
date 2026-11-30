#include "platform.h"

int pf_c_abi_smoke_check(void);

int pf_c_abi_smoke_check(void) {
    pf_window*  (*fn_create)(const pf_window_config*)                         = pf_window_create;
    void        (*fn_destroy)(pf_window*)                                     = pf_window_destroy;
    bool        (*fn_should_close)(const pf_window*)                          = pf_window_should_close;
    void        (*fn_poll_events)(pf_window*)                                 = pf_window_poll_events;
    void        (*fn_swap_buffers)(pf_window*)                                = pf_window_swap_buffers;
    void*       (*fn_gl_proc)(const char*)                                    = pf_gl_proc;
    bool        (*fn_key_down)(const pf_window*, pf_key)                      = pf_key_down;
    const char* (*fn_key_name)(pf_key)                                        = pf_key_name;
    bool        (*fn_mouse_down)(const pf_window*, pf_mouse_btn)              = pf_mouse_down;
    uint64_t    (*fn_time_ns)(void)                                           = pf_time_ns;
    bool        (*fn_audio_start)(uint32_t, uint32_t, pf_audio_callback, void*) = pf_audio_start;
    const char* (*fn_last_error)(void)                                        = pf_last_error;

    pf_window_config cfg = {
        "MC-b173 C11 ABI Check",
        854,
        480,
        true,
        true,
        false,
        false
    };
    pf_key       key = PF_KEY_W;
    pf_mouse_btn btn = PF_MOUSE_LEFT;

    if (fn_create && fn_destroy && fn_should_close && fn_poll_events &&
        fn_swap_buffers && fn_gl_proc && fn_key_down && fn_key_name &&
        fn_mouse_down && fn_time_ns && fn_audio_start && fn_last_error &&
        cfg.title && cfg.width > 0 && cfg.height > 0 &&
        key == PF_KEY_W && btn == PF_MOUSE_LEFT) {
        return 0;
    }
    return 1;
}
