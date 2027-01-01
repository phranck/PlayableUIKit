/**
 * @file ring.h
 * @brief Measures of the ring that shows which control the keyboard operates.
 *
 * The controls of the kit show it as a part of their own. A host needs these measures for what it draws itself, so that every
 * ring looks the same. Its color is that of the print, control_print_color().
 */
#ifndef CONTROLS_RING_H
#define CONTROLS_RING_H

/** @brief Points a ring reaches beyond the area of its control. */
#define CONTROL_RING_ROOM 6.0F
/** @brief Width of the ring in points. */
#define CONTROL_RING_WIDTH 2.0F
/** @brief Radius of the corners of an area that has no shape of its own, in points. */
#define CONTROL_RING_AREA_CORNER 5.0F

#endif
