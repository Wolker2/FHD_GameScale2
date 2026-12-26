static void dyn_log_miss(const Host *fh, const char *sym) {
    if (!fh || !fh->log) return;
    Wide buf[96];
    const Wide pre[] = L"GameScale2 missing symbol: ";
    int k = 0;
    while (pre[k]) { buf[k] = pre[k]; k++; }
    int i = 0;
    while (sym[i] && k < 94) buf[k++] = (Wide)(Byte)sym[i++];
    buf[k] = 0;
    fh->log(L"FHD_GameScale2", buf);
}

/* Auto-generated dynamic symbol resolver for FHD_GameScale2 (FHDNative Edition) */
static U32 dyn_wstr_clr = 0x405d18;
static U32 dyn_clip_target = 0x408354;

static U32 ptr_to_pref(const void *p) {
    if (!p) return 0;
    return (U32)((const Byte *)p - image) + 0x400000u;
}

static U32 dyn_find_aob(const Host *fh, const char *pat, int off) {
    U32 mc = 0;
    void *p = fh->find_pattern(pat, off, &mc);
    return ptr_to_pref(p);
}

static U32 dyn_find_global(const Host *fh, const char *pat, int disp_off, int delta) {
    U32 mc = 0;
    void *p = fh->find_pattern(pat, disp_off, &mc);
    if (!p) return 0;
    U32 va = *(const U32 *)p;
    return (U32)((int)va + delta);
}


static U32 dyn_text_bounds(U32 *out_end) {
    U32 hdr = *(const U32 *)(image + 0x3c);
    unsigned nsec = *(const unsigned short *)(image + hdr + 6);
    unsigned opt = *(const unsigned short *)(image + hdr + 20);
    const Byte *sec = image + hdr + 24 + opt;
    for (unsigned i = 0; i < nsec; ++i, sec += 40) {
        if (sec[0] == '.' && sec[1] == 't' && sec[2] == 'e' && sec[3] == 'x' && sec[4] == 't') {
            U32 vs = *(const U32 *)(sec + 8);
            U32 vr = *(const U32 *)(sec + 12);
            U32 rs = *(const U32 *)(sec + 16);
            U32 sz = (vs > rs) ? vs : rs;
            *out_end = vr + sz;
            return vr;
        }
    }
    *out_end = 0;
    return 0;
}

static U32 dyn_find_call_after(U32 start_pref, U32 max_bytes, U32 target_pref) {
    if (!start_pref || !target_pref) return 0;
    const Byte *p = game_address(start_pref);
    for (U32 off = 5; off + 5 <= max_bytes; ++off) {
        if (p[off] == 0xE8) {
            int rel = *(const int *)(p + off + 1);
            U32 tgt = (U32)((int)(start_pref + off + 5) + rel);
            if (tgt == target_pref) return start_pref + off;
        }
    }
    return 0;
}

static U32 dyn_find_scroll_set_size(U32 graph_set_size_pref, U32 button_set_size_pref) {
    if (!graph_set_size_pref) return 0;
    U32 tend = 0;
    U32 tstart = dyn_text_bounds(&tend);
    static const Byte head[20] = {
        0x53,0x56,0x57,0x83,0xC4,0xF8,0x8B,0xF2,0x8D,0x3C,0x24,0xA5,0xA5,0x8B,0xD8,0x8B,0xD4,0x8B,0xC3,0xE8
    };
    for (U32 r = tstart; r + 38 < tend; ++r) {
        int eq = 1;
        for (unsigned k = 0; k < 20; ++k) {
            if (image[r + k] != head[k]) { eq = 0; break; }
        }
        if (!eq) continue;
        U32 pref = r + 0x400000u;
        if (pref == button_set_size_pref) continue;
        int rel = *(const int *)(image + r + 20);
        U32 tgt = (U32)((int)(pref + 24) + rel);
        if (tgt != graph_set_size_pref) continue;
        if (image[r + 24] == 0x8B && image[r + 25] == 0xC3 && image[r + 26] == 0xE8 &&
            image[r + 31] == 0x59 && image[r + 32] == 0x5A && image[r + 33] == 0x5F &&
            image[r + 34] == 0x5E && image[r + 35] == 0x5B && image[r + 36] == 0xC3) {
            return pref;
        }
    }
    return 0;
}

