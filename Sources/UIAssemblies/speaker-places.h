/**
 * @file speaker-places.h
 * @brief Places shared by the player and the speakers before their views are updated.
 */
#ifndef ASSEMBLY_SPEAKER_PLACES_H
#define ASSEMBLY_SPEAKER_PLACES_H

#include <assemblies/player.h>

/**
 * @brief Places the column without arranging the player again.
 * @param player the borrowed snapshot
 * @param places the places of this plate
 * @param column receives the places of the speakers, zero throughout when closed
 * @return false for invalid module data or too little room
 */
bool assembly_place_speakers(const assembly_player *player, const assembly_arrangement *places, assembly_column *column);

#endif
