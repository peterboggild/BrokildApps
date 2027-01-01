#include "Engine.h"

/*  The factory sounds.  Sparse lists in real units: what a sound does not
    mention is the default.  Their levels are not typed here: `anprobe level`
    measures every sound on the standard phrase and writes PresetTrims.inc.

    Every sound also says where a few PANIC knobs go while ATTACK is held, so
    the button does something in all of them.                                */

namespace an {

#define PV(id, v) { p_##id, (float) (v) }
#define COUNT(a) ((int) (sizeof (a) / sizeof (a[0])))

//  lists
enum { SAW, PULSE, FOLDW, VOX };
enum { LADDER, SCREAM, COMB, THROAT };
enum { TUBE, CLIP, FOLD, RECT, CRUSH, AMP };
enum { PRE, POST, BOTH };
enum { XSINE, XSAW, XSQUARE, XNOISE, XMETAL };
enum { MIX, FM, RING, SYNC };
enum { L_SINE, L_TRI, L_DOWN, L_UP, L_SQUARE, L_RANDOM };
enum { FREE, BAR4, BAR2, BAR1, N2, N4, N8, N16, N32, N4T, N8T, N16T, N4D, N8D, N16D, NOTE_HALF, NOTE_1, NOTE_2, NOTE_3, NOTE_5, NOTE_7 };
enum { R_SLOW, R_LOW, R_MID, R_HIGH };          // LFO RANGE
enum { B_KEY, B_1, B_2, B_4, B_8, B_16, B_32, B_64, B_2T, B_4T, B_8T, B_16T, B_32T };      // B BEAT
enum { M_OFF, M_CUT, M_RES, M_DIRT, M_FB, M_FBTONE, M_ASH, M_BSH, M_PITCH, M_X1, M_X2, M_X3, M_BITE, M_UPLVL, M_MENACE };
enum { RETRIG, LEGATO };

// ======================================================================== HARD: techno, industrial, EBM
static const PresetValue S_KNUCKLE[] = {
    PV(hit, 0.65), PV(weight, 0.72), PV(bite, 0.5), PV(dirt, 0.6), PV(cutoff, 340), PV(res, 0.36), PV(length, 0.5),
    PV(a_wave, SAW), PV(a_shape, 0), PV(b_wave, PULSE), PV(b_shape, 0.2), PV(b_level, 0.7), PV(b_fine, 6),
    PV(filt_type, LADDER), PV(fenv_amt, 0.62), PV(fenv_decay, 0.16), PV(fenv_curve, 0.6), PV(fenv_sustain, 0.45), PV(keyfollow, 0.35),
    PV(drive_kind, TUBE), PV(drive_pos, POST), PV(drive_fb, 0.45), PV(fb_tone, 0.25),
    PV(snap, 14), PV(snap_time, 0.028), PV(crack, 0.35), PV(amp_sustain, 0.55), PV(amp_release, 0.07), PV(glue, 0.4),
    PV(lfo1_target, M_OFF),
    PV(pd_flinch, 0.5), PV(pd_choke, 0.36), PV(pd_tremor, 0.45), PV(pd_seizure, 0.5),
};
static const PresetValue S_RIVET[] = {
    PV(hit, 0.5), PV(weight, 0.66), PV(bite, 0.6), PV(dirt, 0.6), PV(cutoff, 260), PV(res, 0.4), PV(length, 0.2),
    PV(a_wave, PULSE), PV(a_shape, 0.3), PV(b_wave, SAW), PV(b_pitch, 12), PV(b_level, 0.6),
    PV(fenv_amt, 0.7), PV(fenv_decay, 0.12), PV(fenv_sustain, 0.15), PV(fenv_curve, 0.4),
    PV(drive_kind, CLIP), PV(drive_pos, PRE), PV(snap, 7), PV(snap_time, 0.015), PV(crack, 0.5),
    PV(amp_sustain, 0), PV(amp_release, 0.04), PV(glue, 0.35), PV(lfo1_target, M_OFF),
    PV(pd_flinch, 0.6), PV(pd_seizure, 0.6), PV(pd_blackout, 0.4), PV(pd_throat, 0.5),
};
static const PresetValue S_PISTON[] = {
    PV(hit, 0.8), PV(weight, 0.75), PV(bite, 0.35), PV(dirt, 0.55), PV(cutoff, 300), PV(res, 0.2), PV(length, 0.22),
    PV(core_shape, 0.3), PV(a_wave, FOLDW), PV(a_shape, 0.35), PV(b_level, 0),
    PV(fenv_amt, 0.5), PV(fenv_decay, 0.2), PV(drive_kind, RECT), PV(drive_pos, POST), PV(drive_fb, 0.4), PV(fb_tone, 0.5),
    PV(snap, 24), PV(snap_time, 0.02), PV(crack, 0.5), PV(amp_sustain, 0.2), PV(amp_release, 0.06), PV(lfo1_target, M_OFF),
    PV(menv_target, M_ASH), PV(menv_amt, 0.35),
    PV(pd_choke, 0.49), PV(pd_tremor, 0.5), PV(pd_blackout, 0.5),
};
static const PresetValue S_HAMMERFALL[] = {
    PV(hit, 1.0), PV(weight, 0.95), PV(bite, 0.45), PV(dirt, 0.7), PV(cutoff, 600), PV(res, 0.1), PV(length, 0.3),
    PV(core_shape, 0.15), PV(a_wave, SAW), PV(b_wave, PULSE), PV(b_level, 0.5), PV(b_pitch, -12),
    PV(fenv_amt, 0.55), PV(fenv_decay, 0.1), PV(drive_kind, CLIP), PV(drive_pos, POST),
    PV(snap, 30), PV(snap_time, 0.045), PV(crack, 0.7), PV(amp_sustain, 0), PV(amp_release, 0.09), PV(glue, 0.5), PV(lfo1_target, M_OFF),
    PV(pd_flinch, 0.4), PV(pd_seizure, 0.7), PV(pd_intrusive, 0.5),
};
static const PresetValue S_COLDSTEEL[] = {
    PV(hit, 0.45), PV(weight, 0.6), PV(bite, 0.6), PV(dirt, 0.65), PV(cutoff, 650), PV(res, 0.55), PV(length, 0.4),
    PV(a_wave, PULSE), PV(a_shape, 0.7), PV(b_wave, SAW), PV(b_level, 0.6), PV(b_fine, -5),
    PV(uni_voices, 3), PV(uni_detune, 0.25), PV(width, 0.6),
    PV(filt_type, SCREAM), PV(fenv_amt, 0.4), PV(fenv_decay, 0.22), PV(fenv_sustain, 0.2),
    PV(drive_kind, CLIP), PV(drive_pos, POST), PV(amp_sustain, 0.6), PV(amp_release, 0.08), PV(lfo1_target, M_OFF),
    PV(pd_throat, 0.6), PV(pd_dissociate, 0.5), PV(pd_tunnel, 0.3528),
};
static const PresetValue S_GRINDHOUSE[] = {
    PV(hit, 0.35), PV(weight, 0.65), PV(bite, 0.5), PV(dirt, 0.75), PV(cutoff, 900), PV(res, 0.2), PV(length, 0.8),
    PV(a_wave, SAW), PV(b_wave, SAW), PV(b_level, 0.8), PV(b_fine, 11), PV(uni_voices, 3), PV(uni_detune, 0.3),
    PV(fenv_amt, 0.3), PV(fenv_decay, 0.4), PV(fenv_sustain, 0.3),
    PV(drive_kind, AMP), PV(drive_pos, POST), PV(drive_fb, 0.5), PV(fb_tone, 0.4),
    PV(amp_sustain, 0.8), PV(amp_release, 0.12), PV(lfo1_target, M_OFF),
    PV(pd_choke, 0.5625), PV(pd_tremor, 0.6), PV(pd_blackout, 0.4),
};
static const PresetValue S_JACKBOOT[] = {
    PV(hit, 0.55), PV(weight, 0.8), PV(bite, 0.55), PV(dirt, 0.6), PV(cutoff, 700), PV(res, 0.3), PV(length, 0.18),
    PV(core_shape, 0.8), PV(a_wave, PULSE), PV(a_shape, 0), PV(b_wave, PULSE), PV(b_shape, 0.4), PV(b_pitch, -12), PV(b_level, 0.5),
    PV(fenv_amt, 0.5), PV(fenv_decay, 0.12), PV(drive_kind, TUBE), PV(drive_pos, BOTH),
    PV(snap, 10), PV(snap_time, 0.02), PV(amp_sustain, 0.35), PV(amp_release, 0.05), PV(lfo1_target, M_OFF),
    PV(pd_flinch, 0.7), PV(pd_seizure, 0.5), PV(pd_choke, 0.25),
    PV(fenv_sustain, 0.3),
};
static const PresetValue S_WIRE[] = {
    PV(hit, 0.2), PV(weight, 0.55), PV(bite, 0.4), PV(dirt, 0.7), PV(cutoff, 260), PV(res, 0.8), PV(length, 0.3),
    PV(a_wave, SAW), PV(b_level, 0), PV(fenv_amt, 0.6), PV(fenv_decay, 0.2), PV(fenv_curve, 0.7), PV(keyfollow, 0.5),
    PV(drive_kind, CLIP), PV(drive_pos, POST), PV(mode, LEGATO), PV(glide, 0.06), PV(velocity, 0.6),
    PV(snap, 5), PV(crack, 0.1), PV(amp_sustain, 0.5), PV(amp_release, 0.05), PV(lfo1_target, M_OFF),
    PV(pd_flinch, 0.5), PV(pd_throat, 0.7), PV(pd_tremor, 0.4),
};
static const PresetValue S_OVERPRESSURE[] = {
    PV(hit, 0.4), PV(weight, 0.7), PV(bite, 0.6), PV(dirt, 0.55), PV(cutoff, 900), PV(res, 0.3), PV(length, 1.0),
    PV(a_wave, PULSE), PV(a_shape, 0.15), PV(b_wave, SAW), PV(b_level, 0.6), PV(b_pitch, 12),
    PV(fenv_amt, 0.2), PV(drive_kind, FOLD), PV(drive_pos, PRE),
    PV(lfo1_target, M_CUT), PV(lfo1_sync, N8), PV(lfo1_shape, L_DOWN), PV(lfo1_amt, 0.5),
    PV(lfo2_target, M_DIRT), PV(lfo2_sync, BAR1), PV(lfo2_shape, L_UP), PV(lfo2_amt, 0.3),
    PV(amp_sustain, 0.85), PV(amp_release, 0.08),
    PV(pd_seizure, 0.6), PV(pd_blackout, 0.5), PV(pd_tunnel, 0.2969),
};
static const PresetValue S_BULKHEAD[] = {
    PV(hit, 0.7), PV(weight, 0.7), PV(bite, 0.55), PV(dirt, 0.6), PV(cutoff, 320), PV(res, 0.25), PV(length, 0.25),
    PV(a_wave, SAW), PV(a_shape, 0.15), PV(b_wave, FOLDW), PV(b_shape, 0.5), PV(b_level, 0.5),
    PV(aux3_wave, XMETAL), PV(aux3_int, 19), PV(aux3_level, 0.3), PV(aux3_role, MIX),
    PV(fenv_amt, 0.75), PV(fenv_decay, 0.11), PV(fenv_curve, 0.7), PV(drive_kind, AMP), PV(drive_pos, POST),
    PV(snap, 19), PV(snap_time, 0.02), PV(crack, 0.8), PV(amp_sustain, 0.25), PV(amp_release, 0.06), PV(lfo1_target, M_OFF),
    PV(pd_flinch, 0.6), PV(pd_intrusive, 0.6), PV(pd_choke, 0.25),
    PV(fenv_sustain, 0.3),
};

// ======================================================================== GROWL: dubstep, neuro
static const PresetValue S_THROATSINGER[] = {
    PV(hit, 0.3), PV(weight, 0.7), PV(bite, 0.6), PV(dirt, 0.7), PV(cutoff, 1100), PV(res, 0.8), PV(length, 1.2),
    PV(a_wave, SAW), PV(b_wave, VOX), PV(b_shape, 0.4), PV(b_level, 0.6), PV(uni_voices, 3), PV(uni_detune, 0.2),
    PV(filt_type, THROAT), PV(fenv_amt, 0.1), PV(keyfollow, 0),
    PV(drive_kind, AMP), PV(drive_pos, POST), PV(drive_fb, 0.55), PV(fb_tone, 0.3),
    PV(lfo1_target, M_CUT), PV(lfo1_sync, N4), PV(lfo1_shape, L_SINE), PV(lfo1_amt, 0.5),
    PV(amp_sustain, 0.9), PV(amp_release, 0.1),
    PV(pd_throat, 0.7), PV(pd_tremor, 0.5), PV(pd_seizure, 0.5),
};
static const PresetValue S_YOI[] = {
    PV(hit, 0.4), PV(weight, 0.7), PV(bite, 0.55), PV(dirt, 0.65), PV(cutoff, 5200), PV(res, 0.8588), PV(length, 0.7),
    PV(a_wave, SAW), PV(a_shape, 0), PV(b_wave, PULSE), PV(b_level, 0.5), PV(b_fine, 8),
    PV(filt_type, THROAT), PV(fenv_amt, -0.55), PV(fenv_decay, 0.3), PV(fenv_curve, 0.25), PV(fenv_attack, 0.03), PV(keyfollow, 0),
    PV(drive_kind, CLIP), PV(drive_pos, POST), PV(amp_sustain, 0.8), PV(amp_release, 0.09), PV(lfo1_target, M_OFF),
    PV(pd_flinch, 0.7), PV(pd_choke, 0.25), PV(pd_blackout, 0.5),
};
static const PresetValue S_MAW[] = {
    PV(hit, 0.35), PV(weight, 0.72), PV(bite, 0.5), PV(dirt, 0.7), PV(cutoff, 900), PV(res, 0.5), PV(length, 1.0),
    PV(a_wave, FOLDW), PV(a_shape, 0.25), PV(b_wave, SAW), PV(b_level, 0.4),
    PV(aux1_wave, XSINE), PV(aux1_int, 0), PV(aux1_level, 0.45), PV(aux1_role, FM),
    PV(filt_type, SCREAM), PV(fenv_amt, 0.25), PV(fenv_decay, 0.3),
    PV(drive_kind, TUBE), PV(drive_pos, BOTH),
    PV(lfo1_target, M_X1), PV(lfo1_sync, N8T), PV(lfo1_shape, L_TRI), PV(lfo1_amt, 0.45),
    PV(lfo2_target, M_CUT), PV(lfo2_sync, N2), PV(lfo2_shape, L_SINE), PV(lfo2_amt, 0.3),
    PV(amp_sustain, 0.9), PV(amp_release, 0.09),
    PV(pd_throat, 0.6), PV(pd_dissociate, 0.6), PV(pd_seizure, 0.6),
};
static const PresetValue S_GNASH[] = {
    PV(hit, 0.3), PV(weight, 0.75), PV(bite, 0.45), PV(dirt, 0.6), PV(cutoff, 210), PV(res, 0.55), PV(length, 1.5),
    PV(a_wave, SAW), PV(b_wave, SAW), PV(b_level, 0.8), PV(b_fine, 9), PV(uni_voices, 5), PV(uni_detune, 0.35), PV(width, 0.7),
    PV(fenv_amt, 0.1), PV(drive_kind, RECT), PV(drive_pos, POST),
    PV(lfo1_target, M_CUT), PV(lfo1_sync, N8), PV(lfo1_shape, L_SINE), PV(lfo1_amt, 0.62),
    PV(amp_sustain, 1), PV(amp_release, 0.1),
    PV(pd_choke, 0.36), PV(pd_seizure, 0.7), PV(pd_tunnel, 0.2408),
};
static const PresetValue S_CHAINSAW[] = {
    PV(hit, 0.5), PV(weight, 0.7), PV(bite, 0.5), PV(dirt, 0.5), PV(cutoff, 5000), PV(res, 0.3), PV(length, 1.0),
    PV(a_wave, SAW), PV(b_wave, PULSE), PV(b_level, 0.35), PV(b_pitch, -12),
    PV(aux1_wave, XSAW), PV(aux1_int, 0), PV(aux1_level, 0.3), PV(aux1_role, SYNC),
    PV(filt_type, SCREAM), PV(fenv_amt, 0.1), PV(drive_kind, CLIP), PV(drive_pos, POST),
    PV(lfo1_target, M_X1), PV(lfo1_sync, N4), PV(lfo1_shape, L_UP), PV(lfo1_amt, 0.42),
    PV(amp_sustain, 0.9), PV(amp_release, 0.07),
    PV(pd_flinch, 0.6), PV(pd_tremor, 0.6), PV(pd_blackout, 0.5),
};
static const PresetValue S_BILE[] = {
    PV(hit, 0.35), PV(weight, 0.75), PV(bite, 0.4), PV(dirt, 0.5), PV(cutoff, 170), PV(res, 0.8), PV(length, 1.0),
    PV(a_wave, SAW), PV(b_wave, PULSE), PV(b_shape, 0.5), PV(b_level, 0.6),
    PV(filt_type, COMB), PV(fenv_amt, 0.1), PV(keyfollow, 0), PV(drive_kind, FOLD), PV(drive_pos, PRE),
    PV(lfo1_target, M_CUT), PV(lfo1_sync, N8), PV(lfo1_shape, L_TRI), PV(lfo1_amt, 0.4),
    PV(amp_sustain, 0.9), PV(amp_release, 0.08),
    PV(pd_throat, 0.7), PV(pd_dissociate, 0.5), PV(pd_intrusive, 0.5),
};
static const PresetValue S_LARYNX[] = {
    PV(hit, 0.3), PV(weight, 0.72), PV(bite, 0.55), PV(dirt, 0.6), PV(cutoff, 2600), PV(res, 0.15), PV(length, 1.0),
    PV(a_wave, VOX), PV(a_shape, 0.3), PV(b_wave, SAW), PV(b_level, 0.4), PV(uni_voices, 3), PV(uni_detune, 0.15),
    PV(fenv_amt, 0.1), PV(drive_kind, AMP), PV(drive_pos, POST), PV(drive_fb, 0.65), PV(fb_tone, 0.35),
    PV(lfo1_target, M_ASH), PV(lfo1_sync, N8), PV(lfo1_shape, L_TRI), PV(lfo1_amt, 0.55),
    PV(lfo2_target, M_FBTONE), PV(lfo2_rate, 0.21), PV(lfo2_amt, 0.3),
    PV(amp_sustain, 0.9), PV(amp_release, 0.09),
    PV(pd_throat, 0.5), PV(pd_choke, 0.36), PV(pd_seizure, 0.5),
};
static const PresetValue S_TEETH[] = {
    PV(hit, 0.45), PV(weight, 0.7), PV(bite, 0.6), PV(dirt, 0.45), PV(cutoff, 800), PV(res, 0.7), PV(length, 0.8),
    PV(a_wave, SAW), PV(b_wave, SAW), PV(b_level, 0.7), PV(b_fine, -13), PV(uni_voices, 3), PV(uni_detune, 0.3),
    PV(filt_type, SCREAM), PV(fenv_amt, 0.15), PV(drive_kind, CRUSH), PV(drive_pos, POST),
    PV(lfo1_target, M_CUT), PV(lfo1_sync, N16), PV(lfo1_shape, L_RANDOM), PV(lfo1_amt, 0.5),
    PV(amp_sustain, 0.9), PV(amp_release, 0.06),
    PV(pd_flinch, 0.7), PV(pd_seizure, 0.6), PV(pd_blackout, 0.4),
};
static const PresetValue S_FERAL[] = {
    PV(hit, 0.4), PV(weight, 0.7), PV(bite, 0.45), PV(dirt, 0.7), PV(cutoff, 1500), PV(res, 0.15), PV(length, 1.2),
    PV(a_wave, SAW), PV(b_wave, PULSE), PV(b_level, 0.5), PV(b_shape, 0.3),
    PV(fenv_amt, 0.2), PV(drive_kind, TUBE), PV(drive_pos, POST), PV(drive_fb, 0.85), PV(fb_tone, 0.4),
    PV(lfo1_target, M_FBTONE), PV(lfo1_sync, N4), PV(lfo1_shape, L_SINE), PV(lfo1_amt, 0.55),
    PV(amp_sustain, 0.9), PV(amp_release, 0.08),
    PV(pd_choke, 0.36), PV(pd_dissociate, 0.6), PV(pd_tremor, 0.5),
};
static const PresetValue S_SPITE[] = {
    PV(hit, 0.55), PV(weight, 0.7), PV(bite, 0.7), PV(dirt, 0.6), PV(cutoff, 420), PV(res, 0.45), PV(length, 0.5),
    PV(a_wave, FOLDW), PV(a_shape, 0.1), PV(b_wave, VOX), PV(b_shape, 0.6), PV(b_level, 0.5),
    PV(aux2_wave, XSQUARE), PV(aux2_int, 12), PV(aux2_level, 0.35), PV(aux2_role, RING),
    PV(fenv_amt, 0.5), PV(fenv_decay, 0.25), PV(fenv_sustain, 0.25), PV(drive_kind, FOLD), PV(drive_pos, POST),
    PV(menv_target, M_ASH), PV(menv_amt, 0.6), PV(lfo1_target, M_OFF),
    PV(amp_sustain, 0.75), PV(amp_release, 0.08),
    PV(pd_flinch, 0.6), PV(pd_throat, 0.6), PV(pd_intrusive, 0.5),
};

// ======================================================================== REESE: drum and bass
static const PresetValue S_UNDERTOW[] = {
    PV(hit, 0.15), PV(weight, 0.72), PV(bite, 0.4), PV(dirt, 0.5), PV(cutoff, 1100), PV(res, 0.15), PV(length, 2.0), PV(menace, 0.15),
    PV(a_wave, SAW), PV(b_wave, SAW), PV(b_level, 1.0), PV(b_fine, 18), PV(uni_voices, 3), PV(uni_detune, 0.35), PV(width, 0.8),
    PV(fenv_amt, 0.15), PV(fenv_decay, 0.6), PV(drive_kind, TUBE), PV(drive_pos, POST),
    PV(lfo1_target, M_OFF), PV(lfo2_target, M_CUT), PV(lfo2_rate, 0.15), PV(lfo2_amt, 0.18),
    PV(amp_sustain, 1), PV(amp_release, 0.15), PV(amp_attack, 0.004), PV(mode, LEGATO), PV(glide, 0.05),
    PV(pd_dissociate, 0.7), PV(pd_tunnel, 0.2969), PV(pd_tremor, 0.4),
};
static const PresetValue S_BLACKICE[] = {
    PV(hit, 0.25), PV(weight, 0.68), PV(bite, 0.5), PV(dirt, 0.55), PV(cutoff, 600), PV(res, 0.5), PV(length, 2.0),
    PV(a_wave, SAW), PV(b_wave, SAW), PV(b_level, 0.9), PV(b_fine, -22), PV(uni_voices, 5), PV(uni_detune, 0.3), PV(width, 0.9),
    PV(filt_type, SCREAM), PV(fenv_amt, 0.1), PV(drive_kind, CLIP), PV(drive_pos, BOTH),
    PV(lfo1_target, M_OFF), PV(lfo2_target, M_CUT), PV(lfo2_rate, 0.11), PV(lfo2_shape, L_TRI), PV(lfo2_amt, 0.3),
    PV(amp_sustain, 1), PV(amp_release, 0.12), PV(mode, LEGATO), PV(glide, 0.04),
    PV(pd_throat, 0.6), PV(pd_dissociate, 0.5), PV(pd_seizure, 0.5),
};
static const PresetValue S_SWARM[] = {
    PV(hit, 0.2), PV(weight, 0.65), PV(bite, 0.45), PV(dirt, 0.5), PV(cutoff, 1800), PV(res, 0.1), PV(length, 2.0),
    PV(a_wave, SAW), PV(b_wave, SAW), PV(b_level, 0.9), PV(b_pitch, 12), PV(uni_voices, 7), PV(uni_detune, 0.6), PV(width, 1.0),
    PV(fenv_amt, 0.2), PV(fenv_decay, 0.5), PV(drive_kind, AMP), PV(drive_pos, POST),
    PV(lfo1_target, M_OFF), PV(amp_sustain, 1), PV(amp_release, 0.15),
    PV(pd_dissociate, 0.8), PV(pd_tremor, 0.6), PV(pd_blackout, 0.4),
};
static const PresetValue S_HORNET[] = {
    PV(hit, 0.3), PV(weight, 0.7), PV(bite, 0.55), PV(dirt, 0.4), PV(cutoff, 1200), PV(res, 0.25), PV(length, 2.0),
    PV(a_wave, SAW), PV(b_wave, PULSE), PV(b_shape, 0.3), PV(b_level, 0.8), PV(b_fine, 15), PV(uni_voices, 3), PV(uni_detune, 0.4), PV(width, 0.7),
    PV(fenv_amt, 0.1), PV(drive_kind, FOLD), PV(drive_pos, POST),
    PV(lfo1_target, M_DIRT), PV(lfo1_sync, N2), PV(lfo1_shape, L_TRI), PV(lfo1_amt, 0.45),
    PV(amp_sustain, 1), PV(amp_release, 0.1), PV(mode, LEGATO), PV(glide, 0.03),
    PV(pd_flinch, 0.5), PV(pd_choke, 0.36), PV(pd_seizure, 0.6),
};
static const PresetValue S_TARPIT[] = {
    PV(hit, 0.2), PV(weight, 0.8), PV(bite, 0.3), PV(dirt, 0.35), PV(cutoff, 420), PV(res, 0.3), PV(length, 2.5), PV(menace, 0.45),
    PV(a_wave, PULSE), PV(a_shape, 0.2), PV(b_wave, PULSE), PV(b_shape, 0.45), PV(b_level, 0.9), PV(b_fine, 14),
    PV(uni_voices, 3), PV(uni_detune, 0.25), PV(width, 0.6),
    PV(fenv_amt, 0.25), PV(fenv_decay, 1.2), PV(fenv_sustain, 0.4), PV(drive_kind, RECT), PV(drive_pos, POST),
    PV(lfo1_target, M_OFF), PV(amp_sustain, 1), PV(amp_release, 0.25), PV(amp_attack, 0.01),
    PV(pd_tunnel, 0.4088), PV(pd_dissociate, 0.6), PV(pd_throat, 0.5),
};
static const PresetValue S_RIPTIDE[] = {
    PV(hit, 0.35), PV(weight, 0.7), PV(bite, 0.5), PV(dirt, 0.55), PV(cutoff, 450), PV(res, 0.4), PV(length, 1.5),
    PV(a_wave, SAW), PV(b_wave, SAW), PV(b_level, 1.0), PV(b_fine, 25), PV(uni_voices, 3), PV(uni_detune, 0.45), PV(width, 0.85),
    PV(fenv_amt, 0.1), PV(drive_kind, TUBE), PV(drive_pos, BOTH), PV(drive_fb, 0.45), PV(fb_tone, 0.55),
    PV(lfo1_target, M_CUT), PV(lfo1_sync, N4D), PV(lfo1_shape, L_SINE), PV(lfo1_amt, 0.4),
    PV(lfo2_target, M_FBTONE), PV(lfo2_rate, 0.09), PV(lfo2_amt, 0.25),
    PV(amp_sustain, 1), PV(amp_release, 0.12),
    PV(pd_choke, 0.25), PV(pd_intrusive, 0.6), PV(pd_blackout, 0.4),
};

// ======================================================================== SUB: weight first
static const PresetValue S_DEADWEIGHT[] = {
    PV(hit, 0.9), PV(weight, 1.0), PV(bite, 0.2), PV(dirt, 0.5), PV(cutoff, 500), PV(res, 0.1), PV(length, 1.4),
    PV(core_shape, 0.1), PV(a_wave, SAW), PV(a_level, 0.35), PV(b_level, 0),
    PV(fenv_amt, 0.3), PV(fenv_decay, 0.3), PV(drive_kind, TUBE), PV(drive_pos, POST),
    PV(snap, 12), PV(snap_time, 0.06), PV(crack, 0.2), PV(amp_sustain, 0), PV(amp_release, 0.3),
    PV(mode, LEGATO), PV(glide, 0.08), PV(glue, 0.45), PV(lfo1_target, M_OFF),
    PV(pd_flinch, 0.5), PV(pd_tremor, 0.6), PV(pd_choke, 0.16), PV(core_too, 0),
};
static const PresetValue S_BLUNT[] = {
    PV(hit, 0.4), PV(weight, 0.92), PV(bite, 0.15), PV(dirt, 0.4), PV(cutoff, 350), PV(res, 0.15), PV(length, 0.6),
    PV(core_shape, 0.5), PV(a_wave, PULSE), PV(a_level, 0.5), PV(b_level, 0),
    PV(fenv_amt, 0.35), PV(fenv_decay, 0.12), PV(drive_kind, CLIP), PV(drive_pos, PRE),
    PV(snap, 5), PV(snap_time, 0.02), PV(crack, 0.15), PV(amp_sustain, 0.6), PV(amp_release, 0.06), PV(lfo1_target, M_OFF),
    PV(pd_choke, 0.25), PV(pd_tunnel, 0.2969), PV(pd_seizure, 0.4),
};
static const PresetValue S_LOWBLOW[] = {
    PV(hit, 0.8), PV(weight, 0.9), PV(bite, 0.45), PV(dirt, 0.8), PV(cutoff, 900), PV(res, 0.15), PV(length, 0.9),
    PV(core_shape, 0.2), PV(a_wave, FOLDW), PV(a_shape, 0.2), PV(a_level, 0.8), PV(b_level, 0),
    PV(fenv_amt, 0.35), PV(fenv_decay, 0.25), PV(drive_kind, CLIP), PV(drive_pos, POST),
    PV(snap, 18), PV(snap_time, 0.04), PV(crack, 0.4), PV(amp_sustain, 0.15), PV(amp_release, 0.2), PV(glue, 0.5), PV(lfo1_target, M_OFF),
    PV(pd_flinch, 0.5), PV(pd_blackout, 0.5), PV(pd_tremor, 0.5),
};
static const PresetValue S_FLOOR[] = {
    PV(hit, 0.3), PV(weight, 0.85), PV(bite, 0.3), PV(dirt, 0.45), PV(cutoff, 600), PV(res, 0.2), PV(length, 1.0),
    PV(core_shape, 1.0), PV(core_oct, 1), PV(a_wave, PULSE), PV(a_shape, 0.1), PV(b_wave, SAW), PV(b_level, 0.5),
    PV(fenv_amt, 0.3), PV(fenv_decay, 0.2), PV(drive_kind, TUBE), PV(drive_pos, PRE),
    PV(amp_sustain, 0.8), PV(amp_release, 0.08), PV(lfo1_target, M_OFF),
    PV(pd_choke, 0.36), PV(pd_seizure, 0.5), PV(pd_dissociate, 0.4),
};
static const PresetValue S_PRESSUREDROP[] = {
    PV(hit, 1.0), PV(weight, 1.0), PV(bite, 0.25), PV(dirt, 0.6), PV(cutoff, 700), PV(res, 0.1), PV(length, 2.0),
    PV(core_shape, 0.05), PV(a_wave, SAW), PV(a_level, 0.5), PV(b_level, 0),
    PV(fenv_amt, 0.4), PV(fenv_decay, 0.5), PV(drive_kind, RECT), PV(drive_pos, POST),
    PV(snap, 24), PV(snap_time, 0.2), PV(crack, 0.3), PV(amp_sustain, 0), PV(amp_release, 0.4), PV(lfo1_target, M_OFF),
    PV(pd_flinch, 0.4), PV(pd_tunnel, 0.3528), PV(pd_blackout, 0.4),
};
static const PresetValue S_SEISMIC[] = {
    PV(hit, 0.5), PV(weight, 0.95), PV(bite, 0.3), PV(dirt, 0.65), PV(cutoff, 250), PV(res, 0.2), PV(length, 1.5),
    PV(core_shape, 0.35), PV(a_wave, SAW), PV(b_wave, SAW), PV(b_level, 0.8), PV(b_pitch, -12), PV(b_fine, 7),
    PV(fenv_amt, 0.3), PV(fenv_decay, 0.4), PV(fenv_sustain, 0.3), PV(drive_kind, AMP), PV(drive_pos, POST),
    PV(amp_sustain, 0.9), PV(amp_release, 0.15), PV(lfo1_target, M_OFF),
    PV(lfo2_target, M_UPLVL), PV(lfo2_rate, 6.5), PV(lfo2_shape, L_TRI), PV(lfo2_amt, 0.25),
    PV(pd_tremor, 0.8), PV(pd_choke, 0.25),
};

// ======================================================================== METAL: doom, metal, struck things
static const PresetValue S_MONOLITH[] = {
    PV(hit, 0.3), PV(weight, 0.75), PV(bite, 0.55), PV(dirt, 0.9), PV(cutoff, 2200), PV(res, 0.1), PV(length, 3.0), PV(menace, 0.25),
    PV(a_wave, SAW), PV(b_wave, PULSE), PV(b_level, 0.7), PV(b_pitch, -12), PV(uni_voices, 3), PV(uni_detune, 0.2), PV(width, 0.7),
    PV(fenv_amt, 0.1), PV(drive_kind, AMP), PV(drive_pos, BOTH), PV(drive_fb, 0.4), PV(fb_tone, 0.2),
    PV(amp_attack, 0.004), PV(amp_sustain, 1), PV(amp_release, 0.25), PV(lfo1_target, M_OFF),
    PV(pd_choke, 0.36), PV(pd_tremor, 0.5), PV(pd_dissociate, 0.5),
};
static const PresetValue S_RUST[] = {
    PV(hit, 0.4), PV(weight, 0.7), PV(bite, 0.4), PV(dirt, 0.5), PV(cutoff, 110), PV(res, 0.85), PV(length, 1.5),
    PV(a_wave, SAW), PV(b_wave, PULSE), PV(b_level, 0.5), PV(b_shape, 0.6),
    PV(aux3_wave, XMETAL), PV(aux3_int, 12), PV(aux3_level, 0.3), PV(aux3_role, MIX),
    PV(filt_type, COMB), PV(fenv_amt, 0.06), PV(keyfollow, 1), PV(drive_kind, RECT), PV(drive_pos, POST),
    PV(amp_sustain, 0.85), PV(amp_release, 0.2), PV(lfo1_target, M_OFF),
    PV(lfo2_target, M_CUT), PV(lfo2_rate, 0.17), PV(lfo2_amt, 0.05),
    PV(pd_dissociate, 0.6), PV(pd_intrusive, 0.5), PV(pd_throat, 0.5),
};
static const PresetValue S_ANVIL[] = {
    PV(hit, 1.0), PV(weight, 0.8), PV(bite, 0.5), PV(dirt, 0.45), PV(cutoff, 300), PV(res, 0.9), PV(length, 0.35),
    PV(a_wave, PULSE), PV(a_shape, 0.5), PV(b_level, 0),
    PV(aux2_wave, XMETAL), PV(aux2_int, 7), PV(aux2_level, 0.5), PV(aux2_role, RING),
    PV(filt_type, COMB), PV(fenv_amt, 0.3), PV(fenv_decay, 0.08), PV(keyfollow, 1), PV(drive_kind, CLIP), PV(drive_pos, POST),
    PV(snap, 9), PV(snap_time, 0.012), PV(crack, 0.9), PV(amp_sustain, 0), PV(amp_release, 0.12), PV(lfo1_target, M_OFF),
    PV(pd_flinch, 0.7), PV(pd_seizure, 0.6), PV(pd_intrusive, 0.6),
};
static const PresetValue S_DOWNTUNED[] = {
    PV(hit, 0.5), PV(weight, 0.72), PV(bite, 0.7), PV(dirt, 0.8), PV(cutoff, 1400), PV(res, 0.15), PV(length, 0.16),
    PV(a_wave, SAW), PV(b_wave, PULSE), PV(b_level, 0.6), PV(b_shape, 0.2), PV(b_fine, 5),
    PV(fenv_amt, 0.35), PV(fenv_decay, 0.08), PV(drive_kind, AMP), PV(drive_pos, POST),
    PV(snap, 3), PV(snap_time, 0.01), PV(crack, 0.6), PV(amp_sustain, 0.15), PV(amp_release, 0.05), PV(lfo1_target, M_OFF),
    PV(pd_choke, 0.49), PV(pd_flinch, 0.5), PV(pd_blackout, 0.4),
};
static const PresetValue S_CHAINS[] = {
    PV(hit, 0.6), PV(weight, 0.72), PV(bite, 0.5), PV(dirt, 0.55), PV(cutoff, 1600), PV(res, 0.25), PV(length, 0.6),
    PV(a_wave, SAW), PV(b_wave, FOLDW), PV(b_shape, 0.3), PV(b_level, 0.5),
    PV(aux2_wave, XSQUARE), PV(aux2_int, 7), PV(aux2_level, 0.6), PV(aux2_role, RING),
    PV(fenv_amt, 0.3), PV(fenv_decay, 0.2), PV(drive_kind, CLIP), PV(drive_pos, POST),
    PV(crack, 0.6), PV(amp_sustain, 0.5), PV(amp_release, 0.1), PV(lfo1_target, M_OFF),
    PV(pd_seizure, 0.6), PV(pd_dissociate, 0.6), PV(pd_flinch, 0.5),
};
static const PresetValue S_SLUDGE[] = {
    PV(hit, 0.25), PV(weight, 0.8), PV(bite, 0.35), PV(dirt, 0.75), PV(cutoff, 600), PV(res, 0.25), PV(length, 3.0), PV(menace, 0.5),
    PV(a_wave, SAW), PV(a_shape, 0), PV(b_wave, SAW), PV(b_level, 0.8), PV(b_pitch, -12), PV(b_fine, -8),
    PV(fenv_amt, 0.2), PV(fenv_attack, 0.05), PV(fenv_decay, 1.0), PV(fenv_sustain, 0.5),
    PV(drive_kind, RECT), PV(drive_pos, BOTH), PV(drive_fb, 0.7), PV(fb_tone, 0.1),
    PV(amp_attack, 0.008), PV(amp_sustain, 1), PV(amp_release, 0.3), PV(lfo1_target, M_OFF),
    PV(pd_choke, 0.64), PV(pd_tunnel, 0.2969), PV(pd_tremor, 0.4),
};

// ======================================================================== DREAD: soundtrack, dystopia
static const PresetValue S_VERDICT[] = {
    PV(hit, 0.1), PV(weight, 0.72), PV(bite, 0.35), PV(dirt, 0.45), PV(cutoff, 320), PV(res, 0.2), PV(length, 3.0), PV(menace, 0.3),
    PV(a_wave, SAW), PV(b_wave, SAW), PV(b_level, 0.9), PV(b_fine, 10), PV(uni_voices, 5), PV(uni_detune, 0.3), PV(width, 0.8),
    PV(fenv_amt, 0.5), PV(fenv_attack, 0.25), PV(fenv_decay, 1.5), PV(fenv_sustain, 0.6), PV(fenv_curve, 0.2),
    PV(drive_kind, TUBE), PV(drive_pos, POST), PV(amp_attack, 0.08), PV(amp_sustain, 0.9), PV(amp_release, 0.8), PV(lfo1_target, M_OFF),
    PV(pd_tunnel, 0.4088), PV(pd_tremor, 0.6), PV(pd_dissociate, 0.5),
};
static const PresetValue S_SURVEILLANCE[] = {
    PV(hit, 0.2), PV(weight, 0.7), PV(bite, 0.4), PV(dirt, 0.4), PV(cutoff, 900), PV(res, 0.7325), PV(length, 3.0), PV(menace, 0.2),
    PV(a_wave, PULSE), PV(a_shape, 0.35), PV(b_wave, VOX), PV(b_shape, 0.3), PV(b_level, 0.5),
    PV(filt_type, THROAT), PV(fenv_amt, 0), PV(keyfollow, 0), PV(drive_kind, CRUSH), PV(drive_pos, POST),
    PV(lfo1_target, M_UPLVL), PV(lfo1_sync, N16), PV(lfo1_shape, L_SQUARE), PV(lfo1_amt, 0.7),
    PV(lfo2_target, M_CUT), PV(lfo2_rate, 0.06), PV(lfo2_shape, L_TRI), PV(lfo2_amt, 0.45),
    PV(amp_attack, 0.02), PV(amp_sustain, 1), PV(amp_release, 0.5),
    PV(pd_intrusive, 0.7), PV(pd_blackout, 0.5), PV(pd_tunnel, 0.2408),
};
static const PresetValue S_HOLLOWCITY[] = {
    PV(hit, 0.1), PV(weight, 0.68), PV(bite, 0.3), PV(dirt, 0.4), PV(cutoff, 700), PV(res, 0.8588), PV(length, 4.0), PV(menace, 0.6),
    PV(a_wave, VOX), PV(a_shape, 0.2), PV(b_wave, SAW), PV(b_level, 0.6), PV(b_fine, 12), PV(uni_voices, 3), PV(uni_detune, 0.3), PV(width, 0.9),
    PV(filt_type, THROAT), PV(fenv_amt, 0), PV(keyfollow, 0), PV(drive_kind, TUBE), PV(drive_pos, PRE),
    PV(lfo1_target, M_OFF), PV(lfo2_target, M_CUT), PV(lfo2_rate, 0.07), PV(lfo2_amt, 0.5),
    PV(amp_attack, 0.15), PV(amp_sustain, 1), PV(amp_release, 1.2),
    PV(pd_dissociate, 0.8), PV(pd_throat, 0.6), PV(pd_tunnel, 0.2969),
};
static const PresetValue S_SIRENBELOW[] = {
    PV(hit, 0.15), PV(weight, 0.7), PV(bite, 0.45), PV(dirt, 0.5), PV(cutoff, 500), PV(res, 0.85), PV(length, 3.0),
    PV(a_wave, SAW), PV(b_wave, SAW), PV(b_level, 0.7), PV(b_pitch, 7),
    PV(filt_type, SCREAM), PV(fenv_amt, 0.1), PV(keyfollow, 0.8), PV(drive_kind, TUBE), PV(drive_pos, POST),
    PV(lfo1_target, M_PITCH), PV(lfo1_rate, 0.12), PV(lfo1_shape, L_TRI), PV(lfo1_amt, 0.2),
    PV(lfo2_target, M_CUT), PV(lfo2_rate, 0.23), PV(lfo2_shape, L_SINE), PV(lfo2_amt, 0.4),
    PV(amp_attack, 0.05), PV(amp_sustain, 1), PV(amp_release, 0.7), PV(mode, LEGATO), PV(glide, 0.3),
    PV(pd_tremor, 0.7), PV(pd_dissociate, 0.6), PV(pd_blackout, 0.3),
};
static const PresetValue S_DEEPSTATE[] = {
    PV(hit, 0.1), PV(weight, 0.9), PV(bite, 0.2), PV(dirt, 0.5), PV(cutoff, 450), PV(res, 0.2), PV(length, 5.0), PV(menace, 0.85),
    PV(core_shape, 0.3), PV(a_wave, SAW), PV(b_wave, PULSE), PV(b_level, 0.6), PV(b_shape, 0.3),
    PV(fenv_amt, 0.2), PV(fenv_attack, 0.5), PV(fenv_decay, 3.0), PV(fenv_sustain, 0.5),
    PV(drive_kind, TUBE), PV(drive_pos, POST), PV(drive_fb, 0.65), PV(fb_tone, 0.15),
    PV(amp_attack, 0.2), PV(amp_sustain, 1), PV(amp_release, 1.5), PV(lfo1_target, M_OFF),
    PV(pd_tunnel, 0.3528), PV(pd_choke, 0.25), PV(pd_intrusive, 0.5),
};
static const PresetValue S_TERMINAL[] = {
    PV(hit, 0.5), PV(weight, 0.7), PV(bite, 0.5), PV(dirt, 0.7), PV(cutoff, 220), PV(res, 0.6), PV(length, 0.6),
    PV(a_wave, PULSE), PV(a_shape, 0.6), PV(b_wave, PULSE), PV(b_level, 0.5), PV(b_pitch, 12), PV(b_shape, 0.6),
    PV(aux3_wave, XNOISE), PV(aux3_int, 12), PV(aux3_level, 0.25), PV(aux3_role, MIX),
    PV(fenv_amt, 0.2), PV(drive_kind, CRUSH), PV(drive_pos, POST),
    PV(lfo1_target, M_CUT), PV(lfo1_sync, N8), PV(lfo1_shape, L_RANDOM), PV(lfo1_amt, 0.45),
    PV(lfo2_target, M_DIRT), PV(lfo2_sync, N4), PV(lfo2_shape, L_RANDOM), PV(lfo2_amt, 0.3),
    PV(amp_sustain, 0.8), PV(amp_release, 0.06),
    PV(pd_seizure, 0.8), PV(pd_blackout, 0.5), PV(pd_intrusive, 0.5),
    PV(filt_type, COMB),
    PV(keyfollow, 0),
};
static const PresetValue S_AFTERMATH[] = {
    PV(hit, 0.1), PV(weight, 0.75), PV(bite, 0.5), PV(dirt, 0.4), PV(cutoff, 2600), PV(res, 0.2), PV(length, 4.0), PV(menace, 0.35),
    PV(a_wave, FOLDW), PV(a_shape, 0.1), PV(b_wave, SAW), PV(b_level, 0.5), PV(b_fine, 9), PV(uni_voices, 3), PV(uni_detune, 0.25), PV(width, 0.8),
    PV(fenv_amt, 0.1), PV(drive_kind, FOLD), PV(drive_pos, POST),
    PV(lfo1_target, M_DIRT), PV(lfo1_rate, 0.08), PV(lfo1_shape, L_TRI), PV(lfo1_amt, 0.5),
    PV(lfo2_target, M_ASH), PV(lfo2_rate, 0.05), PV(lfo2_shape, L_SINE), PV(lfo2_amt, 0.4),
    PV(amp_attack, 0.3), PV(amp_sustain, 1), PV(amp_release, 1.5),
    PV(pd_dissociate, 0.7), PV(pd_tunnel, 0.3528), PV(pd_tremor, 0.5),
};
static const PresetValue S_CURFEW[] = {
    PV(hit, 0.6), PV(weight, 0.8), PV(bite, 0.4), PV(dirt, 0.6), PV(cutoff, 280), PV(res, 0.35), PV(length, 2.5), PV(menace, 0.4),
    PV(a_wave, SAW), PV(b_wave, SAW), PV(b_level, 0.8), PV(b_pitch, -12),
    PV(aux1_wave, XSINE), PV(aux1_int, 19), PV(aux1_level, 0.25), PV(aux1_role, FM),
    PV(fenv_amt, 0.55), PV(fenv_decay, 1.4), PV(fenv_curve, 0.3), PV(fenv_sustain, 0.15),
    PV(drive_kind, AMP), PV(drive_pos, POST), PV(drive_fb, 0.5), PV(fb_tone, 0.3),
    PV(snap, 12), PV(snap_time, 0.08), PV(crack, 0.5), PV(amp_sustain, 0.7), PV(amp_release, 0.6), PV(lfo1_target, M_OFF),
    PV(pd_flinch, 0.4), PV(pd_choke, 0.36), PV(pd_blackout, 0.5),
};

// ======================================================================== PANIC: the section, already on
static const PresetValue S_HEARTRATE[] = {
    PV(hit, 0.4), PV(weight, 0.8), PV(bite, 0.45), PV(dirt, 0.5), PV(cutoff, 900), PV(res, 0.3), PV(length, 2.0),
    PV(a_wave, SAW), PV(b_wave, PULSE), PV(b_level, 0.6), PV(b_fine, 6),
    PV(fenv_amt, 0.3), PV(fenv_decay, 0.4), PV(fenv_sustain, 0.6), PV(drive_kind, TUBE), PV(drive_pos, POST),
    PV(amp_sustain, 1), PV(amp_release, 0.1), PV(lfo1_target, M_OFF),
    PV(pa_tremor, 0.5), PV(pd_tremor, 1.0), PV(pd_choke, 0.25),
};
static const PresetValue S_SHORTOFBREATH[] = {
    PV(hit, 0.5), PV(weight, 0.7), PV(bite, 0.5), PV(dirt, 0.7), PV(cutoff, 1400), PV(res, 0.2), PV(length, 2.0),
    PV(a_wave, SAW), PV(b_wave, SAW), PV(b_level, 0.8), PV(b_fine, 12), PV(uni_voices, 3),
    PV(fenv_amt, 0.2), PV(drive_kind, AMP), PV(drive_pos, POST),
    PV(amp_sustain, 1), PV(amp_release, 0.1), PV(lfo1_target, M_OFF),
    PV(pa_choke, 0.64), PV(pd_choke, 1), PV(pd_tunnel, 0.3528), PV(pd_flinch, 0.5),
};
static const PresetValue S_CLENCH[] = {
    PV(hit, 0.5), PV(weight, 0.7), PV(bite, 0.5), PV(dirt, 0.6), PV(cutoff, 2500), PV(res, 0.15), PV(length, 0.9),
    PV(a_wave, SAW), PV(b_wave, PULSE), PV(b_level, 0.6), PV(b_shape, 0.3),
    PV(fenv_amt, 0.1), PV(drive_kind, CLIP), PV(drive_pos, PRE),
    PV(amp_sustain, 0.35), PV(amp_release, 0.5), PV(lfo1_target, M_OFF),
    PV(pa_throat, 0.85), PV(pd_throat, 1.0), PV(pd_tremor, 0.5), PV(pd_blackout, 0.4),
};
static const PresetValue S_OUTOFBODY[] = {
    PV(hit, 0.2), PV(weight, 0.75), PV(bite, 0.45), PV(dirt, 0.45), PV(cutoff, 1800), PV(res, 0.2), PV(length, 3.0), PV(menace, 0.2),
    PV(a_wave, SAW), PV(b_wave, SAW), PV(b_level, 0.9), PV(b_fine, 14), PV(uni_voices, 3), PV(uni_detune, 0.3), PV(width, 0.9),
    PV(fenv_amt, 0.15), PV(drive_kind, TUBE), PV(drive_pos, POST),
    PV(amp_attack, 0.01), PV(amp_sustain, 1), PV(amp_release, 0.4), PV(lfo1_target, M_OFF),
    PV(pa_dissociate, 0.7), PV(pd_dissociate, 1.0), PV(pd_tunnel, 0.3528),
};
static const PresetValue S_INTRUSION[] = {
    PV(hit, 0.6), PV(weight, 0.72), PV(bite, 0.5), PV(dirt, 0.6), PV(cutoff, 300), PV(res, 0.4), PV(length, 0.3),
    PV(a_wave, SAW), PV(b_wave, PULSE), PV(b_level, 0.6), PV(b_pitch, 12),
    PV(fenv_amt, 0.6), PV(fenv_decay, 0.15), PV(drive_kind, CLIP), PV(drive_pos, POST),
    PV(amp_sustain, 0.4), PV(amp_release, 0.08), PV(lfo1_target, M_OFF),
    PV(pa_intrusive, 0.6), PV(pd_intrusive, 1.0), PV(pa_seizure, 0.25), PV(pd_seizure, 0.7),
};
static const PresetValue S_TUNNELVISION[] = {
    PV(hit, 0.4), PV(weight, 0.75), PV(bite, 0.5), PV(dirt, 0.55), PV(cutoff, 3000), PV(res, 0.15), PV(length, 3.0),
    PV(a_wave, SAW), PV(b_wave, SAW), PV(b_level, 0.9), PV(b_fine, 10), PV(uni_voices, 5), PV(uni_detune, 0.35), PV(width, 1.0),
    PV(fenv_amt, 0.1), PV(drive_kind, TUBE), PV(drive_pos, POST),
    PV(amp_sustain, 1), PV(amp_release, 0.2), PV(lfo1_target, M_OFF),
    PV(pa_tunnel, 0.3528), PV(pd_tunnel, 0.5766), PV(pd_tremor, 0.5),
};
static const PresetValue S_FIT[] = {
    PV(hit, 0.6), PV(weight, 0.7), PV(bite, 0.55), PV(dirt, 0.65), PV(cutoff, 700), PV(res, 0.45), PV(length, 0.8),
    PV(a_wave, PULSE), PV(a_shape, 0.3), PV(b_wave, FOLDW), PV(b_shape, 0.4), PV(b_level, 0.6),
    PV(filt_type, SCREAM), PV(fenv_amt, 0.4), PV(fenv_decay, 0.2), PV(drive_kind, FOLD), PV(drive_pos, POST),
    PV(amp_sustain, 0.8), PV(amp_release, 0.08), PV(lfo1_target, M_OFF),
    PV(pa_seizure, 0.7), PV(pd_seizure, 1.0), PV(pa_flinch, 0.6), PV(pd_flinch, 1.0),
};
static const PresetValue S_LIGHTSOUT[] = {
    PV(hit, 0.5), PV(weight, 0.75), PV(bite, 0.45), PV(dirt, 0.6), PV(cutoff, 1000), PV(res, 0.3), PV(length, 2.0),
    PV(a_wave, SAW), PV(b_wave, SAW), PV(b_level, 0.8), PV(b_pitch, -12), PV(uni_voices, 3),
    PV(fenv_amt, 0.25), PV(fenv_decay, 0.5), PV(drive_kind, RECT), PV(drive_pos, POST),
    PV(amp_sustain, 1), PV(amp_release, 0.15), PV(lfo1_target, M_OFF),
    PV(pa_blackout, 0.65), PV(pd_blackout, 1.0), PV(pd_tunnel, 0.2969),
};
static const PresetValue S_FULLATTACK[] = {
    PV(hit, 0.7), PV(weight, 0.75), PV(bite, 0.55), PV(dirt, 0.7), PV(cutoff, 900), PV(res, 0.35), PV(length, 1.0), PV(menace, 0.3),
    PV(a_wave, SAW), PV(a_shape, 0), PV(b_wave, PULSE), PV(b_level, 0.7), PV(b_fine, 9), PV(uni_voices, 3), PV(uni_detune, 0.3),
    PV(fenv_amt, 0.45), PV(fenv_decay, 0.3), PV(fenv_sustain, 0.3), PV(drive_kind, FOLD), PV(drive_pos, PRE), PV(drive_fb, 0.5),
    PV(amp_sustain, 0.85), PV(amp_release, 0.1), PV(lfo1_target, M_OFF), PV(rise, 0.6), PV(calm, 2.0),
    PV(pa_flinch, 0.15), PV(pa_tremor, 0.1),
    PV(pd_flinch, 0.9), PV(pd_choke, 0.64), PV(pd_throat, 0.7), PV(pd_dissociate, 0.8), PV(pd_tremor, 0.9),
    PV(pd_intrusive, 0.7), PV(pd_tunnel, 0.2969), PV(pd_seizure, 0.8), PV(pd_blackout, 0.6),
    PV(filt_type, SCREAM),
};

// ======================================================================== NERVE: audio-rate LFOs, and B on the beat
static const PresetValue S_RINGOFTEETH[] = {
    PV(hit, 0.5), PV(weight, 0.72), PV(bite, 0.5), PV(dirt, 0.55), PV(cutoff, 1800), PV(res, 0.2), PV(length, 1.5),
    PV(a_wave, SAW), PV(b_wave, PULSE), PV(b_level, 0.6), PV(b_fine, 7),
    PV(fenv_amt, 0.2), PV(drive_kind, TUBE), PV(drive_pos, POST),
    PV(lfo1_target, M_UPLVL), PV(lfo1_sync, NOTE_3), PV(lfo1_shape, L_SINE), PV(lfo1_amt, 0.85),
    PV(lfo2_target, M_CUT), PV(lfo2_sync, N2), PV(lfo2_shape, L_SINE), PV(lfo2_amt, 0.25),
    PV(amp_sustain, 0.9), PV(amp_release, 0.09),
    PV(pd_flinch, 0.6), PV(pd_choke, 0.36), PV(pd_seizure, 0.5),
};
static const PresetValue S_WASPNEST[] = {
    PV(hit, 0.4), PV(weight, 0.7), PV(bite, 0.55), PV(dirt, 0.5), PV(cutoff, 900), PV(res, 0.6), PV(length, 1.5),
    PV(a_wave, SAW), PV(b_wave, SAW), PV(b_level, 0.7), PV(b_fine, 10), PV(uni_voices, 3), PV(uni_detune, 0.25),
    PV(filt_type, SCREAM), PV(fenv_amt, 0.25), PV(fenv_decay, 0.5), PV(drive_kind, CLIP), PV(drive_pos, POST),
    PV(lfo1_target, M_CUT), PV(lfo1_range, R_MID), PV(lfo1_rate, 1.6), PV(lfo1_shape, L_SINE), PV(lfo1_amt, 0.4),
    PV(amp_sustain, 0.9), PV(amp_release, 0.08),
    PV(pd_tremor, 0.6), PV(pd_dissociate, 0.5), PV(pd_blackout, 0.4),
};
static const PresetValue S_LIVEWIRE[] = {
    PV(hit, 0.55), PV(weight, 0.72), PV(bite, 0.45), PV(dirt, 0.6), PV(cutoff, 1400), PV(res, 0.3), PV(length, 0.8),
    PV(a_wave, SAW), PV(b_wave, FOLDW), PV(b_shape, 0.2), PV(b_level, 0.5),
    PV(fenv_amt, 0.35), PV(fenv_decay, 0.3), PV(fenv_sustain, 0.3), PV(drive_kind, CLIP), PV(drive_pos, POST),
    PV(lfo1_target, M_PITCH), PV(lfo1_sync, NOTE_2), PV(lfo1_shape, L_DOWN), PV(lfo1_amt, 0.5),
    PV(menv_target, M_DIRT), PV(menv_amt, 0.3),
    PV(amp_sustain, 0.8), PV(amp_release, 0.08),
    PV(pd_flinch, 0.7), PV(pd_throat, 0.6), PV(pd_seizure, 0.5),
};
static const PresetValue S_SHRAPNEL[] = {
    PV(hit, 0.6), PV(weight, 0.72), PV(bite, 0.6), PV(dirt, 0.55), PV(cutoff, 2400), PV(res, 0.25), PV(length, 0.5),
    PV(a_wave, PULSE), PV(a_shape, 0.2), PV(b_wave, SAW), PV(b_level, 0.6), PV(b_pitch, 12),
    PV(fenv_amt, 0.3), PV(fenv_decay, 0.2), PV(fenv_sustain, 0.3), PV(drive_kind, FOLD), PV(drive_pos, POST),
    PV(lfo1_target, M_DIRT), PV(lfo1_range, R_HIGH), PV(lfo1_rate, 0.6), PV(lfo1_shape, L_RANDOM), PV(lfo1_amt, 0.5),
    PV(lfo2_target, M_ASH), PV(lfo2_range, R_LOW), PV(lfo2_rate, 3.0), PV(lfo2_shape, L_TRI), PV(lfo2_amt, 0.5),
    PV(amp_sustain, 0.7), PV(amp_release, 0.07),
    PV(pd_choke, 0.36), PV(pd_intrusive, 0.6), PV(pd_blackout, 0.5),
};
static const PresetValue S_DEATHRATTLE[] = {
    PV(hit, 0.35), PV(weight, 0.78), PV(bite, 0.4), PV(dirt, 0.65), PV(cutoff, 700), PV(res, 0.45), PV(length, 2.0), PV(menace, 0.2),
    PV(a_wave, SAW), PV(b_wave, PULSE), PV(b_shape, 0.3), PV(b_level, 0.7), PV(b_pitch, -12),
    PV(fenv_amt, 0.15), PV(drive_kind, AMP), PV(drive_pos, POST),
    PV(lfo1_target, M_CUT), PV(lfo1_range, R_LOW), PV(lfo1_rate, 0.25), PV(lfo1_shape, L_SQUARE), PV(lfo1_amt, 0.35),
    PV(lfo2_target, M_UPLVL), PV(lfo2_sync, NOTE_HALF), PV(lfo2_shape, L_UP), PV(lfo2_amt, 0.5),
    PV(amp_sustain, 1), PV(amp_release, 0.12),
    PV(pd_tremor, 0.7), PV(pd_choke, 0.36), PV(pd_tunnel, 0.2408),
};
static const PresetValue S_METRONOME[] = {
    PV(hit, 0.3), PV(weight, 0.75), PV(bite, 0.5), PV(dirt, 0.6), PV(cutoff, 520), PV(res, 0.86), PV(length, 2.0),
    PV(a_wave, SAW), PV(a_level, 0.3), PV(b_wave, SAW), PV(b_level, 1.0), PV(b_beat, B_16), PV(b_shape, 0.15),
    PV(fenv_amt, 0.15), PV(keyfollow, 1), PV(drive_kind, TUBE), PV(drive_pos, POST), PV(drive_fb, 0.5), PV(fb_tone, 0.25),
    PV(lfo1_target, M_OFF), PV(amp_sustain, 1), PV(amp_release, 0.15),
    PV(pd_flinch, 0.4), PV(pd_seizure, 0.6), PV(pd_throat, 0.5),
};
static const PresetValue S_GEIGER[] = {
    PV(hit, 0.3), PV(weight, 0.72), PV(bite, 0.5), PV(dirt, 0.5), PV(cutoff, 110), PV(res, 0.92), PV(length, 2.0),
    PV(a_wave, PULSE), PV(a_level, 0.15), PV(b_wave, PULSE), PV(b_level, 1.0), PV(b_beat, B_8T), PV(b_shape, 0.05),
    PV(filt_type, COMB), PV(fenv_amt, 0), PV(keyfollow, 1), PV(drive_kind, RECT), PV(drive_pos, POST),
    PV(lfo1_target, M_OFF), PV(amp_sustain, 1), PV(amp_release, 0.25),
    PV(pd_intrusive, 0.6), PV(pd_dissociate, 0.5), PV(pd_blackout, 0.4),
};
static const PresetValue S_FLATLINE[] = {
    PV(hit, 0.2), PV(weight, 0.8), PV(bite, 0.55), PV(dirt, 0.7), PV(cutoff, 1500), PV(res, 0.8856), PV(length, 2.0),
    PV(a_wave, SAW), PV(a_level, 0.5), PV(b_wave, SAW), PV(b_level, 1.0), PV(b_beat, B_8), PV(b_pitch, 3), PV(b_shape, 0.3),
    PV(filt_type, THROAT), PV(fenv_amt, 0), PV(keyfollow, 0), PV(drive_kind, AMP), PV(drive_pos, POST), PV(drive_fb, 0.55), PV(fb_tone, 0.3),
    PV(lfo1_target, M_CUT), PV(lfo1_sync, BAR1), PV(lfo1_shape, L_TRI), PV(lfo1_amt, 0.4),
    PV(amp_sustain, 1), PV(amp_release, 0.15),
    PV(pd_tremor, 0.6), PV(pd_seizure, 0.6), PV(pd_choke, 0.25),
};

#include "PresetTrims.inc"

#define SOUND(name, group, about, list) { name, group, about, list, COUNT (list), 0.f }

static const Preset PRESETS[] = {
    SOUND ("KNUCKLE",        "HARD",  "The default: a hard, snapping bass with a tube growl behind it.", S_KNUCKLE),
    SOUND ("RIVET",          "HARD",  "Short, square and exact: sixteenth-note body-music bass.", S_RIVET),
    SOUND ("PISTON",         "HARD",  "A folded sine punched through a rectifier; thuds like machinery.", S_PISTON),
    SOUND ("HAMMERFALL",     "HARD",  "Half kick, half bass: a huge pitch snap over a clean core.", S_HAMMERFALL),
    SOUND ("COLD STEEL",     "HARD",  "Thin pulses through the screaming filter, clipped flat.", S_COLDSTEEL),
    SOUND ("GRINDHOUSE",     "HARD",  "Sustained saws into the amp stack, with a tuned howl.", S_GRINDHOUSE),
    SOUND ("JACKBOOT",       "HARD",  "A square core and octave pulses: marching, blunt.", S_JACKBOOT),
    SOUND ("WIRE",           "HARD",  "One saw, a ringing ladder and a clipper after it; slides when notes overlap.", S_WIRE),
    SOUND ("OVERPRESSURE",   "HARD",  "A folded pulse that pumps on every eighth and builds through the bar.", S_OVERPRESSURE),
    SOUND ("BULKHEAD",       "HARD",  "A metallic crack on the front, a short amp-driven body behind it.", S_BULKHEAD),

    SOUND ("THROAT SINGER",  "GROWL", "The vowel filter swept every quarter note, through the amp stack.", S_THROATSINGER),
    SOUND ("YOI",            "GROWL", "The vowel falls on each note: the classic talking bass.", S_YOI),
    SOUND ("MAW",            "GROWL", "Phase-modulated growl that opens and shuts in triplets.", S_MAW),
    SOUND ("GNASH",          "GROWL", "Five detuned saws wobbling under a resonant ladder, rectified.", S_GNASH),
    SOUND ("CHAINSAW",       "GROWL", "Hard sync swept upward every beat.", S_CHAINSAW),
    SOUND ("BILE",           "GROWL", "A comb filter moving under the note: hollow and sick.", S_BILE),
    SOUND ("LARYNX",         "GROWL", "A vowel oscillator whose formant moves, with feedback that talks back.", S_LARYNX),
    SOUND ("TEETH",          "GROWL", "The screaming filter jumping at random every sixteenth, crushed.", S_TEETH),
    SOUND ("FERAL",          "GROWL", "Mostly feedback: the drive howls and its pitch is swept.", S_FERAL),
    SOUND ("SPITE",          "GROWL", "Ring-modulated fold and vowel, spat out by the envelope.", S_SPITE),

    SOUND ("UNDERTOW",       "REESE", "The classic: detuned saws rolling over a clean sub.", S_UNDERTOW),
    SOUND ("BLACK ICE",      "REESE", "A wide reese through the screaming filter, slowly turning.", S_BLACKICE),
    SOUND ("SWARM",          "REESE", "Seven voices wide, two octaves, through the amp stack.", S_SWARM),
    SOUND ("HORNET",         "REESE", "A reese whose folding drive swells every half bar.", S_HORNET),
    SOUND ("TAR PIT",        "REESE", "Dark detuned pulses with a minor second grinding underneath.", S_TARPIT),
    SOUND ("RIPTIDE",        "REESE", "A reese with tuned feedback drifting through it.", S_RIPTIDE),

    SOUND ("DEAD WEIGHT",    "SUB",   "A long, snapping sub with a little grit on top; glides when notes overlap.", S_DEADWEIGHT),
    SOUND ("BLUNT",          "SUB",   "A triangle core with a short clipped pulse: plain and heavy.", S_BLUNT),
    SOUND ("LOW BLOW",       "SUB",   "A sub hit that arrives distorted and leaves clean.", S_LOWBLOW),
    SOUND ("FLOOR",          "SUB",   "A square core an octave under the played note.", S_FLOOR),
    SOUND ("PRESSURE DROP",  "SUB",   "The pitch dives for a fifth of a second onto a long sub.", S_PRESSUREDROP),
    SOUND ("SEISMIC",        "SUB",   "A sustained sub with the amp stack shuddering above it.", S_SEISMIC),

    SOUND ("MONOLITH",       "METAL", "Doom: everything into two amp stages, held.", S_MONOLITH),
    SOUND ("RUST",           "METAL", "A comb tuned to the note with a metal cluster on top.", S_RUST),
    SOUND ("ANVIL",          "METAL", "Struck: a ring-modulated crack into a ringing comb.", S_ANVIL),
    SOUND ("DOWNTUNED",      "METAL", "Palm-muted: a short, bright chug through the amp stack.", S_DOWNTUNED),
    SOUND ("CHAINS",         "METAL", "Ring modulation a fifth up: clanging, not quite in tune.", S_CHAINS),
    SOUND ("SLUDGE",         "METAL", "Slow, rectified twice, with low feedback and a tritone inside.", S_SLUDGE),

    SOUND ("VERDICT",        "DREAD", "A slow brass-like swell of five voices over a sub.", S_VERDICT),
    SOUND ("SURVEILLANCE",   "DREAD", "A crushed vowel gated in sixteenths while the vowel drifts.", S_SURVEILLANCE),
    SOUND ("HOLLOW CITY",    "DREAD", "A slow choir of formants with a tritone under it.", S_HOLLOWCITY),
    SOUND ("SIREN BELOW",    "DREAD", "The filter sings above the note and the pitch sways under it.", S_SIRENBELOW),
    SOUND ("DEEP STATE",     "DREAD", "A sub drone with full MENACE and a low howl of feedback.", S_DEEPSTATE),
    SOUND ("TERMINAL",       "DREAD", "Digital: crushed pulses, noise, random steps.", S_TERMINAL),
    SOUND ("AFTERMATH",      "DREAD", "A slow fold that never sits still.", S_AFTERMATH),
    SOUND ("CURFEW",         "DREAD", "A struck low note that closes slowly: the drop in a trailer.", S_CURFEW),

    SOUND ("HEART RATE",     "PANIC", "TREMOR on: a heartbeat that speeds up while you hold. ATTACK takes it all the way.", S_HEARTRATE),
    SOUND ("SHORT OF BREATH","PANIC", "CHOKE on: the amp gasps when the sound is loud.", S_SHORTOFBREATH),
    SOUND ("CLENCH",         "PANIC", "THROAT on: each note closes like a jaw.", S_CLENCH),
    SOUND ("OUT OF BODY",    "PANIC", "DISSOCIATE on: the reese floats off its own bass.", S_OUTOFBODY),
    SOUND ("INTRUSION",      "PANIC", "INTRUSIVE THOUGHT on: earlier notes cut in on a short riff bass.", S_INTRUSION),
    SOUND ("TUNNEL VISION",  "PANIC", "TUNNEL on: a wide sound that narrows until the next note.", S_TUNNELVISION),
    SOUND ("FIT",            "PANIC", "SEIZURE and FLINCH on: stutters and jerks.", S_FIT),
    SOUND ("LIGHTS OUT",     "PANIC", "BLACKOUT on: dropouts and tape stops.", S_LIGHTSOUT),
    SOUND ("FULL ATTACK",    "PANIC", "Almost calm until ATTACK is held; then all nine arrive over half a second.", S_FULLATTACK),

    SOUND ("RING OF TEETH",  "NERVE", "LFO 1 at three times the note chops the upper sound: ring modulation that stays in tune.", S_RINGOFTEETH),
    SOUND ("WASP NEST",      "NERVE", "The screaming filter shaken about 900 times a second.", S_WASPNEST),
    SOUND ("LIVE WIRE",      "NERVE", "The pitch of A and B bent by a ramp at twice the note: hard, in-tune FM over a clean core.", S_LIVEWIRE),
    SOUND ("SHRAPNEL",       "NERVE", "The fold drive jerked at random several thousand times a second, and A's shape at 150.", S_SHRAPNEL),
    SOUND ("DEATH RATTLE",   "NERVE", "A square LFO near 30 Hz slams the filter open and shut: a rattle, not a wobble.", S_DEATHRATTLE),
    SOUND ("METRONOME",      "NERVE", "B clicks on every sixteenth into a ringing ladder tuned by the key: the riff decides what rings.", S_METRONOME),
    SOUND ("GEIGER",         "NERVE", "B ticks in triplets, up and down, into a comb tuned to the note.", S_GEIGER),
    SOUND ("FLATLINE",       "NERVE", "B fires four clicks an eighth into a vowel and a howling amp; bend it up and the clicks become a tone.", S_FLATLINE),
};

int numPresets () { return COUNT (PRESETS); }

const Preset& preset (int i)
{
    static Preset out[COUNT (PRESETS)];
    static bool made = false;
    if (! made) {
        for (int k = 0; k < COUNT (PRESETS); ++k) {
            out[k] = PRESETS[k];
            out[k].trimDb = (COUNT (PRESET_TRIMS) == COUNT (PRESETS)) ? PRESET_TRIMS[k] : 0.f;
        }
        made = true;
    }
    if (i < 0 || i >= COUNT (PRESETS)) i = 0;
    return out[i];
}

} // namespace an
