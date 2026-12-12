# Copyright (c) 2026 Conte Audio Lab
"""Bank D: AMBIENT. Ambient and new age music: slowly evolving pads and long drones, glassy bells in long echoes,
breathy choirs, soft keys and gentle arpeggios, wind, water and space."""
from __future__ import annotations

from preset_kit import (
    BELL,
    BRASS,
    CHOIR,
    CHORUS,
    EPIANO,
    NARROW,
    ORGAN,
    OSC2_OFF,
    PIANO,
    PULSE,
    REED,
    SAW,
    SINE,
    SQUARE,
    STRINGS,
    SYNC,
    P,
)

TITLE = "AMBIENT"

BANK = [

    # 11..18: the ambient palette
    # 11 the opener: strings and a choir rising very slowly, the filter breathing with the MG, a long modulated echo
    P("ETERNAL DAWN", o1=(1, STRINGS, 31), o2=(1, CHOIR, 26, 0, 4), vcf=(26, 8, 2, 0, 20),
      fe=(24, 28, 24, 30, 18, 25, 0), ae=(20, 31, 31, 31, 31, 26, 0), mg=(0, 4, 0, 0, 8),
      dl=(7, 11, 10, 3, 10, 10), at=(0, 2, 0)),
    # bells with a sine a twelfth above, ringing into a vaulted echo
    P("GLASS CATHEDRAL", o1=(1, BELL, 31), o2=(2, SINE, 18, 4, 2), vcf=(50, 0, 2, 0, 4),
      fe=(0, 24, 10, 26, 4, 24, 2), ae=(0, 27, 16, 28, 0, 26, 3), dl=(7, 14, 12, 3, 6, 11)),
    # a hiss of wind through a resonant filter the MG sweeps, over a low sine and a faint choir
    P("SOLAR WIND", o1=(0, SINE, 20), o2=(1, CHOIR, 14, 4, 3), noise=22, vcf=(30, 18, 1, 0, 14),
      fe=(22, 28, 24, 30, 20, 26, 0), ae=(20, 31, 31, 31, 31, 26, 0), mg=(0, 3, 0, 0, 14),
      dl=(7, 12, 10, 2, 10, 9)),
    # a choir an octave doubled, a breath of noise, a delayed vibrato
    P("ANGEL BREATH", o1=(1, CHOIR, 31), o2=(2, CHOIR, 18, 0, 3), noise=6, vcf=(40, 2, 2, 0, 6),
      fe=(18, 26, 24, 28, 22, 24, 0), ae=(18, 31, 31, 31, 31, 25, 0), mg=(0, 19, 20, 2, 0),
      dl=(7, 13, 10, 3, 8, 10)),
    # a saw and strings a fifth apart, the filter swelling and ebbing like a tide
    P("TIDAL DRIFT", o1=(1, SAW, 31), o2=(1, STRINGS, 24, 4, 4), vcf=(22, 10, 2, 0, 16),
      fe=(26, 28, 26, 30, 20, 26, 0), ae=(20, 31, 31, 31, 31, 26, 0), mg=(0, 2, 0, 0, 12),
      dl=(7, 9, 9, 3, 10, 9)),
    # a soft tine piano with a touch of bell, far away in the echo
    P("MOONLIT KEYS", o1=(1, EPIANO, 31), o2=(2, BELL, 8, 0, 2), vcf=(44, 0, 2, 0, 6),
      fe=(0, 22, 12, 24, 2, 20, 3), ae=(0, 26, 16, 27, 0, 24, 5), dl=(7, 10, 10, 4, 8, 10)),
    # high bell drops cascading through a dense echo
    P("FALLING STARS", o1=(2, BELL, 31), o2=(2, SINE, 16, 0, 1), vcf=(52, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 18, 0), ae=(0, 22, 10, 24, 0, 24, 4), dl=(7, 4, 13, 0, 0, 11)),
    # a low choir and a sine, a chant that never ends
    P("DEEP OM", o1=(0, CHOIR, 31), o2=(0, SINE, 24, 0, 2), vcf=(26, 6, 1, 0, 10),
      fe=(22, 28, 24, 30, 22, 26, 0), ae=(22, 31, 31, 31, 31, 27, 0), mg=(0, 2, 0, 0, 6),
      dl=(7, 15, 10, 2, 8, 9)),

    # 21..28: evolving pads
    # a dark resonant pad that opens over many seconds
    P("SLOW BLOOM", o1=(1, SAW, 31), o2=(1, PULSE, 26, 0, 3), vcf=(14, 12, 2, 0, 28),
      fe=(28, 30, 26, 30, 24, 26, 0), ae=(18, 31, 31, 31, 31, 25, 0), mg=(0, 3, 0, 0, 4), dl=CHORUS),
    P("NEBULA PAD", o1=(1, STRINGS, 31), o2=(2, BELL, 16, 4, 4), vcf=(34, 6, 2, 0, 10),
      fe=(20, 28, 24, 30, 20, 24, 0), ae=(20, 31, 31, 31, 31, 25, 0), mg=(0, 4, 0, 0, 8),
      dl=(7, 12, 10, 3, 8, 9)),
    P("SILVER MIST", o1=(1, PULSE, 31), o2=(2, STRINGS, 22, 0, 4), noise=4, vcf=(38, 4, 2, 0, 8),
      fe=(18, 26, 24, 28, 22, 24, 0), ae=(19, 31, 31, 31, 31, 24, 0), dl=CHORUS),
    # strings and a saw, the filter rising again and again on a slow ramp
    P("DRIFTING CLOUDS", o1=(1, STRINGS, 31), o2=(1, SAW, 26, 0, 5), vcf=(28, 6, 2, 0, 14),
      fe=(24, 28, 24, 30, 20, 25, 0), ae=(22, 31, 31, 31, 31, 26, 0), mg=(1, 2, 0, 0, 10), dl=CHORUS),
    P("BREATHING PAD", o1=(1, CHOIR, 31), o2=(1, SAW, 22, 0, 3), vcf=(28, 10, 2, 0, 8),
      fe=(16, 26, 24, 28, 20, 22, 0), ae=(16, 31, 31, 31, 31, 24, 0), mg=(0, 6, 0, 0, 12),
      dl=(7, 8, 8, 3, 8, 8)),
    P("LUNAR TIDE", o1=(0, SAW, 31), o2=(1, STRINGS, 24, 0, 4), vcf=(20, 12, 2, 0, 16),
      fe=(26, 28, 26, 30, 22, 26, 0), ae=(20, 31, 31, 31, 31, 26, 0), mg=(0, 1, 0, 0, 14),
      dl=(7, 14, 10, 2, 10, 9)),
    # strings with a sine a major third up, warm and bright like early light
    P("MORNING HAZE", o1=(1, STRINGS, 31), o2=(2, SINE, 20, 2, 3), vcf=(36, 2, 2, 0, 8),
      fe=(20, 26, 24, 28, 22, 24, 0), ae=(20, 31, 31, 31, 31, 24, 0), dl=CHORUS, at=(0, 1, 1)),
    # a bell blurred by a slow attack into strings, shimmering in the echo
    P("SEA OF GLASS", o1=(1, BELL, 31), o2=(1, STRINGS, 26, 0, 4), vcf=(38, 4, 2, 0, 10),
      fe=(14, 26, 22, 28, 20, 24, 0), ae=(12, 31, 31, 31, 31, 25, 1), mg=(0, 5, 0, 0, 6),
      dl=(7, 10, 10, 4, 10, 10)),

    # 31..38: drones and low beds
    P("SUB OCEAN", o1=(0, SINE, 31), o2=(0, SAW, 18, 0, 3), noise=4, vcf=(18, 8, 1, 0, 10),
      fe=(22, 28, 24, 30, 20, 26, 0), ae=(20, 31, 31, 31, 31, 26, 0), mg=(0, 2, 0, 0, 8),
      dl=(7, 12, 8, 2, 8, 8)),
    # an organ and a choir a fifth up, a temple's endless hum
    P("TEMPLE DRONE", o1=(0, ORGAN, 31), o2=(0, CHOIR, 26, 4, 3), vcf=(30, 4, 1, 0, 8),
      fe=(20, 28, 24, 30, 22, 26, 0), ae=(20, 31, 31, 31, 31, 27, 0), mg=(0, 3, 0, 0, 4),
      dl=(7, 15, 11, 2, 8, 9)),
    P("FIFTHS DRONE", o1=(0, SAW, 31), o2=(1, SAW, 24, 4, 5), vcf=(22, 10, 1, 0, 12),
      fe=(24, 28, 26, 30, 22, 26, 0), ae=(22, 31, 31, 31, 31, 26, 0), mg=(0, 2, 0, 0, 10), dl=CHORUS),
    # all eight voices on one low note, a thick rumbling hum
    P("EARTH HUM", o1=(0, SAW, 15), o2=(0, SQUARE, 14, 0, 6), assign=2, vcf=(16, 10, 1, 0, 12),
      fe=(22, 28, 24, 30, 20, 26, 0), ae=(18, 31, 31, 31, 31, 26, 0), mg=(0, 3, 0, 0, 8),
      dl=(7, 12, 8, 2, 8, 8)),
    P("ABYSS", o1=(0, STRINGS, 28), o2=(0, BELL, 16, 0, 6), vcf=(20, 14, 1, 0, 10),
      fe=(24, 28, 24, 30, 20, 26, 0), ae=(22, 31, 31, 31, 31, 27, 0), mg=(2, 1, 0, 0, 10),
      dl=(7, 15, 12, 2, 10, 9)),
    P("SLOW MAGMA", o1=(0, BRASS, 27), o2=(0, SAW, 20, 0, 4), vcf=(14, 16, 1, 0, 18),
      fe=(26, 30, 26, 30, 22, 26, 0), ae=(20, 31, 31, 31, 31, 26, 0), mg=(0, 1, 0, 0, 12),
      dl=(7, 10, 8, 2, 8, 8)),
    P("DUSK BED", o1=(0, PULSE, 31), o2=(1, STRINGS, 22, 0, 4), vcf=(26, 4, 2, 0, 8),
      fe=(18, 26, 24, 28, 22, 24, 0), ae=(18, 31, 31, 31, 31, 24, 0), dl=CHORUS),
    # reeds a fourth apart, echoing off canyon walls
    P("DEEP CANYON", o1=(0, REED, 31), o2=(1, REED, 20, 3, 4), vcf=(24, 6, 1, 0, 10),
      fe=(20, 28, 24, 30, 22, 26, 0), ae=(20, 31, 31, 31, 31, 26, 0), mg=(0, 4, 0, 1, 6),
      dl=(7, 15, 12, 2, 6, 10)),

    # 41..48: bells, chimes and glass
    # high bells a third apart, drifting out of tune, in a long echo
    P("WIND CHIMES", o1=(2, BELL, 31), o2=(2, BELL, 18, 2, 5), vcf=(54, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 18, 0), ae=(0, 22, 10, 24, 0, 22, 5), mg=(0, 8, 0, 1, 0),
      dl=(7, 13, 12, 3, 8, 11)),
    P("TEMPLE BELL", o1=(1, BELL, 31), o2=(0, SINE, 20, 0, 2), vcf=(46, 0, 2, 0, 6),
      fe=(0, 26, 12, 28, 4, 24, 2), ae=(0, 28, 18, 29, 0, 26, 3), dl=(7, 15, 10, 2, 6, 10)),
    # a rubbed glass rim: soft attack, a bell partial over a sine, a late vibrato
    P("GLASS HARP", o1=(1, SINE, 31), o2=(2, BELL, 14, 0, 2), vcf=(44, 0, 2, 0, 6),
      fe=(8, 24, 20, 26, 16, 22, 0), ae=(10, 26, 22, 28, 10, 24, 2), mg=(0, 18, 10, 1, 0),
      dl=(7, 10, 10, 3, 8, 10)),
    P("ICE CRYSTALS", o1=(2, BELL, 31), o2=(2, SYNC, 12, 4, 3), vcf=(50, 4, 2, 0, 6),
      fe=(0, 20, 8, 22, 0, 20, 3), ae=(0, 20, 8, 22, 0, 22, 5), dl=(7, 3, 13, 0, 0, 11)),
    # a sine and a far-detuned bell beating slowly, the bowl's long wavering ring
    P("SINGING BOWL", o1=(1, SINE, 31), o2=(1, BELL, 20, 0, 6), vcf=(44, 0, 2, 0, 4),
      fe=(0, 28, 20, 30, 10, 26, 0), ae=(4, 29, 22, 30, 0, 26, 2), mg=(0, 8, 0, 2, 0),
      dl=(7, 14, 10, 2, 8, 9)),
    P("CELESTA", o1=(2, SINE, 31), o2=(2, BELL, 14, 0, 1), vcf=(52, 0, 3, 0, 4),
      fe=(0, 18, 8, 20, 0, 16, 3), ae=(0, 22, 10, 24, 0, 20, 5), dl=(7, 8, 8, 0, 0, 8)),
    P("DISTANT BELLS", o1=(1, BELL, 28), o2=(1, BELL, 20, 3, 4), vcf=(36, 2, 2, 0, 4),
      fe=(0, 24, 12, 26, 4, 24, 2), ae=(2, 27, 16, 28, 0, 26, 2), dl=(7, 15, 13, 2, 6, 11)),
    P("CHIME CASCADE", o1=(2, BELL, 31), o2=(1, SINE, 18, 4, 2), vcf=(50, 0, 2, 0, 2),
      fe=(0, 31, 31, 31, 31, 18, 0), ae=(0, 24, 12, 26, 0, 24, 4), dl=(7, 0, 14, 0, 0, 10)),

    # 51..58: choirs and breaths
    P("AIR CHOIR", o1=(1, CHOIR, 31), o2=(1, CHOIR, 24, 0, 4), noise=8, vcf=(38, 2, 2, 0, 6),
      fe=(16, 26, 24, 28, 22, 22, 0), ae=(16, 31, 31, 31, 31, 23, 0), mg=(0, 19, 18, 2, 0), dl=CHORUS),
    # low voices in a stone hall
    P("MONK CHANT", o1=(0, CHOIR, 31), o2=(1, CHOIR, 20, 0, 2), vcf=(26, 8, 1, 0, 10),
      fe=(14, 24, 22, 26, 20, 20, 0), ae=(14, 31, 31, 31, 31, 22, 0), mg=(0, 18, 20, 1, 0),
      dl=(7, 14, 10, 2, 6, 9)),
    P("ETHER VOICES", o1=(1, CHOIR, 31), o2=(2, SINE, 18, 4, 3), vcf=(40, 4, 2, 0, 8),
      fe=(20, 28, 24, 30, 22, 25, 0), ae=(20, 31, 31, 31, 31, 25, 0), mg=(0, 4, 0, 0, 6),
      dl=(7, 12, 10, 3, 10, 10)),
    # more breath than voice: noise through a gently resonant filter over a sine and a choir
    P("BREATH PAD", o1=(1, SINE, 24), o2=(1, CHOIR, 20, 0, 3), noise=16, vcf=(34, 10, 2, 0, 8),
      fe=(18, 26, 24, 28, 22, 24, 0), ae=(18, 31, 31, 31, 31, 24, 0), dl=CHORUS),
    P("CHOIR OF LIGHT", o1=(2, CHOIR, 31), o2=(1, STRINGS, 22, 0, 4), vcf=(42, 2, 2, 0, 6),
      fe=(18, 26, 24, 28, 22, 24, 0), ae=(18, 31, 31, 31, 31, 25, 0), dl=(7, 11, 10, 3, 8, 10)),
    # noise alone through a sharp filter that follows the keys: a pitched, whispered voice
    P("WHISPER", o1=(1, SINE, 8), o2=OSC2_OFF, noise=31, vcf=(50, 20, 3, 0, 6),
      fe=(10, 24, 22, 26, 20, 20, 0), ae=(10, 31, 31, 31, 31, 20, 0), mg=(0, 5, 0, 0, 6),
      dl=(7, 10, 8, 2, 8, 8)),
    P("SOFT AAH", o1=(1, CHOIR, 31), o2=(1, SINE, 14, 0, 2), vcf=(36, 0, 2, 0, 4),
      fe=(0, 31, 31, 31, 31, 18, 0), ae=(12, 31, 31, 31, 31, 20, 1), mg=(0, 19, 16, 2, 0), dl=CHORUS),
    P("CATHEDRAL AIR", o1=(1, CHOIR, 31), o2=(0, CHOIR, 22, 4, 4), noise=4, vcf=(34, 4, 2, 0, 6),
      fe=(18, 26, 24, 28, 22, 24, 0), ae=(18, 31, 31, 31, 31, 25, 0), mg=(0, 3, 0, 0, 6),
      dl=(7, 15, 11, 2, 8, 10)),

    # 61..68: soft leads and flutes
    # a breathy flute that rises into each note, vibrato from the keys' pressure
    P("BAMBOO FLUTE", o1=(1, SINE, 31), o2=(2, SQUARE, 6, 0, 1), noise=8, ab=(1, 0, 6, 4),
      vcf=(40, 0, 3, 0, 8), fe=(6, 20, 20, 22, 18, 12, 2), ae=(8, 31, 31, 31, 31, 14, 2),
      mg=(0, 20, 22, 2, 0), dl=(7, 10, 8, 0, 0, 8), at=(2, 1, 0)),
    # the end-blown bamboo: much breath, a scoop into the note, a slow deep vibrato
    P("SHAKUHACHI", o1=(1, SINE, 31), o2=(1, REED, 8, 0, 2), noise=12, ab=(3, 0, 10, 8),
      vcf=(36, 2, 3, 0, 10), fe=(10, 22, 20, 24, 16, 14, 2), ae=(10, 31, 31, 31, 31, 16, 2),
      mg=(0, 19, 24, 3, 0), dl=(7, 13, 9, 2, 6, 9), at=(2, 1, 0)),
    P("OCARINA", o1=(1, SINE, 31), o2=(2, SINE, 8, 0, 0), noise=3, vcf=(46, 0, 3, 0, 0),
      fe=(0, 31, 31, 31, 31, 10, 0), ae=(4, 31, 31, 31, 31, 12, 2), mg=(0, 21, 18, 2, 0),
      dl=(6, 12, 6, 0, 0, 6), at=(2, 0, 0)),
    # a sine and a soft saw in unison, gliding, a long echo
    P("DREAM LEAD", o1=(1, SINE, 15), o2=(1, SAW, 10, 0, 3), assign=2, porta=8, vcf=(34, 6, 2, 0, 10),
      fe=(4, 20, 20, 22, 16, 16, 2), ae=(4, 31, 31, 31, 31, 18, 1), mg=(0, 20, 20, 2, 0),
      dl=(7, 12, 10, 3, 8, 10), at=(2, 1, 0)),
    P("GLIDE SINE", o1=(2, SINE, 14), o2=(1, SINE, 13, 0, 2), assign=2, porta=14, vcf=(48, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 14, 0), ae=(6, 31, 31, 31, 31, 18, 1), mg=(0, 20, 16, 3, 0),
      dl=(7, 14, 10, 3, 6, 10)),
    P("MIST WHISTLE", o1=(2, SINE, 31), o2=(2, SINE, 10, 0, 3), noise=6, vcf=(50, 4, 3, 0, 0),
      fe=(0, 31, 31, 31, 31, 12, 0), ae=(8, 31, 31, 31, 31, 14, 1), mg=(0, 21, 20, 3, 0),
      dl=(7, 9, 9, 0, 0, 9)),
    P("VOICE LEAD", o1=(1, CHOIR, 15), o2=(1, SINE, 12, 0, 2), assign=2, porta=6, vcf=(38, 4, 2, 0, 8),
      fe=(6, 20, 20, 22, 18, 16, 1), ae=(6, 31, 31, 31, 31, 18, 1), mg=(0, 20, 22, 2, 0),
      dl=(7, 10, 9, 3, 8, 9), at=(2, 1, 0)),
    # a soft horn calling across a valley
    P("DISTANT HORN", o1=(1, BRASS, 31), o2=(1, SINE, 18, 0, 2), vcf=(24, 2, 2, 0, 14),
      fe=(14, 22, 22, 24, 18, 20, 2), ae=(12, 31, 31, 31, 31, 22, 1), mg=(0, 20, 24, 2, 0),
      dl=(7, 15, 10, 2, 6, 10), at=(2, 2, 0)),

    # 71..78: keys and gentle plucks
    P("VELVET KEYS", o1=(1, EPIANO, 31), o2=(1, SINE, 16, 0, 2), vcf=(40, 0, 2, 0, 6),
      fe=(0, 22, 12, 24, 2, 20, 3), ae=(0, 26, 16, 27, 0, 22, 5), dl=CHORUS),
    P("MALLET DREAM", o1=(1, SINE, 31), o2=(2, BELL, 12, 4, 1), vcf=(46, 0, 2, 0, 6),
      fe=(0, 18, 8, 20, 0, 16, 3), ae=(0, 22, 10, 24, 0, 22, 4), dl=(7, 9, 10, 3, 6, 10)),
    # a quick upward blip on each note, water drops repeating in the echo
    P("DEW DROPS", o1=(2, SINE, 31), o2=(2, BELL, 10, 0, 0), ab=(1, 0, 6, 12), vcf=(50, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 14, 0), ae=(0, 14, 4, 16, 0, 16, 4), dl=(7, 6, 11, 0, 0, 10)),
    # a soft resonant pluck for slow arpeggios, echoed a dotted eighth later
    P("GENTLE ARP", o1=(1, PULSE, 31), o2=(2, SINE, 18, 0, 2), vcf=(32, 8, 2, 0, 18),
      fe=(0, 14, 6, 16, 0, 14, 3), ae=(0, 18, 10, 20, 0, 18, 3), dl=(7, 1, 10, 3, 6, 9)),
    P("CELESTIAL HARP", o1=(1, NARROW, 26), o2=(1, SINE, 24, 0, 1), vcf=(40, 2, 3, 0, 14),
      fe=(0, 16, 6, 18, 0, 16, 3), ae=(0, 22, 10, 24, 0, 22, 4), dl=(7, 12, 10, 2, 6, 10)),
    P("PLUCKED LIGHT", o1=(2, SAW, 26), o2=(2, BELL, 20, 4, 2), vcf=(36, 6, 2, 0, 18),
      fe=(0, 14, 6, 16, 0, 14, 3), ae=(0, 18, 8, 20, 0, 18, 4), dl=(7, 4, 11, 3, 6, 10)),
    P("SOFT PIANO", o1=(1, PIANO, 31), o2=(1, SINE, 14, 0, 1), vcf=(34, 0, 3, 0, 14),
      fe=(0, 22, 10, 24, 2, 18, 4), ae=(0, 26, 16, 27, 0, 20, 5), dl=(7, 13, 8, 2, 6, 8)),
    P("GLASS MARIMBA", o1=(1, SINE, 31), o2=(2, SYNC, 10, 0, 1), vcf=(44, 0, 2, 0, 8),
      fe=(0, 14, 6, 16, 0, 12, 3), ae=(0, 18, 8, 20, 0, 18, 4), dl=(7, 8, 9, 3, 6, 9)),

    # 81..88: textures and atmospheres
    # noise alone, the filter rolling in and out like surf
    P("OCEAN WAVES", o1=(1, SINE, 0), o2=OSC2_OFF, noise=31, vcf=(30, 6, 0, 0, 18),
      fe=(24, 28, 24, 30, 16, 26, 0), ae=(22, 31, 31, 31, 31, 27, 0), mg=(0, 2, 0, 0, 16),
      dl=(7, 15, 8, 2, 10, 8)),
    P("DESERT WIND", o1=(1, SINE, 0), o2=OSC2_OFF, noise=31, vcf=(40, 16, 0, 0, 8),
      fe=(20, 28, 24, 30, 20, 26, 0), ae=(20, 31, 31, 31, 31, 26, 0), mg=(1, 3, 0, 0, 14),
      dl=(7, 10, 8, 2, 10, 8)),
    # a bed of rain hiss with drips of bell echoing through it
    P("RAIN FOREST", o1=(2, BELL, 18), o2=(2, SINE, 12, 4, 3), noise=20, vcf=(46, 4, 2, 0, 6),
      fe=(0, 24, 12, 26, 4, 22, 0), ae=(10, 31, 31, 31, 31, 24, 0), mg=(3, 6, 0, 0, 6),
      dl=(7, 5, 12, 3, 8, 10)),
    # high strings and a detuned sync wave a fifth apart, shimmering under a slow resonant sweep
    P("NORTHERN LIGHTS", o1=(2, STRINGS, 26), o2=(1, SYNC, 20, 4, 5), vcf=(34, 14, 2, 0, 12),
      fe=(22, 28, 24, 30, 20, 26, 0), ae=(20, 31, 31, 31, 31, 26, 0), mg=(0, 3, 0, 1, 12),
      dl=(7, 13, 11, 3, 10, 10)),
    P("UNDERWATER", o1=(1, SINE, 26), o2=(1, SAW, 12, 0, 4), noise=6, vcf=(18, 18, 1, 0, 8),
      fe=(16, 26, 24, 28, 20, 24, 0), ae=(16, 31, 31, 31, 31, 24, 0), mg=(0, 7, 0, 2, 14),
      dl=(7, 6, 10, 6, 14, 9)),
    P("STARDUST", o1=(2, BELL, 24), o2=(2, SINE, 14, 2, 6), noise=6, vcf=(52, 6, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 18, 0), ae=(14, 31, 31, 31, 31, 26, 0), mg=(3, 18, 0, 0, 10),
      dl=(7, 2, 13, 4, 10, 11)),
    P("SLOW ORBIT", o1=(1, SINE, 31), o2=(2, SINE, 18, 4, 6), vcf=(40, 8, 2, 0, 4),
      fe=(18, 26, 24, 28, 22, 24, 0), ae=(18, 31, 31, 31, 31, 26, 0), mg=(0, 8, 0, 4, 6),
      dl=(7, 11, 12, 8, 16, 10)),
    # the closing: strings and a choir a fifth up, opening for half a minute into an endless echo
    P("INFINITE SKY", o1=(1, STRINGS, 31), o2=(2, CHOIR, 22, 4, 4), vcf=(32, 6, 2, 0, 16),
      fe=(26, 28, 26, 30, 22, 27, 0), ae=(24, 31, 31, 31, 31, 27, 0), mg=(0, 2, 0, 0, 8),
      dl=(7, 15, 13, 2, 10, 11)),
]
