/* Force-included before every firmware file in the desktop build. */
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
/* Firmware places hot code/data in TCM sections; on desktop they are plain memory. */
#define section(x) unused
