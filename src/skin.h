#pragma once
// Pilih skin: character_skin.h milik sendiri bila ada, kalau tidak skin bawaan
#include "config.h"
#include "gfx.h"
#if __has_include("character_skin.h")
#include "character_skin.h"
#else
#include "skin_default.h"
#endif