static U32 dyn_find_call_by_wide_control(const Wide *wname, U32 wlen, U32 get_control_pref) {
    if (!get_control_pref) return 0;
    U32 tend = 0;
    U32 tstart = dyn_text_bounds(&tend);
    U32 blen = wlen * 2;
    U32 base_va = (U32)(U32)image;
    for (U32 r = tstart; r + blen + 2 < tend; ++r) {
        int eq = 1;
        for (U32 k = 0; k < wlen; ++k) {
            if (*(const Wide *)(image + r + k * 2) != wname[k]) { eq = 0; break; }
        }
        if (!eq || *(const Wide *)(image + r + blen) != 0) continue;
        U32 str_va = base_va + r;
        /* Search backward up to 4096 bytes for 4-byte xref to str_va followed within 12 bytes by E8 <get_control> */
        U32 s0 = (r > tstart + 4096) ? (r - 4096) : tstart;
        for (U32 x = s0; x + 4 <= r; ++x) {
            if (*(const U32 *)(image + x) == str_va) {
                for (U32 d = 4; d <= 16 && x + d + 5 <= tend; ++d) {
                    if (image[x + d] == 0xE8) {
                        int rel = *(const int *)(image + x + d + 1);
                        U32 tgt = (U32)((int)((x + d + 0x400000u) + 5) + rel);
                        if (tgt == get_control_pref) return (x + d + 0x400000u);
                    }
                }
            }
        }
    }
    return 0;
}

