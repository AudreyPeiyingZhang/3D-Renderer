#ifndef LIGHT_H
#define LIGHT_H

#include"vector.h"
#include<stdint.h>

typedef struct {

	vec3_t direction; //global light, dont need a postion

} light_t;

extern light_t light; //define in c

uint32_t light_apply_intensity(uint32_t original_color, float percentage_factor);





#endif // !LIGHT_H

