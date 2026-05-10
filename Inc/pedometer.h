/**
 * @file pedometer.h
 * @brief Pedometer (step counter) algorithm interface.
 *
 * Provides functions for initializing the step detection algorithm,
 * processing accelerometer samples, and retrieving step count.
 * The algorithm uses acceleration magnitude with low-pass filtering
 * and peak detection with debouncing.
 */

#ifndef PEDOMETER_H
#define PEDOMETER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* ============================================================================
 * Data Structures
 * ============================================================================ */

/** @brief State of the peak detection finite state machine */
typedef enum {
    PEAK_STATE_LOOKING_FOR_RISE = 0,  /**< Waiting for magnitude to rise above threshold */
    PEAK_STATE_LOOKING_FOR_FALL        /**< Waiting for magnitude to fall below threshold (peak confirmed) */
} PeakState_t;

/** @brief Internal state of the pedometer algorithm */
typedef struct {
    uint32_t step_count;          /**< Total number of detected steps */
    uint32_t last_step_tick;      /**< Timestamp of last detected step (ms) */

    /* Low-pass filter state */
    int32_t  filtered_magnitude;  /**< Current filtered acceleration magnitude (milli-g) */
    uint8_t  filter_initialized;  /**< Flag: 1 if filter has been seeded with first sample */

    /* Peak detection state */
    PeakState_t peak_state;       /**< Current state of peak detector FSM */
    int32_t  peak_value;          /**< Maximum magnitude in current peak region */

    /* Configuration (copied from config.h at init for potential runtime changes) */
    int32_t  threshold;           /**< Step detection threshold in milli-g */
    uint32_t debounce_ms;         /**< Minimum time between steps in ms */
    int32_t  filter_alpha;        /**< Low-pass filter coefficient (0-1000) */
} PedometerState_t;

/* ============================================================================
 * Public API
 * ============================================================================ */

/**
 * @brief Initialize the pedometer algorithm.
 *
 * Resets step count and internal filter/detection state.
 * Uses threshold and debounce values from config.h.
 *
 * @param state Pointer to pedometer state structure.
 */
void Pedometer_Init(PedometerState_t *state);

/**
 * @brief Process a single accelerometer sample.
 *
 * Computes acceleration magnitude, applies low-pass filter,
 * and runs peak detection with debouncing for step counting.
 *
 * @param state Pointer to pedometer state structure.
 * @param x     X-axis acceleration in milli-g.
 * @param y     Y-axis acceleration in milli-g.
 * @param z     Z-axis acceleration in milli-g.
 * @return 1 if a new step was detected on this sample, 0 otherwise.
 */
uint8_t Pedometer_ProcessSample(PedometerState_t *state, int16_t x, int16_t y, int16_t z);

/**
 * @brief Get the current step count.
 *
 * @param state Pointer to pedometer state structure.
 * @return Total number of steps detected since init/reset.
 */
uint32_t Pedometer_GetStepCount(const PedometerState_t *state);

/**
 * @brief Reset the step counter to zero.
 *
 * Resets only the step count; filter state is preserved.
 *
 * @param state Pointer to pedometer state structure.
 */
void Pedometer_Reset(PedometerState_t *state);

/**
 * @brief Get the last filtered acceleration magnitude.
 *
 * Useful for debugging and live data visualization.
 *
 * @param state Pointer to pedometer state structure.
 * @return Last filtered magnitude in milli-g.
 */
int32_t Pedometer_GetFilteredMagnitude(const PedometerState_t *state);

#ifdef __cplusplus
}
#endif

#endif /* PEDOMETER_H */
