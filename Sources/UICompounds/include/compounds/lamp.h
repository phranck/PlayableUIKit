/**
 * @file lamp.h
 * @brief What a host says about a lamp within a compound. The compound gives it its metal, its size, its bed and its place.
 */
#ifndef COMPOUNDS_LAMP_H
#define COMPOUNDS_LAMP_H

#include <controls/lamp.h>

/** @brief A lamp within a compound. */
typedef struct {
    bool there;     /**< @brief True when there is one. False by default. */
    uint32_t color; /**< @brief Its light as 0xRRGGBB, such as #CONTROL_GREEN_LIGHT. */
    float strength; /**< @brief As ::control_lamp::strength. */
    bool blinks;    /**< @brief As ::control_lamp::blinks. */
    bool calm;      /**< @brief As ::control_lamp::calm. */
    bool still;     /**< @brief As ::control_lamp::still. */
} compound_lamp;

#endif
