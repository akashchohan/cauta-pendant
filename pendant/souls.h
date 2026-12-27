// Cauta's characters: how each one looks, moves and answers a shake. How it talks and with which voice is told in Cauta (core/souls.py), by `key`.
#pragma once
#include "paint.h"

struct Soul {
  const char *key, *name, *hello, *shaken, *petted, *sits, *wakes; // what it says: when it comes, is shaken, stroked, sits down, and is woken
  Colour above, below, second; // its eyes from above to below, and what the ring mixes in
  float w, h, uneven;          // its eyes; uneven: the left one is larger by so much
  float left, right, slant;    // how far each lid hangs (0 to 1), and how much lower it is at the nose (less than 0: at the outside)
  float smile, wide, tilt;     // its mouth: how round, how far, and how crooked. smile 0: a straight line
  float pace, sway;            // how often it looks somewhere else, and how much it rocks
  bool grins, blushes, glasses;
};
constexpr int FIGURES = 8, ECLIPSE = FIGURES, SOULS = FIGURES + 1; // the last one is no figure but Cauta's own sign (eclipse.h). It speaks as Cauta itself
constexpr Soul ALL_SOULS[SOULS] = {
  {"cauta", "Cauta", "Hey, Cauta here", "Whoa!", "That feels nice", "I'll sit here", "Oh, hello!", 0xDFFFF0, MINT, LIME, 54, 80, 0, 0, 0, 0, 34, 48, 0, 1, 1, false, false, false},
  {"romantic", "Romantic", "Hey you, I'm here", "Hold me", "Don't stop", "I'll wait for you", "I dreamt of you", 0xFFE8EE, 0xFF8DAE, 0xFFC09C, 56, 74, 0, .14f, .14f, -9, 36, 52, 0, .8f, 1.5f, false, true, false},
  {"funny", "Funny", "Hey, me again!", "Wheee!", "Haha, stop it!", "Best seat ever", "I was not asleep!", 0xFFF9D6, 0xFFD34A, 0xFF9F5A, 56, 76, .16f, 0, 0, 0, 30, 0, 0, 1.7f, 2.4f, true, false, false},
  {"strict", "Strict", "I'm here. Begin.", "Stop that", "That is enough", "I'm watching", "I was thinking", 0xF4F9FF, 0x9CC3EA, 0xE8F2FF, 50, 68, 0, .24f, .24f, 13, 0, 24, 0, .6f, .3f, false, false, false},
  {"coach", "Coach", "Hey champ, I'm here!", "Warmed up!", "Yes! Good work!", "Short break!", "Ready! Let's go!", 0xFFEAD2, 0xFF9748, 0xFFD54A, 56, 84, 0, .10f, .10f, 6, 34, 0, 0, 1.4f, 2, true, false, false},
  {"chill", "Chill", "Hey... I'm here", "Easy, easy", "Niiice", "Ahh, my chair", "Morning already?", 0xDDF5FF, 0x58B9E9, 0x8FE3D0, 58, 74, 0, .46f, .46f, 0, 38, 48, 8, .45f, 1.8f, false, false, false},
  {"attitude", "Attitude", "It's me. Lucky you", "Excuse me?", "Fine. Go on", "Call me later", "I need my sleep", 0xF2E6FF, 0xB985F6, 0xFF8FC8, 54, 74, 0, .44f, .12f, 6, 38, 34, 26, .9f, .8f, false, false, false},
  {"wise", "Wise", "Hello, my friend", "Breathe", "Kindness warms", "Let us rest", "Rest is wise", 0xFFF7E2, 0xE6CB90, 0xCFE8D8, 44, 60, 0, .12f, .12f, -4, 34, 38, 0, .5f, .7f, false, false, true},
  {"eclipse", "Eclipse", "Hey, Cauta here", "Whoa!", "That feels nice", "I'll wait here", "Oh, hello!", 0xFFFFFF, 0xC9CCD1, 0x8A8E94, 54, 80, 0, 0, 0, 0, 34, 48, 0, 1, 1, false, false, false},
};
