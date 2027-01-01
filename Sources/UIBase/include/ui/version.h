/**
 * @file version.h
 * @brief The version of the kit. `Scripts/check-version.sh` compares it with the tag, so both rise together.
 *
 * Versions follow Semantic Versioning. Below 1.0.0 the middle number rises when a host has to change something, and the last one
 * when it does not.
 */
#ifndef UI_VERSION_H
#define UI_VERSION_H

/** @brief The version of the kit, without the `v` of its tag. */
#define UI_VERSION "0.1.3"

#endif