static int resolve_dynamic_game_build(const Host *fh, GameBuild *gb, UiBuild *ub) {
    if (!fh || !fh->find_pattern || !fh->resolve_class_vmt) return 0;
    int ok = 0;
    gb->timestamp = 0;
    gb->image_size = 0;
    gb->restart_offset = -9;
    gb->popup_ratio_offset = -0x38;
    gb->popup_attempts_offset = -0x40;
    gb->font_acquire = dyn_find_aob(fh, "53 8B D8 8B 15 ?? ?? ?? ?? 8B C3 E8 ?? ?? ?? ?? 8B 15 ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B D8 8B C3", 0); if (gb->font_acquire) ok++; else dyn_log_miss(fh, "gb->font_acquire");
    gb->government_tables = dyn_find_global(fh, "0F 85 ?? ?? ?? ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ??", 17, -3); if (gb->government_tables) ok++; else dyn_log_miss(fh, "gb->government_tables");
    gb->set_option = dyn_find_aob(fh, "55 8B EC 83 C4 F4 53 56 57 8B F9 89 55 FC 8B F0 8D 45 FC E8 ?? ?? ?? ?? 33 C0 55 68 ?? ?? ?? ?? 64 FF 30 64 89 20 8B 86 D0 00 00 00", 0); if (gb->set_option) ok++; else dyn_log_miss(fh, "gb->set_option");
    gb->open_choice_call = dyn_find_aob(fh, "E8 ?? ?? ?? ?? A1 ?? ?? ?? ?? 0F B6 00 50 6A 00 8D 95 04 FF FF FF", 0); if (gb->open_choice_call) ok++; else dyn_log_miss(fh, "gb->open_choice_call");
    gb->apply_choice_call = dyn_find_aob(fh, "FF 8B 06 8B 4D FC BA ?? ?? ?? ?? E8 ?? ?? ?? ?? BA ?? ?? ?? ?? 8B C3 E8 ?? ?? ?? ??", 23); if (gb->apply_choice_call) ok++; else dyn_log_miss(fh, "gb->apply_choice_call");
    gb->add_label = dyn_find_aob(fh, "55 8B EC 83 C4 DC 53 56 33 DB 89 5D DC 89 5D F4", 0); if (gb->add_label) ok++; else dyn_log_miss(fh, "gb->add_label");
    gb->add_choice = dyn_find_aob(fh, "55 8B EC 83 C4 C8 53 56 57 33 DB 89 5D D4", 0); if (gb->add_choice) ok++; else dyn_log_miss(fh, "gb->add_choice");
    gb->get_option = dyn_find_aob(fh, "55 8B EC 33 C9 51 51 51 51 51 53 56 89 55 FC", 0); if (gb->get_option) ok++; else dyn_log_miss(fh, "gb->get_option");
    gb->has_option = dyn_find_aob(fh, "55 8B EC 33 C9 51 51 51 51 53 56 89 55 FC 8B D8 8D 45 FC E8 ?? ?? ?? ?? 33 C0 55 68 ?? ?? ?? ?? 64 FF 30 64 89 20 8B 83 D0 00 00 00", 0); if (gb->has_option) ok++; else dyn_log_miss(fh, "gb->has_option");
    gb->read_param = dyn_find_aob(fh, "55 8B EC 83 C4 F8 53 56 57 89 4D F8 89 55 FC 33 D2", 0); if (gb->read_param) ok++; else dyn_log_miss(fh, "gb->read_param");
    gb->set_param = dyn_find_aob(fh, "53 56 57 55 8B F9 8B F2 8B E8 8B 5D 04 85 DB", 0); if (gb->set_param) ok++; else dyn_log_miss(fh, "gb->set_param");
    gb->language = dyn_find_global(fh, "BB ?? ?? ?? ?? 33 C0 55 68 ?? ?? ?? ?? 64 FF 30 64 89 20 A1 ?? ?? ?? ?? 33 D2", 1, 0); if (gb->language) ok++; else dyn_log_miss(fh, "gb->language");
    gb->cfg = dyn_find_global(fh, "A1 ?? ?? ?? ?? E8 ?? ?? ?? ?? 85 C0 7E 30", 1, 0); if (gb->cfg) ok++; else dyn_log_miss(fh, "gb->cfg");
    gb->restart_init = dyn_find_aob(fh, "C6 45 F7 00 C6 45 F6 00 33 C0 89 83 D0 00 00 00", 0); if (gb->restart_init) ok++; else dyn_log_miss(fh, "gb->restart_init");
    gb->talk_call = dyn_find_aob(fh, "E8 ?? ?? ?? ?? 8B 15 ?? ?? ?? ?? E8 ?? ?? ?? ?? 89 98 34 01 00 00 C7 80 30 01 00 00 30 B1 5E 00", 0); if (gb->talk_call) ok++;
    gb->get_control = dyn_find_aob(fh, "55 8B EC 6A 00 6A 00 53 56 8B F2 33 D2 55 68 ?? ?? ?? ?? 64 FF 32 64 89 22 8B D6 8B 40 1C", 0); if (gb->get_control) ok++; else dyn_log_miss(fh, "gb->get_control");
    gb->find_control = dyn_find_aob(fh, "55 8B EC 83 C4 F8 53 56 57 33 C9 89 4D F8 89 55 FC 8B D8", 0); if (gb->find_control) ok++; else dyn_log_miss(fh, "gb->find_control");
    gb->create_control = dyn_find_aob(fh, "55 8B EC 51 53 8B DA 89 45 FC 8D 45 FC E8 ?? ?? ?? ?? 33 C0 55 68 ?? ?? ?? ?? 64 FF 30 64 89 20 8B 45 FC", 0); if (gb->create_control) ok++; else dyn_log_miss(fh, "gb->create_control");
    gb->free_child = dyn_find_aob(fh, "53 8B DA 8B D3 E8 ?? ?? ?? ?? 8B C3 E8 ?? ?? ?? ??", 0); if (gb->free_child) ok++; else dyn_log_miss(fh, "gb->free_child");
    gb->image_set_size = dyn_find_aob(fh, "53 56 57 83 C4 F8 8B F2 8D 3C 24 A5 A5 8B D8 8B D4 8B C3 E8 ?? ?? ?? ?? 8B B3 20 01 00 00", 0); if (gb->image_set_size) ok++; else dyn_log_miss(fh, "gb->image_set_size");
    gb->scroll_set_size = dyn_find_aob(fh, "8D 40 00 53 56 57 83 C4 F8 8B F2 8D 3C 24 A5 A5 8B D8 8B D4 8B C3 E8 ?? ?? ?? ?? 8B C3 E8 ?? ?? ?? ?? 59 5A 5F 5E 5B C3 8D 40 00 53 56", 3); if (gb->scroll_set_size) ok++;
    gb->load_gi = dyn_find_aob(fh, "55 8B EC 83 C4 E4 53 56 57 8B DA 89 45 FC", 0); if (gb->load_gi) ok++; else dyn_log_miss(fh, "gb->load_gi");
    gb->rescale = dyn_find_aob(fh, "53 56 57 55 83 C4 C4 89 4C 24 08 89 54 24 04", 0); if (gb->rescale) ok++; else dyn_log_miss(fh, "gb->rescale");
    gb->popup_call = dyn_find_aob(fh, "E8 ?? ?? ?? ?? 89 45 D0 8B 46 1C 89 B0 04 01 00 00", 0); if (gb->popup_call) ok++; else dyn_log_miss(fh, "gb->popup_call");
    gb->pixel_scale = dyn_find_aob(fh, "C3 8D 40 00 C3 8D 40 00 53 8B D8 83 3D ?? ?? ?? ?? 00", 0); if (gb->pixel_scale) ok++; else dyn_log_miss(fh, "gb->pixel_scale");
    gb->popup_text_site = dyn_find_aob(fh, "8B 08 FF 51 18 B2 01 8B C3 E8 ?? ?? ?? ?? 33 D2", 0); if (gb->popup_text_site) ok++; else dyn_log_miss(fh, "gb->popup_text_site");
    gb->screen_width = dyn_find_global(fh, "8B 35 ?? ?? ?? ?? 8B 3D ?? ?? ?? ?? 83 3D ?? ?? ?? ?? 00", 2, 0); if (gb->screen_width) ok++; else dyn_log_miss(fh, "gb->screen_width");
    gb->clip_call = dyn_find_aob(fh, "E8 ?? ?? ?? ?? 8B 3D ?? ?? ?? ?? 8B 3F 33 D2 8B 87 3C 01 00 00", 0); if (gb->clip_call) ok++; else dyn_log_miss(fh, "gb->clip_call");
    gb->focus_calls[0] = dyn_find_aob(fh, "E8 ?? ?? ?? ?? 80 3D ?? ?? ?? ?? 00 75 07", 0); if (gb->focus_calls[0]) ok++; else dyn_log_miss(fh, "gb->focus_calls[0]");
    gb->focus_calls[1] = dyn_find_aob(fh, "E8 ?? ?? ?? ?? 5B C3 00 00 00 FF FF FF FF 2B", 0); if (gb->focus_calls[1]) ok++; else dyn_log_miss(fh, "gb->focus_calls[1]");
    gb->focus = dyn_find_aob(fh, "83 3D ?? ?? ?? ?? 00 75 0F 6A 03 A1 ?? ?? ?? ??", 0); if (gb->focus) ok++; else dyn_log_miss(fh, "gb->focus");
    gb->window_handle = dyn_find_global(fh, "A3 ?? ?? ?? ?? 83 3D ?? ?? ?? ?? 00 75 35", 1, 0); if (gb->window_handle) ok++; else dyn_log_miss(fh, "gb->window_handle");
    gb->present_params = dyn_find_global(fh, "BB ?? ?? ?? ?? 8B F3 BF ?? ?? ?? ?? B9 0E 00 00 00", 1, 0); if (gb->present_params) ok++; else dyn_log_miss(fh, "gb->present_params");
    gb->government_call = dyn_find_aob(fh, "E8 ?? ?? ?? ?? 8B 15 ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B D8 33 D2 8B C3 E8 ?? ?? ?? ??", 0); if (gb->government_call) ok++; else dyn_log_miss(fh, "gb->government_call");
    gb->station_call = dyn_find_aob(fh, "E8 ?? ?? ?? ?? 8B 15 ?? ?? ?? ?? E8 ?? ?? ?? ?? 50 8D 45 E0 E8 ?? ?? ?? ??", 0); if (gb->station_call) ok++; else dyn_log_miss(fh, "gb->station_call");
    gb->main_hud_call = dyn_find_aob(fh, "E8 ?? ?? ?? ?? 8B 15 ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B D8 89 5E 20", 0); if (gb->main_hud_call) ok++; else dyn_log_miss(fh, "gb->main_hud_call");
    gb->planet_hud_call = dyn_find_aob(fh, "E8 ?? ?? ?? ?? 8B 15 ?? ?? ?? ?? E8 ?? ?? ?? ?? 89 98 34 01 00 00 C7 80 30 01 00 00 C0 B6 58 00", 0); if (gb->planet_hud_call) ok++;
    gb->radar_layout_call = dyn_find_aob(fh, "E8 ?? ?? ?? ?? 8B 15 ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B 15 ?? ?? ?? ?? 8B 12 E8 ?? ?? ?? ?? C6 83 94 02 00 00 00", 0); if (gb->radar_layout_call) ok++; else dyn_log_miss(fh, "gb->radar_layout_call");
    gb->info_call = dyn_find_aob(fh, "E8 ?? ?? ?? ?? 8B 15 ?? ?? ?? ?? E8 ?? ?? ?? ?? 89 83 E0 00 00 00 BA ?? ?? ?? ?? 8B C3 E8 ?? ?? ?? ?? 8B 15 ?? ?? ?? ?? E8 ?? ?? ?? ?? C6 80 68 01 00 00 00", 0); if (gb->info_call) ok++; else dyn_log_miss(fh, "gb->info_call");
    gb->film_radar_call = dyn_find_aob(fh, "8B C3 E8 ?? ?? ?? ?? 89 83 E4 00 00 00 BA ?? ?? ?? ??", 2); if (gb->film_radar_call) ok++; else dyn_log_miss(fh, "gb->film_radar_call");
    gb->talk_radar_call = dyn_find_aob(fh, "E8 ?? ?? ?? ?? 8B 15 ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B 15 ?? ?? ?? ?? 8B 12 E8 ?? ?? ?? ?? BA ?? ?? ?? ?? 8B C3 E8 ?? ?? ?? ?? 8B 15 ?? ?? ?? ?? E8 ?? ?? ?? ?? 89 98 34 01 00 00", 0); if (gb->talk_radar_call) ok++; else dyn_log_miss(fh, "gb->talk_radar_call");
    gb->alloc_rgba = dyn_find_aob(fh, "90 55 8B EC 83 C4 F4 53 56 57 33 DB 89 5D F4", 1); if (gb->alloc_rgba) ok++; else dyn_log_miss(fh, "gb->alloc_rgba");
    gb->get_pixels = dyn_find_aob(fh, "53 8B D8 33 D2 8B C3 E8 ?? ?? ?? ?? 8B 43 10", 0); if (gb->get_pixels) ok++; else dyn_log_miss(fh, "gb->get_pixels");
    gb->button_set_size = dyn_find_aob(fh, "90 53 56 57 83 C4 F8 8B F2 8D 3C 24 A5 A5 8B D8 8B D4 8B C3 E8 ?? ?? ?? ?? 8B C3 E8 ?? ?? ?? ?? 59", 1); if (gb->button_set_size) ok++; else dyn_log_miss(fh, "gb->button_set_size");
    gb->label_font = dyn_find_aob(fh, "53 56 8B F2 8B D8 8B C3 8B 10 FF 92 9C 00 00 00 8B D6", 0); if (gb->label_font) ok++; else dyn_log_miss(fh, "gb->label_font");
    gb->screen_height = dyn_find_global(fh, "8B 3D ?? ?? ?? ?? 83 3D ?? ?? ?? ?? 00 0F 84 ?? ?? ?? ??", 2, 0); if (gb->screen_height) ok++; else dyn_log_miss(fh, "gb->screen_height");
    gb->graph_set_size = dyn_find_aob(fh, "53 56 57 83 C4 F8 8B F2 8D 3C 24 A5 A5 8B D8 8B 43 28 3B 04 24 75 09 8B 43 2C 3B 44 24 04 74 44", 0); if (gb->graph_set_size) ok++; else dyn_log_miss(fh, "gb->graph_set_size");
    gb->radar_alloc_call = dyn_find_aob(fh, "E8 ?? ?? ?? ?? FF 35 ?? ?? ?? ?? FF 35 ?? ?? ?? ?? E8 ?? ?? ?? ??", 0); if (gb->radar_alloc_call) ok++; else dyn_log_miss(fh, "gb->radar_alloc_call");
    gb->graph_alloc = dyn_find_aob(fh, "8D 40 00 55 8B EC 83 C4 F4 53 56 57 33 DB 89 5D F4 8B F9 8B F2", 3); if (gb->graph_alloc) ok++; else dyn_log_miss(fh, "gb->graph_alloc");
    gb->radar_bg_call = dyn_find_aob(fh, "E8 ?? ?? ?? ?? 8D 4D F4 A1 ?? ?? ?? ?? 8B 00 8B 50 08 A1 ?? ?? ?? ??", 0); if (gb->radar_bg_call) ok++; else dyn_log_miss(fh, "gb->radar_bg_call");
    gb->gi_set_path = dyn_find_aob(fh, "53 56 8B F2 8B D8 8B 83 20 01 00 00 8B 40 10 8B D6 E8 ?? ?? ?? ?? 74 17 8B C3 8B 10 FF 92 9C 00 00 00 8B D6 8B 83 20 01 00 00 8B 08 FF 51 04 5E 5B C3 8B C0 53", 0); if (gb->gi_set_path) ok++; else dyn_log_miss(fh, "gb->gi_set_path");
    gb->image_set_path = dyn_find_aob(fh, "55 8B EC 83 C4 E8 53 56 33 C9 89 4D EC 89 4D E8 89 4D F8", 0); if (gb->image_set_path) ok++; else dyn_log_miss(fh, "gb->image_set_path");
    dyn_wstr_clr = dyn_find_aob(fh, "8B 10 85 D2 74 0E C7 00 00 00 00 00 50 52 E8 ?? ?? ?? ??", 0); if (dyn_wstr_clr) ok++; else dyn_log_miss(fh, "dyn_wstr_clr");
    ub->hardware_flag_ref = dyn_find_global(fh, "A1 ?? ?? ?? ?? 80 38 00 74 3C 8B 83 24 01 00 00 E8 ?? ?? ?? ?? 50 68 FF 00 00 00 6A 00", 1, 0); if (ub->hardware_flag_ref) ok++; else dyn_log_miss(fh, "ub->hardware_flag_ref");
    ub->queue_rect = dyn_find_aob(fh, "53 56 57 83 C4 E0 8B F2 8D 3C 24 A5 A5 A5 A5 8B D8 80 7B 58 00", 0); if (ub->queue_rect) ok++; else dyn_log_miss(fh, "ub->queue_rect");
    ub->label_draw = dyn_find_aob(fh, "55 8B EC B9 1A 00 00 00 6A 00 6A 00 49 75 F9 53 56 57 8B F2", 0); if (ub->label_draw) ok++; else dyn_log_miss(fh, "ub->label_draw");
    ub->custom_loop_vmt = ptr_to_pref(fh->resolve_class_vmt("TfCustomLoop", 0, 0)); if (ub->custom_loop_vmt) ok++; else dyn_log_miss(fh, "ub->custom_loop_vmt");
    ub->intersect = dyn_find_aob(fh, "56 57 51 53 89 D6 89 CF 89 C3 8B 07 3B 46 08", 0); if (ub->intersect) ok++; else dyn_log_miss(fh, "ub->intersect");
    ub->clip_child = dyn_find_aob(fh, "E8 ?? ?? ?? ?? 84 C0 74 0E 8D 54 24 10 8B C3", 0); if (ub->clip_child) ok++; else dyn_log_miss(fh, "ub->clip_child");
    ub->clip_queued = dyn_find_aob(fh, "E8 ?? ?? ?? ?? 84 C0 0F 84 ?? ?? ?? ?? C7 45 F8 01 00 00 00", 0); if (ub->clip_queued) ok++; else dyn_log_miss(fh, "ub->clip_queued");
    ub->draw_child = dyn_find_aob(fh, "FF 91 A0 00 00 00 8B 5B 10 85 DB 75 D3 83 C4 20", 0); if (ub->draw_child) ok++; else dyn_log_miss(fh, "ub->draw_child");
    ub->draw_queued = dyn_find_aob(fh, "FF 91 A0 00 00 00 8B 5B 08 85 DB 75 D3 33 C0", 0); if (ub->draw_queued) ok++; else dyn_log_miss(fh, "ub->draw_queued");
    ub->contains = dyn_find_aob(fh, "56 57 83 C4 F8 8B F2 8D 3C 24 A5 A5 80 78 41 00", 0); if (ub->contains) ok++; else dyn_log_miss(fh, "ub->contains");
    ub->cursor = dyn_find_aob(fh, "8B 40 28 8B 48 20 89 0A 8B 48 24 89 4A 04", 0); if (ub->cursor) ok++; else dyn_log_miss(fh, "ub->cursor");
    ub->invalidate = dyn_find_aob(fh, "53 56 57 83 C4 B0 8B F2 8D 3C 24 A5 A5 A5", 0); if (ub->invalidate) ok++; else dyn_log_miss(fh, "ub->invalidate");
    ub->image_hit = dyn_find_aob(fh, "56 57 83 C4 F8 8B F2 8D 3C 24 A5 A5 8B 90 28 01 00 00 85 D2 74 0B", 0); if (ub->image_hit) ok++; else dyn_log_miss(fh, "ub->image_hit");
    ub->zone_hit = dyn_find_aob(fh, "53 56 57 55 83 C4 E0 8B F2 8D 3C 24 A5 A5 8B D8", 0); if (ub->zone_hit) ok++; else dyn_log_miss(fh, "ub->zone_hit");
    ub->mouse[0] = dyn_find_aob(fh, "8B 28 FF 55 38 8B 44 24 04 50 8B 4C 24 04", 0); if (ub->mouse[0]) ok++; else dyn_log_miss(fh, "ub->mouse[0]");
    ub->mouse[1] = dyn_find_aob(fh, "8B 38 FF 57 54 8B 5B 10 85 DB 75 DB 59 5A", 0); if (ub->mouse[1]) ok++; else dyn_log_miss(fh, "ub->mouse[1]");
    ub->mouse[2] = dyn_find_aob(fh, "8B 38 FF 57 58 8B 5B 10 85 DB 75 DB 59 5A", 0); if (ub->mouse[2]) ok++; else dyn_log_miss(fh, "ub->mouse[2]");
    ub->mouse[3] = dyn_find_aob(fh, "8B 28 FF 55 5C 8B 5B 10 85 DB 75 DB 8B 86 1C 01 00 00", 0); if (ub->mouse[3]) ok++; else dyn_log_miss(fh, "ub->mouse[3]");
    ub->mouse[4] = dyn_find_aob(fh, "8B 38 FF 57 60 8B 5B 10 85 DB 75 DB 59 5A", 0); if (ub->mouse[4]) ok++; else dyn_log_miss(fh, "ub->mouse[4]");
    ub->mouse[5] = dyn_find_aob(fh, "8B 38 FF 57 64 8B 5B 10 85 DB 75 DB 59 5A", 0); if (ub->mouse[5]) ok++; else dyn_log_miss(fh, "ub->mouse[5]");
    ub->mouse[6] = dyn_find_aob(fh, "8B 38 FF 57 68 8B 5B 10 85 DB 75 DB 59 5A", 0); if (ub->mouse[6]) ok++; else dyn_log_miss(fh, "ub->mouse[6]");
    ub->mouse[7] = dyn_find_aob(fh, "8B 18 FF 53 38 C7 45 E0 05 00 00 00 8B 45 F4", 0); if (ub->mouse[7]) ok++; else dyn_log_miss(fh, "ub->mouse[7]");
    ub->mouse[8] = dyn_find_aob(fh, "8B 18 FF 53 38 E9 ?? ?? ?? ?? 8B 45 F4 8B 40 18", 0); if (ub->mouse[8]) ok++; else dyn_log_miss(fh, "ub->mouse[8]");
    ub->mouse[9] = dyn_find_aob(fh, "8B 18 FF 53 54 E9 ?? ?? ?? ?? 81 FA 02 02 00 00", 0); if (ub->mouse[9]) ok++; else dyn_log_miss(fh, "ub->mouse[9]");
    ub->mouse[10] = dyn_find_aob(fh, "8B 18 FF 53 58 8B 45 F4 8B 40 18 8D 55 F8", 0); if (ub->mouse[10]) ok++; else dyn_log_miss(fh, "ub->mouse[10]");
    ub->mouse[11] = dyn_find_aob(fh, "8B 18 FF 53 58 E9 ?? ?? ?? ?? 81 FA 04 02 00 00", 0); if (ub->mouse[11]) ok++; else dyn_log_miss(fh, "ub->mouse[11]");
    ub->mouse[12] = dyn_find_aob(fh, "8B 18 FF 53 5C 8B 45 F4 8B 40 14 80 78 41 00", 0); if (ub->mouse[12]) ok++; else dyn_log_miss(fh, "ub->mouse[12]");
    ub->mouse[13] = dyn_find_aob(fh, "8B 18 FF 53 60 E9 ?? ?? ?? ?? 81 FA 03 02 00 00", 0); if (ub->mouse[13]) ok++; else dyn_log_miss(fh, "ub->mouse[13]");
    ub->mouse[14] = dyn_find_aob(fh, "8B 30 FF 56 54 33 C0 5A 59 59 64 89 10 EB 1B", 0); if (ub->mouse[14]) ok++; else dyn_log_miss(fh, "ub->mouse[14]");
    ub->mouse[15] = dyn_find_aob(fh, "8B 30 FF 56 64 84 DB 0F 84 ?? ?? ?? ?? E8 ?? ?? ?? ??", 0); if (ub->mouse[15]) ok++; else dyn_log_miss(fh, "ub->mouse[15]");
    ub->mouse[16] = dyn_find_aob(fh, "8B 30 FF 56 5C 33 C0 5A 59 59 64 89 10 EB 1B", 0); if (ub->mouse[16]) ok++; else dyn_log_miss(fh, "ub->mouse[16]");
    ub->mouse[17] = dyn_find_aob(fh, "8B 30 FF 56 68 84 DB 0F 84 ?? ?? ?? ?? E8 ?? ?? ?? ??", 0); if (ub->mouse[17]) ok++; else dyn_log_miss(fh, "ub->mouse[17]");
    ub->mouse[18] = dyn_find_aob(fh, "8B 18 FF 53 38 8B 45 F4 C6 80 CC 00 00 00 00", 0); if (ub->mouse[18]) ok++; else dyn_log_miss(fh, "ub->mouse[18]");
    ub->mouse[19] = dyn_find_aob(fh, "8B 18 FF 53 38 59 5A 5B C3 90 C3 8D 40 00", 0); if (ub->mouse[19]) ok++; else dyn_log_miss(fh, "ub->mouse[19]");
    ub->primitive[0] = dyn_find_aob(fh, "FF 90 4C 01 00 00 6A 00 6A 00 A1 ?? ?? ?? ?? 8B 00 50 8B 00 FF 90 04 01 00 00 8D 45 B0", 0); if (ub->primitive[0]) ok++; else dyn_log_miss(fh, "ub->primitive[0]");
    ub->primitive[1] = dyn_find_aob(fh, "FF 90 4C 01 00 00 6A 00 6A 00 8B 06 50 8B 00", 0); if (ub->primitive[1]) ok++; else dyn_log_miss(fh, "ub->primitive[1]");
    ub->primitive[2] = dyn_find_aob(fh, "FF 90 4C 01 00 00 6A 00 6A 00 A1 ?? ?? ?? ?? 8B 00 50 8B 00 FF 90 04 01 00 00 8D 45 D4", 0); if (ub->primitive[2]) ok++; else dyn_log_miss(fh, "ub->primitive[2]");
    ub->primitive[3] = dyn_find_aob(fh, "FF 90 4C 01 00 00 33 C0 A3 ?? ?? ?? ?? 85 DB", 0); if (ub->primitive[3]) ok++; else dyn_log_miss(fh, "ub->primitive[3]");
    ub->primitive[4] = dyn_find_aob(fh, "FF 90 4C 01 00 00 85 F6 74 14 8D 45 F0 50", 0); if (ub->primitive[4]) ok++; else dyn_log_miss(fh, "ub->primitive[4]");
    ub->primitive[5] = dyn_find_aob(fh, "FF 90 4C 01 00 00 6A 03 6A 08 A1 ?? ?? ?? ??", 0); if (ub->primitive[5]) ok++; else dyn_log_miss(fh, "ub->primitive[5]");
    ub->primitive[6] = dyn_find_aob(fh, "FF 90 4C 01 00 00 EB 17 6A 1C 53 6A 04 6A 03", 0); if (ub->primitive[6]) ok++; else dyn_log_miss(fh, "ub->primitive[6]");
    ub->primitive[7] = dyn_find_aob(fh, "FF 90 4C 01 00 00 83 7D 08 00 74 14 8D 45 EC", 0); if (ub->primitive[7]) ok++; else dyn_log_miss(fh, "ub->primitive[7]");
    ub->primitive[8] = dyn_find_aob(fh, "FF 90 4C 01 00 00 83 C7 04 83 C3 04 4E 75 9A", 0); if (ub->primitive[8]) ok++; else dyn_log_miss(fh, "ub->primitive[8]");
    ub->primitive[9] = dyn_find_aob(fh, "FF 90 4C 01 00 00 46 83 C7 04 83 C3 04 81 FE 68 01 00 00", 0); if (ub->primitive[9]) ok++; else dyn_log_miss(fh, "ub->primitive[9]");
    ub->primitive[10] = dyn_find_aob(fh, "FF 90 4C 01 00 00 6A 00 6A 00 A1 ?? ?? ?? ?? 8B 00 50 8B 00 FF 90 04 01 00 00 85 F6", 0); if (ub->primitive[10]) ok++; else dyn_log_miss(fh, "ub->primitive[10]");
    if (gb->font_acquire) { gb->font_class_ref = *(const U32 *)game_address(gb->font_acquire + 5); if (gb->font_class_ref) ok++; else dyn_log_miss(fh, "gb->font_class_ref"); }
    /* Structural name/reference fallbacks for the 3 points that can shift across Delphi builds */
    if (!gb->talk_call && gb->talk_radar_call && gb->get_control) {
        gb->talk_call = dyn_find_call_after(gb->talk_radar_call, 96, gb->get_control);
        if (gb->talk_call) ok++;
    }
    if (!gb->scroll_set_size && gb->graph_set_size) {
        gb->scroll_set_size = dyn_find_scroll_set_size(gb->graph_set_size, gb->button_set_size);
        if (gb->scroll_set_size) ok++;
    }
    if (!gb->planet_hud_call && gb->get_control) {
        static const Wide kPPInfo[] = L"PP_Info";
        gb->planet_hud_call = dyn_find_call_by_wide_control(kPPInfo, 7, gb->get_control);
        if (gb->planet_hud_call) ok++;
    }

    if (!gb->talk_call) dyn_log_miss(fh, "gb->talk_call");
    if (!gb->scroll_set_size) dyn_log_miss(fh, "gb->scroll_set_size");
    if (!gb->planet_hud_call) dyn_log_miss(fh, "gb->planet_hud_call");

    /* Compute ClipCursor thunk target directly from E8 rel32 at clip_call */
    if (gb->clip_call) {
        const Byte *cc = game_address(gb->clip_call);
        if (cc[0] == 0xE8) {
            int rel = *(const int *)(cc + 1);
            dyn_clip_target = (U32)((int)(gb->clip_call + 5) + rel);
        }
    }
    /* Also verify restart_offset dynamically from byte at restart_init + 2 */
    if (gb->restart_init) {
        const Byte *ri = game_address(gb->restart_init);
        if (ri[0] == 0xC6 && ri[1] == 0x45 && ri[3] == 0x00) {
            gb->restart_offset = (int)(signed char)ri[2];
        }
    }
    /* Check if all UI build pointers resolved */
    dyn_ui_ready = (ub->hardware_flag_ref && ub->queue_rect && ub->label_draw && ub->custom_loop_vmt &&
                    ub->intersect && ub->clip_child && ub->clip_queued && ub->draw_child && ub->draw_queued &&
                    ub->contains && ub->cursor && ub->invalidate && ub->image_hit && ub->zone_hit);
    for (unsigned i = 0; i < 20; ++i) if (!ub->mouse[i]) dyn_ui_ready = 0;
    for (unsigned i = 0; i < 11; ++i) if (!ub->primitive[i]) dyn_ui_ready = 0;
    return ok;
}
