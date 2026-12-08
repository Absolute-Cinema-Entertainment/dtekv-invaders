#include "score.h"

#include "map.h"

#include <stdint.h>

uint32_t calculate_score() {
  return (2 * seconds_survived) + (10 * tot_kills) + (7 * tot_powerups);
}
