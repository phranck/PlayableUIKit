/**
 * @file lamps.c
 * @brief Hands what a host says about a lamp on to the lamp itself.
 */
#include "lamps.h"

void compound_add_lamp(ui_gathering *gathering, uint32_t number, const compound_lamp *lamp, float strength,
                       compound_lamp_place place) {
    const control_lamp state = {.metal = place.metal,
                                .width = place.size,
                                .height = place.size,
                                .color = lamp->color,
                                .strength = strength,
                                .bed = place.bed,
                                .blinks = lamp->blinks,
                                .calm = lamp->calm,
                                .still = lamp->still};
    ui_members_add(gathering, number, control_lamp_kind(), &state, place.left - CONTROL_LAMP_ROOM,
                   place.middle - place.size / 2.0F - CONTROL_LAMP_ROOM);
}
