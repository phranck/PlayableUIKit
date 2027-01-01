/**
 * @file lamps.h
 * @brief How a compound puts the lamp of its state among its members.
 */
#ifndef LAMPS_H
#define LAMPS_H

#include <compounds/lamp.h>
#include <kit/members.h>

/** @brief Where a lamp lies within a compound. */
typedef struct {
    control_metal metal;  /**< @brief The metal of the compound. */
    control_lamp_bed bed; /**< @brief What the lamp lies in. */
    float size;           /**< @brief Its diameter in points. */
    float left;           /**< @brief Where it begins, without its glow. */
    float middle;         /**< @brief Where its middle lies, downwards. */
} compound_lamp_place;

/**
 * @brief Adds a round lamp.
 * @param gathering the arrangement
 * @param number    number of the member
 * @param lamp      what the host says about it
 * @param strength  how strongly it shines at present, which may differ from what the host says
 * @param place     where it lies
 */
void compound_add_lamp(ui_gathering *gathering, uint32_t number, const compound_lamp *lamp, float strength,
                       compound_lamp_place place);

#endif
