#pragma once
#include <stdint.h>

// Ana unite -> rozet kablosuz paketi.
// DIKKAT: Bu dosya iki projede de (firin-guvenlik, firin-rozet) AYNI olmali.
const uint32_t ROZET_IMZA = 0x46524E31;   // baska cihazlarin paketlerini ayirmak icin

struct __attribute__((packed)) RozetPaket {
  uint32_t imza;      // her zaman ROZET_IMZA
  uint8_t  seviye;    // 0 Normal, 1 Dikkat, 2 Tehlike, 3 Acil
  uint32_t sayac;     // her pakette bir artar
};