/**
 * @file pedometer.c
 * @brief Step counting algorithm implementation.
 *
 * Implements a peak-detection-based pedometer algorithm:
 * 1. Compute acceleration magnitude: sqrt(x^2 + y^2 + z^2)
 * 2. Apply IIR low-pass filter to reduce noise
 * 3. Detect peaks above a configurable threshold
 * 4. Debounce: enforce minimum time between steps (~250ms)
 *
 * The algorithm operates on raw accelerometer data in milli-g units.
 * At rest, magnitude is approximately 1000 mg (1g from gravity).
 * During walking, magnitude oscillates with peaks during heel strikes.
 */

#include "pedometer.h"
#include "config.h"
#include "main.h"

/* ============================================================================
 * Private Helpers
 * ============================================================================ */

/**
 * @brief Integer square root approximation (Newton's method).
 *
 * Computes floor(sqrt(val)) for 32-bit unsigned integers.
 *
 * @param val Input value.
 * @return Approximate square root.
 */
static uint32_t isqrt(uint32_t val)
{
    if (val == 0) return 0;

    uint32_t x = val;
    uint32_t y = (x + 1) / 2;

    while (y < x) {
        x = y;
        y = (x + val / x) / 2;
    }

    return x;
}

/* ============================================================================
 * Public API Implementation
 * ============================================================================ */

void Pedometer_Init(PedometerState_t *state)
{
    if (state == NULL) return;

    state->step_count         = 0;
    state->last_step_tick     = 0;
    state->filtered_magnitude = 0;
    state->filter_initialized = 0;
    state->peak_state         = PEAK_STATE_LOOKING_FOR_RISE;
    state->peak_value         = 0;

    /* Load configuration */
    state->threshold    = PEDOMETER_THRESHOLD_MG;
    state->debounce_ms  = PEDOMETER_DEBOUNCE_MS;
    state->filter_alpha = PEDOMETER_FILTER_ALPHA;
}

uint8_t Pedometer_ProcessSample(PedometerState_t *state, int16_t x, int16_t y, int16_t z)
{
    if (state == NULL) return 0;

    /* Step 1: Calculate acceleration magnitude in milli-g.
     * magnitude = sqrt(x^2 + y^2 + z^2)
     * At rest this should be ~1000 mg (gravity). */
    uint32_t sum_sq = (int32_t)x * x + (int32_t)y * y + (int32_t)z * z;
    int32_t magnitude = (int32_t)isqrt(sum_sq);

    /* Step 2: Remove gravity offset.
     * We subtract 1000 mg (nominal gravity) so that at rest the signal
     * is near zero, and steps produce positive/negative oscillations. */
    int32_t dynamic_accel = magnitude - 1000;

    /* Step 3: Apply IIR low-pass filter.
     * filtered = alpha * new_sample + (1 - alpha) * filtered_prev
     * Alpha is scaled by 1000: alpha_scaled = PEDOMETER_FILTER_ALPHA
     * So: filtered = (alpha * sample + (1000 - alpha) * prev) / 1000 */
    if (!state->filter_initialized) {
        state->filtered_magnitude = dynamic_accel;
        state->filter_initialized = 1;
    } else {
        state->filtered_magnitude =
            (state->filter_alpha * dynamic_accel +
             (1000 - state->filter_alpha) * state->filtered_magnitude) / 1000;
    }

    /* Step 4: Peak detection with debouncing.
     * We look for the signal to rise above the threshold (potential step),
     * then fall back below (confirming the peak). A step is counted when
     * the peak is confirmed and the debounce time has elapsed. */
    int32_t filtered = state->filtered_magnitude;
    uint8_t step_detected = 0;
    uint32_t current_tick = HAL_GetTick();

    switch (state->peak_state) {
        case PEAK_STATE_LOOKING_FOR_RISE:
            if (filtered > state->threshold) {
                /* Signal has risen above threshold - potential step */
                state->peak_state = PEAK_STATE_LOOKING_FOR_FALL;
                state->peak_value = filtered;
            }
            break;

        case PEAK_STATE_LOOKING_FOR_FALL:
            /* Track the maximum value during the peak */
            if (filtered > state->peak_value) {
                state->peak_value = filtered;
            }

            if (filtered < state->threshold) {
                /* Signal has fallen below threshold - peak is confirmed.
                 * Check debounce: only count if enough time has passed. */
                uint32_t elapsed = current_tick - state->last_step_tick;

                if (elapsed >= state->debounce_ms) {
                    state->step_count++;
                    state->last_step_tick = current_tick;
                    step_detected = 1;
                }

                /* Reset to look for next peak regardless of debounce */
                state->peak_state = PEAK_STATE_LOOKING_FOR_RISE;
                state->peak_value = 0;
            }
            break;
    }

    return step_detected;
}

uint32_t Pedometer_GetStepCount(const PedometerState_t *state)
{
    if (state == NULL) return 0;
    return state->step_count;
}

void Pedometer_Reset(PedometerState_t *state)
{
    if (state == NULL) return;
    state->step_count = 0;
}

int32_t Pedometer_GetFilteredMagnitude(const PedometerState_t *state)
{
    if (state == NULL) return 0;
    return state->filtered_magnitude;
}
