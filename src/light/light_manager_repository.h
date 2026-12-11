/**
 * @file light_manager_repository.h
 * @brief Persistent NVS storage for light duration configuration and tracking.
 */

#pragma once

namespace light_manager_repository
{
    /**
     * @brief Stores a new time value in persistent NVS storage and reads it back.
     * @param[in] value Time value to persist.
     * @return Stored value on success, or -1 if opening the NVS namespace fails.
     */
    int update_time(int value);

    /**
     * @brief Retrieves the persisted time value from NVS storage.
     * @return Stored time value, or -1 if opening the NVS namespace fails.
     */
    int get_time();
}  // namespace light_manager_repository