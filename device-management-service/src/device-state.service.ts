import { Injectable } from '@nestjs/common';
import pool from './database';

@Injectable()
export class DeviceStateService {
  /**
   * Update device state in the database.
   * Upserts the device record — if the device_id doesn't exist, it creates one.
   */
  async updateState(deviceId: string, state: { led?: string; online?: boolean; lastSeen?: string; firmwareVersion?: string }) {
    const setClauses: string[] = [];
    const values: any[] = [];
    let paramIndex = 2; // $1 is device_id

    if (state.led !== undefined) {
      setClauses.push(`led_state = $${paramIndex}`);
      values.push(state.led);
      paramIndex++;
    }
    if (state.online !== undefined) {
      setClauses.push(`online = $${paramIndex}`);
      values.push(state.online);
      paramIndex++;
    }
    if (state.lastSeen !== undefined) {
      setClauses.push(`last_seen = $${paramIndex}`);
      values.push(state.lastSeen);
      paramIndex++;
    }
    if (state.firmwareVersion !== undefined) {
      setClauses.push(`firmware_version = $${paramIndex}`);
      values.push(state.firmwareVersion);
      paramIndex++;
    }

    if (setClauses.length === 0) return;

    // Try UPDATE first (most common path — device already exists)
    const result = await pool.query(
      `UPDATE devices SET ${setClauses.join(', ')} WHERE device_id = $1`,
      [deviceId, ...values],
    );

    // If no rows updated, the device doesn't exist in our DB yet
    // This can happen if a device connects before the DMS seed runs
    if (result.rowCount === 0) {
      try {
        // Insert minimal record
        await pool.query(
          `INSERT INTO devices (device_id, led_state, online, last_seen)
           VALUES ($1, $2, $3, $4)
           ON CONFLICT (device_id) DO UPDATE SET led_state = $2, online = $3, last_seen = $4`,
          [deviceId, state.led || 'OFF', state.online ?? false, state.lastSeen || new Date().toISOString()],
        );
      } catch (err) {
        console.error(`[DB] Failed to upsert device ${deviceId}:`, err);
      }
    }
  }

  /**
   * Get the current state of a device from the database.
   */
  async getState(deviceId: string) {
    const result = await pool.query(
      `SELECT device_id, led_state, online, last_seen, firmware_version, hostname, claimed, claimed_by
       FROM devices WHERE device_id = $1`,
      [deviceId],
    );

    if (result.rows.length === 0) {
      return { online: false };
    }

    const row = result.rows[0];
    return {
      led: row.led_state || 'OFF',
      online: row.online,
      lastSeen: row.last_seen,
      firmwareVersion: row.firmware_version,
      hostname: row.hostname,
    };
  }

  /**
   * Get the owner (user ID) of a device.
   */
  async getDeviceOwner(deviceId: string): Promise<number | null> {
    const result = await pool.query(
      'SELECT claimed_by FROM devices WHERE device_id = $1 AND claimed = TRUE',
      [deviceId],
    );

    if (result.rows.length === 0) return null;
    return result.rows[0].claimed_by;
  }
}
